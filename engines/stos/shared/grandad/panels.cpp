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

#include "stos/shared/grandad/panels.h"

namespace Stos {

namespace Grandad {

// Explicit rows preserve the original spacing. Only unbroken messages wrap.
void layoutText(const Common::String &text, uint columns, Common::Array<Common::String> &lines) {
	uint start = 0;
	if (text.contains('\n')) {
		for (uint i = 0; i <= text.size(); ++i) {
			if (i == text.size() || text[i] == '\n') {
				lines.push_back(text.substr(start, i - start));
				start = i + 1;
			}
		}
		return;
	}

	Common::String line;
	while (start < text.size()) {
		if (text[start] == ' ' || text[start] == '\t' || text[start] == '\r') {
			++start;
			continue;
		}
		uint end = start + 1;
		while (end < text.size() && end - start < columns && text[end] != ' ' && text[end] != '\t' && text[end] != '\r')
			++end;
		if (!line.empty() && line.size() + 1 + end - start > columns) {
			lines.push_back(line);
			line.clear();
		}
		if (!line.empty())
			line += ' ';
		line += text.substr(start, end - start);
		start = end;
	}
	if (!line.empty() || lines.empty())
		lines.push_back(line);
}

void Panels::cellText(const Common::String &text, int x, int y, byte ink, int columns) const {
	if (y < 0 || y >= 25)
		return;
	for (int i = 0; i < columns && i < (int)text.size() && x + i < 40; ++i) {
		const byte ch = text[i];
		if (x + i >= 0 && ch >= 32)
			_font.drawGlyph(*_screen.surfacePtr(), (x + i) * 8, y * 8, ch, ink, 0);
	}
}

void Panels::bar(int x1, int y1, int x2, int y2, byte color) const {
	_screen.fillRect(Common::Rect(x1, y1, x2 + 1, y2 + 1), color);
}

void Panels::window(int x1, int y1, int x2, int y2) const {
	bar(x1, y1, x2, y2, 0);
	_screen.frameRect(Common::Rect(x1 + 2, y1 + 2, x2 - 1, y2 - 1), 3);
}

void Panels::drawSayWindow(const Common::Array<Common::String> &rows) const {
	if (rows.empty())
		return;

	// A full final line leaves a blank row below it.
	const int right = rows.size() == 1 ? 48 + rows[0].size() * 8 : 288;
	const int height = rows.size() + (rows.back().size() == 30 ? 1 : 0);
	window(32, 32, right, 48 + height * 8);
	for (uint row = 0; row < rows.size(); ++row)
		cellText(rows[row], 5, 5 + row, 14, 30);
}

Common::Point Panels::drawInventoryWindow(int gridX, bool roomItems, int count) const {
	if (roomItems) {
		const int left = gridX <= 10 ? 19 : 1;
		window(left * 8, 32, left * 8 + 160, 48 + count * 8);
		return Common::Point(left + 1, 5);
	}
	window(16, 16, 184, 32 + count * 8);
	return Common::Point(3, 3);
}

Common::Point Panels::drawVerbWindow(int gridX, int count) const {
	const int left = gridX <= 10 ? 23 : 5;
	window(left * 8, 32, left * 8 + 88, 48 + count * 8);
	return Common::Point(left + 1, 5);
}

} // namespace Grandad

} // namespace Stos
