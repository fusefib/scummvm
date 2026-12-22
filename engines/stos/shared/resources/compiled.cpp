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

#include "stos/shared/resources/compiled.h"

#include "common/endian.h"

namespace Stos {

bool unpackProgramLayer(const byte *src, uint32 size, uint32 streamEnd,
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

bool readStosString(const Common::Array<byte> &image, uint32 &pos, Common::String &text) {
	if (pos > image.size() || image.size() - pos < 2)
		return false;
	const uint length = READ_BE_UINT16(image.data() + pos);
	pos += 2;
	const uint paddedLength = (length + 1) & ~1U;
	if (!length || paddedLength > image.size() - pos || memchr(image.data() + pos, 0, length))
		return false;
	text = Common::String((const char *)image.data() + pos, length);
	pos += paddedLength;
	return true;
}

} // namespace Stos
