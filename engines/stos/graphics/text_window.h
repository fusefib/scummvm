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

#ifndef STOS_GRAPHICS_TEXT_WINDOW_H
#define STOS_GRAPHICS_TEXT_WINDOW_H

#include "common/array.h"
#include "common/str.h"

namespace Graphics {

struct Surface;

} // namespace Graphics

namespace Stos {

class StosFont;

// The cell grid keeps the transcript and its attributes across screen changes.
class StosTextWindow {
public:
	struct Cell {
		byte character, ink, paper, transparent, underline;
		Cell() : character(' '), ink(3), paper(0), transparent(0), underline(0) {}
	};

	StosTextWindow();
	// A nonzero STOS border uses one cell on each side INSIDE these bounds.
	// Styles 1 and 11 use the selected font's border glyphs.
	bool open(int column, int row, uint columns, uint rows, const StosFont *font, uint borderStyle = 0);
	void setInk(byte ink) { _ink = ink & 15; }
	void setPaper(byte paper) { _paper = paper & 15; }
	void setUnderline(bool enabled) { _underline = enabled; }
	void clear();
	void put(byte character);
	void write(const Common::String &text, bool newline = false);
	void newline();
	void backspace();
	void cursorUp();
	void draw(Graphics::Surface &target, bool cursor = false) const;
	void drawCell(Graphics::Surface &target, uint column, uint row, bool cursor = false) const;
	void redrawCursor(Graphics::Surface &target, const Graphics::Surface &background, bool cursor) const;
	uint cursorColumn() const { return _cursorColumn; }
	uint cursorRow() const { return _cursorRow; }
	const Common::Array<Cell> &cells() const { return _cells; }
	// The save reader has already checked the page and cursor.
	void adoptCells(Common::Array<Cell> &cells, uint column, uint row);

private:
	const StosFont *_font;
	int _left, _top;
	uint _columns, _rows, _cursorColumn, _cursorRow;
	byte _ink, _paper;
	byte _borderStyle, _borderInk, _borderPaper;
	bool _underline;
	Common::Array<Cell> _cells;
	void drawBorder(Graphics::Surface &target) const;
	Cell emptyCell() const;
};

} // namespace Stos

#endif // STOS_GRAPHICS_TEXT_WINDOW_H
