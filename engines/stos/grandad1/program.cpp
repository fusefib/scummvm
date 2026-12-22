/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "stos/grandad1/program.h"

#include "common/endian.h"

namespace Stos {

namespace Grandad1 {

namespace {

class ReverseReader {
public:
	ReverseReader(const byte *data, uint32 packedEnd, uint32 floor)
		: _data(data), _pos(packedEnd - 1), _floor(floor), _d7(0), _ok(true) {
		if (_pos < _floor) {
			_ok = false;
			return;
		}
		_d7 = _data[_pos];
	}

	bool ok() const { return _ok; }

	byte getByte() {
		if (_pos <= _floor) {
			_ok = false;
			return 0;
		}
		return _data[--_pos];
	}

	int bit() {
		const byte old = _d7;
		int carry = (old >> 7) & 1;
		_d7 = byte(old << 1);

		if (_d7 == 0) {
			const byte next = getByte();
			if (!_ok)
				return 0;
			const int carryIn = carry;
			carry = (next >> 7) & 1;
			_d7 = byte((next << 1) | carryIn);
		}
		return carry;
	}

	uint32 bits(int count) {
		uint32 v = 0;
		for (int i = 0; i < count; ++i)
			v = (v << 1) | bit();
		return v;
	}

private:
	const byte *_data;
	uint32 _pos;
	uint32 _floor;
	byte _d7;
	bool _ok;
};

class Decoder {
public:
	Decoder(const byte *stream, uint32 packedLength, uint32 unpackedLength)
		: _reader(stream, packedLength, 12), _op(unpackedLength), _ok(true) {
		_out.resize(unpackedLength);
	}

	bool decode(Common::Array<byte> &result) {
		if (!_reader.ok())
			return false;

		while (_ok) {
			if (_reader.bit())
				copyLiterals(literalLength());

			if (!_ok || !_reader.ok())
				break;
			if (_op == 0) {
				result.swap(_out);
				return true;
			}
			token();
		}
		return false;
	}

private:
	ReverseReader _reader;
	Common::Array<byte> _out;
	uint32 _op;
	bool _ok;

	void put(byte v) {
		if (_op == 0) {
			_ok = false;
			return;
		}
		_out[--_op] = v;
	}

	byte current() {
		if (_op >= _out.size()) {
			_ok = false;
			return 0;
		}
		return _out[_op];
	}

	void repeatCurrent(uint32 count) {
		if (count > _op) {
			_ok = false;
			return;
		}
		const byte v = current();
		while (_ok && count--)
			put(v);
	}

	void copyLiterals(uint32 count) {
		if (count > _op) {
			_ok = false;
			return;
		}
		while (_ok && count--)
			put(_reader.getByte());
		if (!_reader.ok())
			_ok = false;
	}

	void copyMatch(uint32 length, uint32 extra) {
		if (length < 2 || length > _op) {
			_ok = false;
			return;
		}

		const uint32 available = _out.size() - _op;
		if (length > available || extra > available - length) {
			_ok = false;
			return;
		}

		uint32 src = _op + length + extra;
		while (_ok && length--) {
			--src;
			put(_out[src]);
		}
	}

	uint32 literalLength() {
		if (_reader.bit() == 0)
			return 1;

		uint32 x = _reader.bits(2);
		if (x != 3)
			return x + 2;
		x = _reader.bits(2);
		if (x != 3)
			return x + 5;
		x = _reader.bits(3);
		if (x != 7)
			return x + 8;
		return _reader.bits(10) + 15;
	}

	uint32 fullValue() {
		static const int bits[4] = {4, 8, 12, 16};
		static const uint32 base[4] = {0, 16, 272, 4368};
		const uint32 s = _reader.bits(2);
		return base[s] + _reader.bits(bits[s]);
	}

	bool optionalValue(uint32 &value) {
		static const int bits[3] = {4, 8, 12};
		static const uint32 base[3] = {0, 16, 272};
		const uint32 s = _reader.bits(2);
		if (s == 0)
			return false;
		const uint32 i = s - 1;
		value = base[i] + _reader.bits(bits[i]);
		return true;
	}

