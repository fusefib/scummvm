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

#ifndef SLICKROCK_BRANCH_H
#define SLICKROCK_BRANCH_H

#include "common/array.h"
#include "common/path.h"
#include "common/ptr.h"
#include "common/str.h"

namespace Graphics {
struct WinCursorGroup;
}

namespace SlickRock {

struct BranchTable {
	struct Choice {
		int16 side, target;
	};
	struct Point {
		int16 start, end, count, index;
	};

	Common::Array<Choice> choices;
	Common::Array<Point> points;
	bool read(const Common::Path &path, bool optional = false);
	int find(int frame) const;
	int target(const Point &point, int side) const;
};

class Branch {
public:
	Branch() : _active(-1), _cursor(-1) {}
	~Branch();
	bool open(const Common::Path &movie, const Common::String &overrideName);
	bool interactive() const { return !_table.points.empty(); }
	void close();
	void mouse(int frame, int mouseX, int width);

	// Called before decoding. Both input and result are zero-based.
	// A negative result ends the movie without drawing that frame.
	int next(int frame, int mouseX, int width);
	int segueIndex() const;

private:
	BranchTable _table;
	Common::SharedPtr<Graphics::WinCursorGroup> _cursors[3];
	int _active, _cursor;
};

} // End of namespace SlickRock

#endif // SLICKROCK_BRANCH_H
