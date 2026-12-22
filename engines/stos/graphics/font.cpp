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

#include "stos/graphics/font.h"

#include "common/endian.h"
#include "graphics/surface.h"

namespace Stos {

bool StosFont::load(const byte *data, uint32 size) {
	if (!data || size != kDataSize || READ_BE_UINT32(data) != 0x06071963 ||
	    READ_BE_UINT16(data + 4) != 1 || READ_BE_UINT16(data + 6) != 8)
		return false;
	for (uint i = 0; i < 256; ++i)
		if (data[8 + i] >= 224)
			return false;
	_data.resize(size);
	memcpy(_data.data(), data, size);
	return true;
}

void StosFont::drawGlyph(Graphics::Surface &target, int x, int y, byte character,
                         byte ink, byte paper, bool transparentPaper) const {
	const byte *glyph = &_data[264 + _data[8 + character] * 8];
	for (int row = 0; row < 8; ++row) {
		byte *dst = static_cast<byte *>(target.getBasePtr(x, y + row));
		for (int col = 0; col < 8; ++col) {
			const bool set = (glyph[row] & (0x80 >> col)) != 0;
			if (set || !transparentPaper)
				dst[col] = set ? ink : paper;
		}
	}
}

} // namespace Stos
