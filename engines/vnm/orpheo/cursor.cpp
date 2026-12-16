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

#include "vnm/orpheo/cursor.h"
#include "vnm/graphics.h"
#include "common/ptr.h"
#include "graphics/cursorman.h"
#include "graphics/maccursor.h"

namespace VNM {

namespace Orpheo {

Cursor::Cursor(Scene &scene, Common::Platform platform)
	: _scene(scene), _platform(platform), _id(-1), _hideDepth(0), _triedApplication(false) {
}

bool Cursor::set(uint16 id) {
	if (_id == id)
		return true;
	if (!id) {
		CursorMan.setDefaultArrowCursor();
	} else if (_platform == Common::kPlatformMacintosh) {
		if (!_triedApplication) {
			_triedApplication = true;
			if (!_application.open(Common::Path("Are You Afraid/Are You Afraid")))
				_application.open("Are You Afraid");
		}
		Common::ScopedPtr<Common::SeekableReadStream> resource(_application.getResource(MKTAG('c', 'r', 's', 'r'), id));
		Graphics::MacCursor cursor;
		if (resource && cursor.readFromStream(*resource)) {
			CursorMan.disableCursorPalette(false);
			CursorMan.replaceCursor(&cursor);
		} else {
			CursorMan.setDefaultArrowCursor();
		}
	} else {
		Graphic *graphic = _scene.loadGraphic(id);
		if (!graphic)
			return false;
		// DOS centers on the even row stride. Its mouse driver skips
		// color 1, the magenta border around the pointer artwork.
		CursorMan.disableCursorPalette(true);
		CursorMan.replaceCursor(graphic->pixels.data(), graphic->width, graphic->height,
				(graphic->width + 1) / 2, graphic->height / 2, 1);
		_scene.releaseGraphic(graphic);
	}
	_id = id;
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

} // End of namespace Orpheo

} // End of namespace VNM
