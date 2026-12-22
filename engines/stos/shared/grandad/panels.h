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

#ifndef STOS_SHARED_GRANDAD_PANELS_H
#define STOS_SHARED_GRANDAD_PANELS_H

#include "common/str.h"
#include "graphics/managed_surface.h"
#include "stos/shared/graphics/font.h"

namespace Stos {

namespace Grandad {

void layoutText(const Common::String &text, uint columns, Common::Array<Common::String> &lines);

class Panels {
public:
	Panels(Graphics::ManagedSurface &screen, const StosFont &font) : _screen(screen), _font(font) {}

	void cellText(const Common::String &text, int x, int y, byte ink = 14, int columns = 40) const;
	void bar(int x1, int y1, int x2, int y2, byte color) const;
	void window(int x1, int y1, int x2, int y2) const;
	void drawSayWindow(const Common::Array<Common::String> &rows) const;
	Common::Point drawInventoryWindow(int gridX, bool roomItems, int count) const;
	Common::Point drawVerbWindow(int gridX, int count) const;

private:
	Graphics::ManagedSurface &_screen;
	const StosFont &_font;
};

} // namespace Grandad

} // namespace Stos

#endif
