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

#include "slickrock/congo/branch.h"

#include "common/file.h"
#include "common/formats/winexe.h"
#include "graphics/cursorman.h"
#include "graphics/wincursor.h"

namespace SlickRock {

Branch::~Branch() {
	close();
}

void Branch::close() {
	if (_cursor >= 0) {
		CursorMan.popCursor();
		CursorMan.popCursorPalette();
		_cursor = -1;
	}
	_active = -1;
}

bool Branch::open(const Common::Path &movie, const Common::String &overrideName) {
	_active = -1;

	// Several river routes use the same SMK with different JMP tables.
	Common::String name = overrideName;
	name.trim();
	Common::Path path = movie;
	if (name.empty()) {
		path.removeExtension();
		path = path.append(".JMP");
	} else {
		if (name.contains('/') || name.contains('\\') || name.contains(':') || name.contains(".."))
			return false;
		path = movie.getParent().join(name);
	}

	if (!_table.read(path, name.empty()))
		return false;

	// SMKVIDEO 4:0d21 loads the neutral, left and right cursors.
	if (!_table.points.empty() && !_cursors[0]) {
		Common::ScopedPtr<Common::WinResources> resources(Common::WinResources::createFromEXE(Common::Path("SMKDATA.DLL")));
		if (resources) {
			for (int i = 0; i < 3; ++i)
				_cursors[i].reset(Graphics::WinCursorGroup::createCursorGroup(resources.get(), i ? i : 3));
		}
	}
	return true;
}

bool BranchTable::read(const Common::Path &path, bool optional) {
	choices.clear();
	points.clear();
	Common::File file;
	if (!file.open(path))
		return optional;

	const int count = file.readSint16LE();
	if (count < 0 || 4 + 4 * count > file.size())
		return false;
	choices.resize(count);
	for (int i = 0; i < count; ++i) {
		Choice &choice = choices[i];
		choice.side = file.readSint16LE();
		choice.target = file.readSint16LE();
		if (choice.target < 1)
			return false;
	}

	const int rows = file.readSint16LE();
	if (rows < 0 || 4 + 4 * count + 8 * rows != file.size())
		return false;
	points.resize(rows);
	for (int i = 0; i < rows; ++i) {
		Point &point = points[i];
		point.start = file.readSint16LE();
		point.end = file.readSint16LE();
		point.count = file.readSint16LE();
		point.index = file.readSint16LE();
		// The last word is a result on terminal rows and a choice offset otherwise.
		if (point.count < 0 || (point.count && (point.index < 0 || point.index + point.count > count)))
			return false;
	}
	return !file.err() && !file.eos();
}

int BranchTable::find(int frame) const {
	// SMKVIDEO 4:0dbe uses the first qualifying row in file order.
	// MTL33 contains an out-of-order duplicate at the end.
	for (uint i = 0; i < points.size(); ++i)
		if (points[i].end >= frame)
			return i;
	return -1;
}

int Branch::segueIndex() const {
	return _active < 0 ? -1 : _table.points[_active].index;
}

void Branch::mouse(int frame, int mouseX, int width) {
	if (_active < 0)
		return;
	const int start = _table.points[_active].start;
	const int side = start < 0 || frame < start ? 0 : (mouseX <= width / 2 ? 1 : 2);
	if (side == _cursor || !_cursors[side] || _cursors[side]->cursors.empty())
		return;
	if (_cursor < 0) {
		CursorMan.pushCursor(nullptr, 0, 0, 0, 0, 0);
		CursorMan.pushCursorPalette(nullptr, 0, 0);
		CursorMan.showMouse(true);
	}
	CursorMan.replaceCursor(_cursors[side]->cursors.front().cursor);
	_cursor = side;
}

int Branch::next(int frame, int mouseX, int width) {
	if (_table.points.empty())
		return frame;
	if (_active < 0)
		_active = _table.find(frame);
	mouse(frame, mouseX, width);
	if (_active < 0 || _table.points[_active].end != frame)
		return frame;

	const BranchTable::Point &point = _table.points[_active];
	if (!point.count)
		return -1;

	// The timer polls the pointer in movie-client coordinates. A start
	// of -1 takes the first choice unconditionally, including back jumps.
	const int side = mouseX <= width / 2 ? 1 : 2;
	for (int i = 0; i < point.count; ++i) {
		const BranchTable::Choice &choice = _table.choices[point.index + i];
		if (point.start == -1 || choice.side == side) {
			// SMKVIDEO selects the next row with the original target,
			// but SmackGoto converts that one-based target before decoding.
			_active = _table.find(choice.target);
			mouse(choice.target, mouseX, width);
			return choice.target - 1;
		}
	}
	_active = _table.find(frame + 1);
	mouse(frame + 1, mouseX, width);
	return frame;
}

} // End of namespace SlickRock
