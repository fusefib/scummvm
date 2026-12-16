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

#include "vnm/script.h"
#include "common/endian.h"
#include "common/file.h"
#include "graphics/fonts/bdf.h"

namespace VNM {

static Graphics::Font *loadDOSSlotFont(uint32 offset) {
	// GMGetSystemFont points into the DOS player's data segment. Each
	// directory entry leads to five big-endian metrics and a packed bitmap.
	Common::File exe;
	byte data[2088];
	if (!exe.open("AFRAID.EXE") || !exe.seek(offset) || exe.read(data, sizeof(data)) != sizeof(data) ||
			READ_BE_UINT32(data) != 0x000a0002 || READ_BE_UINT32(data + 4) != 0x0001000e ||
			READ_BE_UINT32(data + 8) != 0x00200061)
		return nullptr;

	Graphics::BdfFontData desc = {};
	desc.height = 14;
	desc.ascent = desc.size = 10;
	desc.maxAdvance = 14;
	desc.firstCharacter = desc.defaultCharacter = 32;
	desc.numCharacters = 97;
	Graphics::BdfBoundingBox *boxes = new Graphics::BdfBoundingBox[desc.numCharacters];
	const byte **bitmaps = new const byte *[desc.numCharacters + 1]();
	desc.boxes = boxes;
	desc.bitmaps = bitmaps;
	Common::ScopedPtr<Graphics::BdfFont> font(new Graphics::BdfFont(desc, DisposeAfterUse::YES));
	for (uint i = 0; i < desc.numCharacters; ++i) {
		const uint32 pos = READ_BE_UINT32(data + 12 + i * 4);
		if (pos > sizeof(data) - 10)
			return nullptr;
		const byte *glyph = data + pos;
		const uint width = READ_BE_UINT16(glyph);
		const uint height = READ_BE_UINT16(glyph + 2);
		const int left = -READ_BE_INT16(glyph + 4);
		const int top = READ_BE_INT16(glyph + 6);
		if (width > 14 || height > 14 || left < -14 || left > 14 || top < -14 || top > 14)
			return nullptr;
		const uint length = (width + 7) / 8 * height;
		if (length > sizeof(data) - pos - 10)
			return nullptr;
		boxes[i].width = width;
		boxes[i].height = height;
		boxes[i].xOffset = left;
		boxes[i].yOffset = top - int(height);
		byte *pixels = new byte[length];
		memcpy(pixels, glyph + 10, length);
		bitmaps[i] = pixels;
	}
	return font.release();
}

void Script::loadOrpheoSlotFont() {
	if (_orpheoEdition == kOrpheoMac) {
		// InitSystemFont requests Chicago, 10-point plain.
		_macSlotFonts.reset(new Graphics::MacFontManager(0, Common::EN_ANY));
		if (!_macSlotFonts->hasBuiltInFonts()) {
			const Graphics::MacFont face(Graphics::kMacFontChicago, 10);
			_slotFont.reset(_macSlotFonts->getFont(face), DisposeAfterUse::NO);
		}
	} else {
		_slotFont.reset(loadDOSSlotFont(_orpheoEdition == kOrpheoDOS11 ? 0x8aa98 : 0x89938), DisposeAfterUse::YES);
	}
}

} // End of namespace VNM
