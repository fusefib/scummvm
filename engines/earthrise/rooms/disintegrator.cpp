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

#include "earthrise/earthrise.h"

// ROOM31 and ROOM117 share the disintegration sequence.

namespace Earthrise {

bool Route::dissolveInGoo() {
	CharacterState &actor = _state.character;
	actor.figureCount = 1;
	if (!walkManually(kDirectionDown, 1))
		return false;
	_host.present();

	const bool machinery = _state.roomNumber == 117;
	const int poolX = machinery ? 144 : 100, poolY = machinery ? 1 : 130;
	const int poolWidth = machinery ? 8 : 25, poolHeight = machinery ? 64 : 21;
	{
		IconData body[18];
		for (uint i = 0; i < ARRAYSIZE(body); ++i) {
			const char *prefix = machinery ? (!_state.flags[kFlagHelmetWorn] && i < 8 ? "R117GNH" : "R117G") : "R31DIS";
			if (!_resources.loadIcon(roomResourceArchive(_state.roomNumber), numberedResourceName(prefix, i + 1), body[i]) ||
					body[i].width != 20 || body[i].height != 33)
				return false;
		}
		if (!sayOverRoomWork(machinery ? kTextRoom117FatalOpeningFirst : kTextRoom31DisintegrationIntroFirst,
				machinery ? 4 : 6, machinery ? 10 : 1))
			return false;
		// The two rooms cycle through the same poses. ROOM117 also repairs the
		// pool beneath the falling goo and publishes the actor first.
		static const byte kDissolveFrames[] = {1, 2, 3, 4, 5, 6, 7, 8, 5, 6, 7, 8, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18};
		const int x = (int16)actor.x, y = (int16)actor.y;
		for (uint i = 0; i < ARRAYSIZE(kDissolveFrames); ++i) {
			if (++_state.panelFrame > (machinery ? 8 : 4))
				_state.panelFrame = 1;
			copy(_room.pixels, _work, x, y, 10, 33);
			if (machinery)
				copy(_room.pixels, _work, poolX, poolY, poolWidth, poolHeight);
			const IconData &pool = _images[(machinery ? kMachineryGooBank : 0) + _state.panelFrame - 1].icon;
			if (!draw(_work, pool, poolX, poolY) || !draw(_work, body[kDissolveFrames[i] - 1], x, y))
				return false;
			if (machinery)
				copy(_work, _live, x, y, 10, 33);
			copy(_work, _live, poolX, poolY, poolWidth, poolHeight);
			if (!machinery)
				copy(_work, _live, x, y, 10, 33);
			if (!_host.roomHold(200))
				return false;
		}
	}
	if (!sayOverRoomWork(machinery ? kTextRoom117FatalClosingFirst : kTextRoom31DisintegrationTerminalFirst, 3, 1))
		return false;
	if (!_host.readRoomPassage(machinery ? kTextRoom117FatalDeath : kTextRoom31DisintegrationFinal, 1))
		return false;
	return publishCue(kSoundCueTaps) && waitOverRoomWork(0, true) && _host.postGameMenu();
}

} // End of namespace Earthrise
