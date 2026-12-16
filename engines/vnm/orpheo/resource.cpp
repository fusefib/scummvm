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
#include "common/macresman.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/substream.h"
#include "common/util.h"

namespace VNM {

namespace Orpheo {

bool openMacApplication(Common::MacResManager &application) {
	if (application.open(Common::Path("Are You Afraid/Are You Afraid")) && application.hasResFork())
		return true;
	return application.open("Are You Afraid") && application.hasResFork();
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
			if (output)
				output[pos] = code;
			++pos;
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
			if (output) {
				memcpy(output + pos, output + from, length);
				if (extend)
					output[pos + length] = output[from];
			}
			pos += length + uint(extend);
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

Common::SeekableReadStream *unpackResource(Common::SeekableReadStream *stored) {
	Common::ScopedPtr<Common::SeekableReadStream> owner(stored);
	if (stored->size() < 8)
		return nullptr;
	const uint32 kind = stored->readUint32BE();
	const uint32 size = stored->readUint32BE();
	if (kind == 0) {
		if (size > UINT32_MAX - 8 || size > stored->size() - 8)
			return nullptr;
		return new Common::SeekableSubReadStream(owner.release(), 8, 8 + size, DisposeAfterUse::YES);
	}
	const uint maxBits = kind == 1 ? readBlockHeader(*stored, size) : 0;
	if (!maxBits)
		return nullptr;
	// The bit reader counts bits in uint32 and reads whole 32-bit words.
	const uint32 maxPackedBytes = (UINT32_MAX / 32) * 4;
	const uint32 start = stored->pos();
	const uint32 packedBytes = MIN<int64>(stored->size() - start, maxPackedBytes);
	Common::SeekableSubReadStream packed(stored, start, start + packedBytes);
	// The largest retail LZW member expands to 307212 bytes. Count larger
	// outputs through the end code before reserving their declared size.
	if (size > 512 * 1024 && (!unpackLZW(packed, maxBits, nullptr, size) || !packed.seek(0)))
		return nullptr;
	byte *output = (byte *)malloc(size);
	if (!output || !unpackLZW(packed, maxBits, output, size)) {
		free(output);
		return nullptr;
	}
	return new Common::MemoryReadStream(output, size, DisposeAfterUse::YES);
}

} // End of namespace Orpheo

} // End of namespace VNM
