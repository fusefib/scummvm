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

#include "vnm/orpheo/resource.h"
#include "common/array.h"
#include "common/bitstream.h"
#include "common/hashmap.h"
#include "common/macresman.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/substream.h"

namespace VNM {

namespace Orpheo {

bool openMacApplication(Common::MacResManager &application) {
	return application.open(Common::Path("Are You Afraid/Are You Afraid")) || application.open("Are You Afraid");
}

struct Phrase {
	uint32 start, length;
};

static bool unpackLZW(Common::SeekableReadStream &packed, uint maxBits, byte *output, uint32 size) {
	Common::BitStream32LEMSB bits(packed);
	Common::Array<Phrase> dictionary;
	dictionary.resize(1U << maxBits);
	uint width = 9;
	uint next = 259;
	uint32 pos = 0;
	uint32 previous = 0;
	bool havePrevious = false;
	while (bits.size() - bits.pos() >= width) {
		const uint code = bits.getBits(width);
		switch (code) {
		case 256:
			return pos == size;
		case 257:
			if (width == maxBits)
				return false;
			++width;
			continue;
		case 258:
			width = 9;
			next = 259;
			havePrevious = false;
			continue;
		default:
			break;
		}

		const uint32 start = pos;
		if (code < 256) {
			if (pos == size)
				return false;
			output[pos++] = code;
		} else {
			if (code > next || (code == next && !havePrevious))
				return false;
			// The first use of the next code spells the previous phrase
			// followed by its own first byte.
			const bool extend = code == next;
			const uint32 from = extend ? previous : dictionary[code].start;
			const uint32 length = extend ? pos - previous : dictionary[code].length;
			if (size - pos < length || size - pos - length < uint(extend))
				return false;
			memcpy(output + pos, output + from, length);
			pos += length;
			if (extend)
				output[pos++] = output[from];
		}
		// The new phrase is contiguous in the output: the preceding phrase
		// and the first byte just written.
		if (havePrevious && next < dictionary.size()) {
			dictionary[next].start = previous;
			dictionary[next].length = start - previous + 1;
			++next;
		}
		previous = start;
		havePrevious = true;
	}
	return false;
}

static uint readBlockHeader(Common::SeekableReadStream &input, uint32 size) {
	if (input.size() - input.pos() < 12)
		return 0;
	const uint maxBits = input.readByte();
	input.skip(3);
	return maxBits >= 9 && maxBits <= 15 && input.readUint32BE() == size ? maxBits : 0;
}

bool unpackBlock(Common::SeekableReadStream &input, byte *output, uint32 size) {
	const uint maxBits = readBlockHeader(input, size);
	if (!maxBits)
		return false;
	Common::SeekableSubReadStream packed(&input, input.pos(), input.size());
	return unpackLZW(packed, maxBits, output, size);
}

static void writeCode(Common::WriteStream &out, uint16 code, uint64 &bits, uint &count) {
	bits = (bits << 9) | code;
	count += 9;
	if (count >= 32) {
		count -= 32;
		out.writeUint32LE(uint32(bits >> count));
	}
}

void packSaveBlock(Common::WriteStream &out, const byte *data, uint32 size) {
	out.writeUint32BE(9U << 24);
	out.writeUint32BE(size);
	Common::HashMap<uint32, uint16> dictionary;
	uint64 bits = 0;
	uint count = 0;
	if (size) {
		uint16 phrase = *data;
		for (uint32 i = 1; i < size; ++i) {
			const uint32 pair = (uint32(phrase) << 8) | data[i];
			if (dictionary.contains(pair)) {
				phrase = dictionary[pair];
				continue;
			}
			writeCode(out, phrase, bits, count);
			const uint16 next = 259 + dictionary.size();
			dictionary[pair] = next;
			if (next == 511) {
				writeCode(out, 258, bits, count);
				dictionary.clear();
			}
			phrase = data[i];
		}
		writeCode(out, phrase, bits, count);
	}
	writeCode(out, 256, bits, count);
	if (count)
		out.writeUint32LE(uint32(bits << (32 - count)));
}

Common::SeekableReadStream *unpackResource(Common::SeekableReadStream *stored) {
	Common::ScopedPtr<Common::SeekableReadStream> owner(stored);
	if (stored->size() < 8)
		return nullptr;
	const uint32 kind = stored->readUint32BE();
	const uint32 size = stored->readUint32BE();
	if (kind == 0) {
		if (size > stored->size() - 8)
			return nullptr;
		return new Common::SeekableSubReadStream(owner.release(), 8, 8 + int64(size), DisposeAfterUse::YES);
	}
	const uint maxBits = kind == 1 ? readBlockHeader(*stored, size) : 0;
	if (!maxBits)
		return nullptr;
	Common::SeekableSubReadStream packed(stored, stored->pos(), stored->size());
	byte *output = (byte *)malloc(size);
	if (!output || !unpackLZW(packed, maxBits, output, size)) {
		free(output);
		return nullptr;
	}
	return new Common::MemoryReadStream(output, size, DisposeAfterUse::YES);
}

} // End of namespace Orpheo

} // End of namespace VNM
