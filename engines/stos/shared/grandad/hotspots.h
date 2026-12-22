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

#ifndef STOS_SHARED_GRANDAD_HOTSPOTS_H
#define STOS_SHARED_GRANDAD_HOTSPOTS_H

#include "common/rect.h"
#include "common/util.h"

namespace Stos {

namespace Grandad {

// Traverse the live grid in approach order. A zero cell blocks the chair.
template<int Width, int Height>
int reachableCells(const byte (&grid)[Width][Height], int startX, int startY, Common::Point (&cells)[Width * Height]) {
	if (startX < 0 || startX >= Width || startY < 0 || startY >= Height || !grid[startX][startY])
		return 0;

	bool visited[Width][Height] = {};
	int count = 0;
	cells[count++] = Common::Point(startX, startY);
	visited[startX][startY] = true;
	const int dx[] = {-1, 1, 0, 0};
	const int dy[] = {0, 0, -1, 1};
	for (int i = 0; i < count; ++i) {
		for (uint d = 0; d < ARRAYSIZE(dx); ++d) {
			const int x = cells[i].x + dx[d];
			const int y = cells[i].y + dy[d];
			if (x < 0 || x >= Width || y < 0 || y >= Height || !grid[x][y] || visited[x][y])
				continue;
			visited[x][y] = true;
			cells[count++] = Common::Point(x, y);
		}
	}
	return count;
}

} // namespace Grandad

} // namespace Stos

#endif
