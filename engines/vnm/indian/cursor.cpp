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

#include "vnm/indian/cursor.h"
#include "vnm/graphics.h"
#include "common/file.h"
#include "graphics/cursorman.h"

namespace VNM {

namespace Indian {

Cursor::Cursor(Scene &scene) : _scene(scene), _resource(-1), _hideDepth(0) {
}

bool Cursor::set(uint16 resource) {
	return _resource == resource || install(resource);
}

bool Cursor::setHotspot(int16 x, int16 y) {
	if (_resource < 0)
		return false;
	// The pattern tools draw from different tips. Windows remembers each
	// bitmap's hotspot when switching between the tools.
	_hotspots[uint16(_resource)] = Common::Point(x, y);
	return install(uint16(_resource));
}

bool Cursor::install(uint16 resource) {
	if (resource) {
		Graphic *graphic = _scene.loadGraphic(resource);
		if (!graphic)
			return false;
		_scene.useSceneCursorPalette(true);
		const Common::Point hotspot = _hotspots.getValOrDefault(resource,
				Common::Point(graphic->width / 2, graphic->height / 2));
		CursorMan.replaceCursor(graphic->pixels.data(), graphic->width, graphic->height, hotspot.x, hotspot.y, 0);
		_scene.releaseGraphic(graphic);
	} else {
		// The Windows interpreter passes this 16x16 indexed bitmap to its
		// mouse driver at startup. A data-only installation uses the arrow.
		if (_resource < 0) {
			Common::File exe;
			if (exe.open("INDIAN.EXE") && exe.seek(0x1d800) && exe.readUint32BE() == 0x00100010 &&
					exe.readUint32BE() == 0x00100000) {
				_builtIn.resize(16 * 16);
				if (exe.read(_builtIn.data(), _builtIn.size()) != _builtIn.size())
					_builtIn.clear();
			}
		}
		if (_builtIn.empty()) {
			_scene.useSceneCursorPalette(false);
			CursorMan.setDefaultArrowCursor();
		} else {
			_scene.useSceneCursorPalette(true);
			const Common::Point hotspot = _hotspots.getValOrDefault(0, Common::Point(8, 8));
			CursorMan.replaceCursor(_builtIn.data(), 16, 16, hotspot.x, hotspot.y, 0);
		}
	}
	_resource = resource;
	return true;
}

void Cursor::show(bool visible) {
	if (visible) {
		if (_hideDepth && --_hideDepth == 0)
			CursorMan.showMouse(true);
	} else if (_hideDepth++ == 0) {
		CursorMan.showMouse(false);
	}
}

} // End of namespace Indian

} // End of namespace VNM