	void token() {
		const uint32 kind = _reader.bits(2);

		if (kind == 0) {
			const uint32 sub = _reader.bits(2);
			if (sub == 0) {
				repeatCurrent(fullValue() + 1);
				return;
			}
			static const int lengthBits[3] = {4, 6, 8};
			static const uint32 lengthBase[3] = {5, 21, 85};
			const uint32 i = sub - 1;
			const uint32 length = lengthBase[i] + _reader.bits(lengthBits[i]);
			const uint32 extra = fullValue();
			copyMatch(length, extra);
			return;
		}

		if (kind == 1) {
			copyMatch(2, _reader.bits(8));
			return;
		}

		uint32 extra = 0;
		if (kind == 2) {
			if (!optionalValue(extra))
				put(0);
			else
				copyMatch(3, extra);
			return;
		}

		if (_reader.bit() == 0) {
			put(byte(1 << _reader.bits(3)));
			return;
		}

		if (_reader.bit() == 0) {
			if (!optionalValue(extra))
				put(current());
			else
				copyMatch(4, extra);
			return;
		}

		if (!optionalValue(extra))
			put(0xFF);
		else
			copyMatch(5, extra);
	}
};

} // namespace

static bool unpackPackFire(const byte *data, uint32 size, uint32 expandedSize, Common::Array<byte> &out) {
	if (!data || size < 13 || memcmp(data, "FIRE", 4) != 0)
		return false;
	const uint32 packedSize = READ_BE_UINT32(data + 4);
	if (packedSize < 13 || packedSize > size || !expandedSize || READ_BE_UINT32(data + 8) != expandedSize)
		return false;

	Decoder decoder(data, packedSize, expandedSize);
	return decoder.decode(out);
}

static bool unpackProgramLayer(const byte *src, uint32 size, uint32 streamEnd,
                               uint32 expandedSize, Common::Array<byte> &out) {
	uint32 pos = 0x26;
	if (streamEnd > size || pos >= streamEnd)
		return false;

	Common::Array<byte> decoded;
	decoded.reserve(expandedSize);
	while (pos < streamEnd) {
		const byte token = src[pos++];
		if (!token) {
			if (pos != streamEnd || decoded.size() != expandedSize)
				return false;
			out.swap(decoded);
			return true;
		}

		if (token < 0x80) {
			if (token > streamEnd - pos || token > expandedSize - decoded.size())
				return false;
			for (uint i = 0; i < token; ++i)
				decoded.push_back(src[pos++]);
		} else {
			if (pos == streamEnd)
				return false;
			const uint count = (token & 0x1f) + 3;
			const uint distance = 2048 - (((token & 0xe0) << 3) | src[pos++]);
			if (distance > decoded.size() || count > expandedSize - decoded.size())
				return false;
			// Copy forward so a match can repeat its own prefix.
			for (uint i = 0; i < count; ++i)
				decoded.push_back(decoded[decoded.size() - distance]);
		}
	}
	return false;
}

bool unpackProgram(const Common::Array<byte> &packed, Common::Array<byte> &image) {
	const uint32 packedTextSize = 0x35a9c;
	const uint32 textSize = 0x77b66;
	const uint32 headerSize = 28;
	const uint32 relocSize = 5;

	if (packed.size() < headerSize || READ_BE_UINT16(packed.data()) != 0x601a)
		return false;
	// The shorter executable contains a complete PackFire image.
	const uint32 size = READ_BE_UINT32(&packed[2]);
	if (size == 0x1dc36 && packed.size() == 121942)
		return unpackPackFire(packed.data() + 0x230, packed.size() - 0x230,
		                      headerSize + textSize + relocSize, image);

	if (size != packedTextSize || packed.size() - headerSize < packedTextSize)
		return false;
	Common::Array<byte> text;
	if (!unpackProgramLayer(packed.data() + headerSize, packedTextSize, 0x359f2,
	                        textSize + relocSize + 3, text))
		return false;

	// The disk wrapper expands just the text and relocations, followed by
	// three padding bytes. Asset offsets use the complete TOS program image.
	image.resize(headerSize + textSize + relocSize);
	memset(image.data(), 0, headerSize);
	WRITE_BE_UINT16(image.data(), 0x601a);
	WRITE_BE_UINT32(&image[2], textSize);
	memcpy(image.data() + headerSize, text.data(), textSize + relocSize);
	return true;
}

} // namespace Grandad1

} // namespace Stos
