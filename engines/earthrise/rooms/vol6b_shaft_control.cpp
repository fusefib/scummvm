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

// ROOM125 shaft-control room and gate button.

namespace Earthrise {

namespace {

// Room/routine-specific values of the native special attribute.
enum {
	kShaftDoorApproachCode = 1,
	kShaftHatchApproachCode = 2
};

enum {
	kOxygenDoorBank = 6,
	kFloorHatchBank = 15,
	kFloorHatchMasks = 18,
	kOxygenDoorOpenMask = 21,
	kOxygenDoorClosedMask = 22
};

} // End of anonymous namespace

bool Route::prepareShaftControl(uint16 from) {
	for (uint row = 1; row < kDepthRowCount; ++row)
		_state.depth[row] = row <= 117 ? 7 : row <= 134 ? 5 : row <= 151 ? 3 : 1;
	if (!loadHeldImages("R125DA", 6, 36, 51, 2, false) || !loadHeldImages("R125DB", 9, 30, 47, 2, false) ||
			!loadHeldImages("R125DC", 3, 48, 8, 2, false) || !loadHeldImages("R125ATR", 3, 52, 11, 2, false) ||
			!loadHeldImages("R125ATRO", 1, 32, 11, 2, false) || !loadHeldImages("R125ATRC", 1, 32, 11, 2, false))
		return false;
	_state.top = 68;
	CharacterState &actor = _state.character;
	if (from == 112 || from == 124) {
		actor.setPosition(from == 112 ? 50 : 74, 68);
		if (from == 124)
			actor.direction = actor.lastDirection = kDirectionDown;
	} else if (from == 126) {
		actor.setPositionAndDirection(73, 145, kDirectionUp);
	}
	return true;
}

bool Route::drawShaftControlEntry(byte code) {
	if (_state.flags[kFlagOxygenDoorOpen] && (!draw(_room.pixels, _images[kOxygenDoorBank].icon, 47, 56) ||
			!drawAttributes(_images[kOxygenDoorOpenMask].icon, 47, 94)))
		return false;
	if (code != kShaftDoorApproachCode && !draw(_room.pixels, _images[5].icon, 70, 51))
		return false;
	if (code == kShaftHatchApproachCode)
		return true;
	const IconData &mask = _images[kFloorHatchMasks + 2].icon;
	return draw(_room.pixels, _images[kFloorHatchBank + 2].icon, 67, 161) && drawAttributes(mask, mask.x / 2, mask.y);
}

bool Route::moveShaftControl() {
	CharacterState &actor = _state.character;
	if ((int16)actor.y > (int16)_state.bottom) {
		if (!_host.waitForScoreVoice())
			return false;
		actor.room = 126;
	}
	if ((int16)actor.y < (int16)_state.top)
		actor.room = (int16)actor.x < 66 ? 112 : 124;
	if (actor.room != 125)
		return changeRoom();
	if (!daemon())
		return false;
	if (decompressing())
		return true;
	const byte code = actorSpecial();
	const bool opening = _doorCode == kSpecialNone;
	const byte door = opening ? code : _doorCode;
	if ((opening || !code) && door == kShaftDoorApproachCode) {
		if (!playDoorToCompletion(0, 6, 70, 51, opening, opening ? kSoundCueOpenNormal : kSoundCueCloseNormal))
			return false;
	} else if ((opening || !code) && door == kShaftHatchApproachCode) {
		if (!publishCue(opening ? kSoundCueOpenLock : kSoundCueCloseLock))
			return false;
		// This floor hatch changes the collision mask on every frame.
		for (uint i = 0; i < 3; ++i) {
			const uint frame = opening ? 2 - i : i;
			if (!draw(_room.pixels, _images[kFloorHatchBank + frame].icon, 67, 161))
				return false;
			copy(_room.pixels, _work, 67, 161, 24, 8);
			const IconData &mask = _images[kFloorHatchMasks + frame].icon;
			if (!drawAttributes(mask, mask.x / 2, mask.y))
				return false;
			if (!waitForStep())
				return false;
			copy(_work, _live, 67, 161, 24, 8);
		}
	}
	_doorCode = code;
	return true;
}

bool Route::toggleShaftControlDoor() {
	if (!atPosition(59, 69, 3))
		return sayOverRoomWork(farText());
	const bool opening = !_state.flags[kFlagOxygenDoorOpen];
	if (!opening && !drawAttributes(_images[kOxygenDoorClosedMask].icon, 47, 94))
		return false;
	if (!playDoorToCompletion(kOxygenDoorBank, 9, 47, 56, opening, opening ? kSoundCueOpenNormal : kSoundCueCloseNormal))
		return false;
	if (opening && !drawAttributes(_images[kOxygenDoorOpenMask].icon, 47, 94))
		return false;
	_state.flags[kFlagOxygenDoorOpen] = !_state.flags[kFlagOxygenDoorOpen];
	return true;
}

} // End of namespace Earthrise
