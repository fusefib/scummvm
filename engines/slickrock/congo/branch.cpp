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

namespace SlickRock {

bool Branch::open(const Common::Path &movie, const Common::String &overrideName) {
	_choices.clear();
	_points.clear();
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

	Common::File file;
	if (!file.open(path))
		return name.empty();

	const int count = file.readSint16LE();
	if (count < 0 || 4 + 4 * count > file.size())
		return false;
	_choices.resize(count);
	for (int i = 0; i < count; ++i) {
		Choice &choice = _choices[i];
		choice.side = file.readSint16LE();
		choice.target = file.readSint16LE();
		if (choice.target < 1)
			return false;
	}

	const int points = file.readSint16LE();
	if (points < 0 || 4 + 4 * count + 8 * points != file.size())
		return false;
	_points.resize(points);
	for (int i = 0; i < points; ++i) {
		Point &point = _points[i];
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

void Branch::selectPoint(int frame) {
	// SMKVIDEO 4:0dbe uses the first qualifying row in file order.
	// MTL33 contains an out-of-order duplicate at the end.
	_active = -1;
	for (uint i = 0; i < _points.size(); ++i) {
		if (_points[i].end >= frame) {
			_active = i;
			break;
		}
	}
}

int Branch::segueIndex() const {
	return _active < 0 ? -1 : _points[_active].index;
}

int Branch::next(int frame, int mouseX, int width) {
	if (_points.empty())
		return frame;
	if (_active < 0)
		selectPoint(frame);
	if (_active < 0 || _points[_active].end != frame)
		return frame;

	const Point &point = _points[_active];
	if (!point.count)
		return -1;

	// The timer polls the pointer in movie-client coordinates. A start
	// of -1 takes the first choice unconditionally, including back jumps.
	const int side = mouseX <= width / 2 ? 1 : 2;
	for (int i = 0; i < point.count; ++i) {
		const Choice &choice = _choices[point.index + i];
		if (point.start == -1 || choice.side == side) {
			// SMKVIDEO selects the next row with the original target,
			// but SmackGoto converts that one-based target before decoding.
			selectPoint(choice.target);
			return choice.target - 1;
		}
	}
	selectPoint(frame + 1);
	return frame;
}

} // End of namespace SlickRock
