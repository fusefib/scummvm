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

#ifndef STOS_SHARED_GRAPHICS_FONT_H
#define STOS_SHARED_GRAPHICS_FONT_H

#include "common/array.h"

namespace Graphics {

struct Surface;

} // namespace Graphics

namespace Stos {

// The 256 character codes share 224 glyphs.
class StosFont {
public:
	enum { kDataSize = 2056 };
	bool load(const byte *data, uint32 size);
	bool isLoaded() const { return !_data.empty(); }
	void drawGlyph(Graphics::Surface &target, int x, int y, byte character,
	               byte ink, byte paper, bool transparentPaper = false) const;
	void drawBorder(Graphics::Surface &target, int left, int top, int right, int bottom,
	                byte style, byte ink, byte paper) const;

private:
	Common::Array<byte> _data;
};

} // namespace Stos

#endif // STOS_SHARED_GRAPHICS_FONT_H
