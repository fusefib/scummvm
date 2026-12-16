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

// ROOM99 and ROOM100 residence passages, doors and exits.

namespace Earthrise {

bool Route::prepareResidencePassage(uint16 from) {
	const bool west = _state.roomNumber == 99;
	if (west) {
		_state.top = 85;
		_state.right = 138;
		memset(_state.depth, 7, sizeof(_state.depth));
		if (!loadHeldImages("R99DA", 6, 36, 52, 1, true) || !loadHeldImages("TPANEL", kTunnelPanelFrames, 22, 9, 1, true, "VOLUMEX"))
			return false;
	} else {
		_images.resize(12);
		for (uint i = 0; i < 6; ++i) {
			if (!loadHeldImage(_images[i], numberedResourceName("R100D", i + 1), roomResourceArchive(100), 38, 55, 1, true) ||
					!loadHeldImage(_images[6 + i], numberedResourceName("TPANEL", i + 1), "VOLUMEX", 22, 9, 1, true))
				return false;
		}
		_state.left = 2;
		_state.right = 156;
		_state.bottom = 101;
		memset(_state.depth, 7, sizeof(_state.depth));
	}
	CharacterState &actor = _state.character;
	if (west && from == 88) {
		actor.setPositionAndDirection(40, 86, kDirectionDown);
	} else if (west && from == 100) {
		actor.setPosition(137, 94);
	} else if (!west && (from == 99 || from == 102)) {
		actor.setPosition(from == 99 ? 3 : 155, 94);
	} else if (!west && from == 135) {
		actor.setPositionAndDirection(83, 100, kDirectionUp);
	}
	return true;
}

bool Route::moveResidencePassage() {
	const bool west = _state.roomNumber == 99;
	const byte code = actorSpecial();
	if (west) {
		static const Door kQuartersDoor = {0, 36, 68, 18, 52, kRoom99DoorApproachCode, 6};
		if (!updateProximityDoor(code, kQuartersDoor))
			return false;
	} else if (code != _doorCode) {
		const bool opening = code != kSpecialNone;
		const SoundCueCode sound = opening ? kSoundCueOpenNormal : kSoundCueCloseNormal;
		if (!playDoorToCompletion(0, 6, 78, 79, opening, sound, 0, 0))
			return false;
		_doorCode = opening ? 1 : 0;
	}
	CharacterState &actor = _state.character;
	const int x = (int16)actor.x, y = (int16)actor.y;
	if (west) {
		if (x > _state.right)
			actor.room = 100;
		else if (y < _state.top)
			actor.room = 88;
	} else {
		if (x > _state.right)
			actor.room = 102;
		if (x < _state.left)
			actor.room = 99;
		if (y > _state.bottom)
			actor.room = 135;
	}
	return finishRoomMove();
}

} // End of namespace Earthrise
