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

#include "stos/graphics/text_window.h"
#include "stos/graphics/font.h"

#include "graphics/surface.h"

namespace Stos {

StosTextWindow::StosTextWindow()
	: _font(nullptr), _left(0), _top(0), _columns(0), _rows(0),
	  _cursorColumn(0), _cursorRow(0), _ink(3), _paper(0),
	  _borderStyle(0), _borderInk(3), _borderPaper(0), _underline(false) {
}

bool StosTextWindow::open(int column, int row, uint columns, uint rows, const StosFont *font, uint borderStyle) {
	if (column < 0 || row < 0 || columns == 0 || columns > 80 || rows == 0 || rows > 25 ||
	    column + columns > 80 || row + rows > 25 || !font || !font->isLoaded() ||
	    (borderStyle && borderStyle != 1 && borderStyle != 11) || (borderStyle && (columns < 3 || rows < 3)))
		return false;
	_borderStyle = borderStyle;
	_borderInk = _ink;
	_borderPaper = _paper;
	if (borderStyle) {
		++column;
		++row;
		columns -= 2;
		rows -= 2;
	}
	_left = column * 8;
	_top = row * 8;
	_columns = columns;
	_rows = rows;
	_font = font;
	_underline = false;
	_cells.resize(columns * rows);
	clear();
	return true;
}

StosTextWindow::Cell StosTextWindow::emptyCell() const {
	Cell result;
	result.ink = _ink;
	result.paper = _paper;
	// Scrolling clears to paper even when underlining is active.
	return result;
}

void StosTextWindow::clear() {
	const Cell blank = emptyCell();
	for (uint i = 0; i < _cells.size(); ++i)
		_cells[i] = blank;
	_cursorColumn = _cursorRow = 0;
}

void StosTextWindow::newline() {
	_cursorColumn = 0;
	if (++_cursorRow < _rows)
		return;

	_cursorRow = _rows - 1;
	for (uint i = 0; i + _columns < _cells.size(); ++i)
		_cells[i] = _cells[i + _columns];
	const Cell blank = emptyCell();
	for (uint i = _cursorRow * _columns; i < _cells.size(); ++i)
		_cells[i] = blank;
}

void StosTextWindow::cursorUp() {
	if (_cursorRow) {
		--_cursorRow;
		return;
	}
	// With the default SCROLL ON, CUP at the top inserts a blank first row.
	for (uint i = _cells.size(); i > _columns; --i)
		_cells[i - 1] = _cells[i - 1 - _columns];
	const Cell blank = emptyCell();
	for (uint i = 0; i < _columns; ++i)
		_cells[i] = blank;
}

void StosTextWindow::backspace() {
	if (!_cursorColumn && !_cursorRow)
		return;
	if (_cursorColumn)
		--_cursorColumn;
	else {
		--_cursorRow;
		_cursorColumn = _columns - 1;
	}
	_cells[_cursorRow * _columns + _cursorColumn] = emptyCell();
}

void StosTextWindow::put(byte character) {
	if (character < 32)
		return;
	Cell &cell = _cells[_cursorRow * _columns + _cursorColumn];
	cell = emptyCell();
	cell.character = character;
	cell.underline = _underline ? 1 : 0;
	if (++_cursorColumn == _columns)
		newline();
}

void StosTextWindow::write(const Common::String &text, bool endLine) {
	for (uint i = 0; i < text.size(); ++i) {
		if (text[i] == '\n')
			newline();
		else
			put(static_cast<byte>(text[i]));
	}
	if (endLine)
		newline();
}

void StosTextWindow::drawBorder(Graphics::Surface &target) const {
	if (!_borderStyle)
		return;
	// WINDOWS.BIN orders the glyphs from top left to bottom right.
	static const byte style1[] = {0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7};
	static const byte style11[] = {0xf4, 0xc9, 0xf5, 0xcb, 0xcc, 0xf6, 0xce, 0xf7};
	const byte *glyphs = _borderStyle == 1 ? style1 : style11;
	const int left = _left - 8, top = _top - 8;
	const int right = _left + _columns * 8, bottom = _top + _rows * 8;
	_font->drawGlyph(target, left, top, glyphs[0], _borderInk, _borderPaper);
	_font->drawGlyph(target, right, top, glyphs[2], _borderInk, _borderPaper);
	_font->drawGlyph(target, left, bottom, glyphs[5], _borderInk, _borderPaper);
	_font->drawGlyph(target, right, bottom, glyphs[7], _borderInk, _borderPaper);
	for (uint column = 0; column < _columns; ++column) {
		_font->drawGlyph(target, _left + column * 8, top, glyphs[1], _borderInk, _borderPaper);
		_font->drawGlyph(target, _left + column * 8, bottom, glyphs[6], _borderInk, _borderPaper);
	}
	for (uint row = 0; row < _rows; ++row) {
		_font->drawGlyph(target, left, _top + row * 8, glyphs[3], _borderInk, _borderPaper);
		_font->drawGlyph(target, right, _top + row * 8, glyphs[4], _borderInk, _borderPaper);
	}
}

void StosTextWindow::draw(Graphics::Surface &target, bool cursor) const {
	assert(_font && target.format.bytesPerPixel == 1);
	assert(_left + int(_columns + (_borderStyle != 0)) * 8 <= target.w);
	assert(_top + int(_rows + (_borderStyle != 0)) * 8 <= target.h);
	drawBorder(target);
	for (uint row = 0; row < _rows; ++row)
		for (uint column = 0; column < _columns; ++column)
			drawCell(target, column, row, cursor && column == _cursorColumn && row == _cursorRow);
}

void StosTextWindow::drawCell(Graphics::Surface &target, uint column, uint row, bool cursor) const {
	const int x = _left + column * 8;
	const int y = _top + row * 8;
	const Cell &cell = _cells[row * _columns + column];
	_font->drawGlyph(target, x, y, cell.character, cell.ink, cell.paper, cell.transparent != 0);
	if (cell.underline)
		target.hLine(x, y + 7, x + 7, cell.ink);
	if (cursor)
		target.fillRect(Common::Rect(x, y + 6, x + 8, y + 8), _ink);
}

void StosTextWindow::redrawCursor(Graphics::Surface &target, const Graphics::Surface &background, bool cursor) const {
	// A restored transcript can leave the book visible through a cell.
	if (_cells[_cursorRow * _columns + _cursorColumn].transparent) {
		const int x = _left + _cursorColumn * 8;
		const int y = _top + _cursorRow * 8;
		target.copyRectToSurface(background, x, y, Common::Rect(x, y, x + 8, y + 8));
	}
	drawCell(target, _cursorColumn, _cursorRow, cursor);
}

void StosTextWindow::adoptCells(Common::Array<Cell> &cells, uint column, uint row) {
	assert(cells.size() == _cells.size() && column < _columns && row < _rows);
	_cells.swap(cells);
	_cursorColumn = column;
	_cursorRow = row;
}

} // namespace Stos
