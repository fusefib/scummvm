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

// Rooms 10, 14, 18, 22, 26 and 30 share the shore encounter.

namespace Earthrise {

bool Route::waterFrame(const IconData *image, int xPacked, int y, int widthPacked, int height, uint milliseconds) {
	copy(_room.pixels, _work, xPacked, y, widthPacked, height);
	if (image && !draw(_work, *image, xPacked, y))
		return false;
	copy(_work, _live, xPacked, y, widthPacked, height);
	if (milliseconds)
		return _host.roomHold(milliseconds);
	_host.present();
	return true;
}

bool Route::seaMonster() {
	const int x = (int16)_state.character.x - 2, y = (int16)_state.character.y - 4;
	const char *archive = roomResourceArchive(_state.roomNumber);
	{
		IconData frames[12];
		if (!_resources.loadIcon(archive, "SEAM1", frames[0]) || !waterFrame(&frames[0], x, y, 32, 42, 0))
			return false;
		if (!publishCue(kSoundCueAudrey) || !sayOverRoomWork(kTextSeaMonsterInitialFirst, 2, 1))
			return false;

		// ROOMSUBS loads the rest of the first bank after SAYIT, then reuses
		// those slots for SEAM13..24 only after the second acknowledgment.
		if (!loadFrames(archive, "SEAM", frames + 1, ARRAYSIZE(frames) - 1, 2))
			return false;
		for (uint i = 0; i < ARRAYSIZE(frames); ++i) {
			if (!waterFrame(&frames[i], x, y, 32, 42, 150))
				return false;
		}
		if (!sayOverRoomWork(kTextSeaMonsterWarning, 1, 1))
			return false;
		if (!loadFrames(archive, "SEAM", frames, ARRAYSIZE(frames), 13))
			return false;
		for (uint i = 0; i < 6; ++i) {
			if (!waterFrame(&frames[i], x, y, 32, 42, 150))
				return false;
		}
		for (uint cycle = 0; cycle < 4; ++cycle) {
			for (uint i = 6; i <= 10; ++i) {
				if (!waterFrame(&frames[i], x, y, 32, 42, 75))
					return false;
			}
		}
		for (uint cycle = 0; cycle < 3; ++cycle) {
			if (!waterFrame(&frames[5], x, y, 32, 42, 75) || !waterFrame(&frames[11], x, y, 32, 42, 75))
				return false;
		}
	}
	if (!sayOverRoomWork(kTextSeaMonsterFinalFirst, 3))
		return false;
	return publishCue(kSoundCueTaps) && sayOverRoomWork(kTextSeaMonsterTerminal, 1, 0, true) && _host.postGameMenu();
}

bool Route::deepWater() {
	CharacterState &actor = _state.character;
	const int x = (int16)actor.x - 3, y = (int16)actor.y - 5;
	actor.direction = kDirectionNone;
	actor.lastDirection = kDirectionDown;
	if (!moveActor())
		return false;
	_host.present();
	if (!publishCue(kSoundCueAudrey) || !sayOverRoomWork(kTextRoom18DeepWaterMotionFirst, 3, 1))
		return false;
	{
		IconData frames[18];
		if (!loadFrames(roomResourceArchive(18), "R18MON", frames, ARRAYSIZE(frames)))
			return false;
		for (uint i = 0; i < ARRAYSIZE(frames); ++i) {
			if (!waterFrame(&frames[i], x, y, 16, 43, 150))
				return false;
		}
	}
	if (!waterFrame(0, x, y, 16, 43, 150) || !sayOverRoomWork(kTextRoom18DeepWaterAftermathFirst, 5))
		return false;
	return publishCue(kSoundCueTaps) && sayOverRoomWork(kTextRoom18DeepWaterDeath, 1, 0, true) && _host.postGameMenu();
}

} // End of namespace Earthrise
