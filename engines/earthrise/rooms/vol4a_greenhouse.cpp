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
#include "common/util.h"

// ROOM55 garden approach, ROOM56 vines and gate, and ROOM59 lamp shelf.

namespace Earthrise {

bool Route::prepareGreenhouse(uint16 from) {
	CharacterState &actor = _state.character;
	const uint16 room = _state.roomNumber;
	if (room == 55) {
		setDepthBands(1, 117, 140);
		if (!loadHeldImages("R55D", 10, 22, 55, 1, true))
			return false;
		_state.left = 10;
		_state.right = 145;
		if (from == 54) {
			actor.setPosition(10, 83);
		} else if (from == 56) {
			actor.x = 145;
		}
		actor.y = MIN<uint16>(134, actor.y);
	} else if (room == 56) {
		setDepthBands(1, 142);
		if (!loadHeldImages("R56D", 10, 26, 59, 1, true) || !loadHeldImages("R56UNCUT", 1, 22, 48, 1, true) ||
				!loadHeldImages("R56ATRC", 1, 32, 21, 1, true) || !loadHeldImages("R56ATRO", 1, 32, 21, 1, true) ||
				!loadHeldImages("R56CUT", 1, 20, 45, 1, true))
			return false;
		_state.left = 2;
		_state.right = 137;
		if (from == 55) {
			actor.x = 2;
		} else if (from == 59) {
			actor.setPosition(137, 85);
		}
	} else {
		setDepthBands(1, 126);
		if (!loadHeldImages("R59NOL", 1, 18, 8, 1, true))
			return false;
		_state.left = 33;
		if (from == 56)
			actor.setPosition(33, 87);
	}
	return true;
}

bool Route::moveGreenhouse() {
	CharacterState &actor = _state.character;
	if (_state.roomNumber == 55) {
		if ((int16)actor.x < (int16)_state.left) {
			actor.room = 54;
		} else if ((int16)actor.x > (int16)_state.right) {
			actor.room = 56;
		} else {
			static const Door kGreenhouseDoor = {0, 14, 65, -1, -1, kFirstDoorCode, 10};
			return updateProximityDoor(actorSpecial(), kGreenhouseDoor);
		}
	} else if (_state.roomNumber == 56) {
		if (actor.x < _state.left)
			actor.room = 55;
		else if (actor.x > _state.right)
			actor.room = 59;
	} else if (actor.x < _state.left) {
		actor.room = 56;
	}
	return actor.room == _state.roomNumber || changeRoom();
}

bool Route::greenhouseCommand(const ParsedCommand &parsed) {
	const CharacterState &actor = _state.character;
	if (_state.roomNumber == 55) {
		if (parsed.matches("TAKE LAMP LADDER") ||
				(_state.inventory[kInventoryLadder] && parsed.matches("CLIMB LADDER")))
			return sayOverRoomWork(kTextRoom55LadderResponseFirst, 2);
	} else if (_state.roomNumber == 59) {
		const bool nearLamp = ABS((int)actor.x - 57) <= 5 && ABS((int)actor.y - 82) <= 5;
		if (parsed.matches("LOOK SHELF")) {
			const GameTextId ids[] = {
				kTextRoom59LookShelf,
				_state.inventory[kInventoryLamp] ? kTextRoom59LookShelfAbsent : kTextRoom59LookShelfPresent
			};
			return _host.sayRoomText(ids, ARRAYSIZE(ids));
		}
		if (parsed.matches("LOOK LIGHT"))
			return sayOverRoomWork(kTextRoom59LookLight);
		if (!_state.inventory[kInventoryLamp] && parsed.matches("LOOK LAMP"))
			return nearLamp ? sayOverRoomWork(kTextRoom59LookLampFirst, 2) : sayOverRoomWork(farText());
		if (parsed.matches("TAKE LIGHT"))
			return sayOverRoomWork(kTextRoom59TakeLightFirst, 3);
		if (parsed.matches("TAKE LAMP")) {
			if (_state.inventory[kInventoryLamp])
				return sayOverRoomWork(kTextRoom59TakeOwned);
			if (!nearLamp)
				return sayOverRoomWork(farText());
			if (!sayOverRoomWork(kTextRoom59TakeSuccess) || !showRoomPatch(_images[0].icon, 58, 91, 9, 8))
				return false;
			_state.inventory[kInventoryLamp] = true;
			scoreOnce(15, kScoreTakeLamp);
			return true;
		}
	} else {
		return gardenDoorCommand(parsed);
	}
	return commonCommand(parsed);
}

bool Route::gardenDoorCommand(const ParsedCommand &parsed) {
	const CharacterState &actor = _state.character;
	const bool nearDoor = ABS((int)actor.x - 130) <= 6 && ABS((int)actor.y - 91) <= 6;
	const bool cut = _state.flags[kFlagVinesCut];
	const bool open = _state.flags[kFlagGreenhouseDoorOpen];
	if (!open && !cut && parsed.matches("OPEN DOOR"))
		return sayOverRoomWork(kTextRoom56OpenDoorFirst, 4);
	if (parsed.matches("LOOK DOOR")) {
		const GameTextId detail = cut ? kTextRoom56LookDoorCutFirst : kTextRoom56LookDoorUncutFirst;
		const GameTextId ids[] = {
			open ? kTextRoom56LookDoorOpen : kTextRoom56LookDoorClosed,
			detail, (GameTextId)(detail + 1), (GameTextId)(detail + 2)
		};
		return _host.sayRoomText(ids, ARRAYSIZE(ids));
	}
	if (parsed.matches("LOOK VINES"))
		return sayOverRoomWork(kTextRoom56LookVinesFirst, cut ? 6 : 3);
	if (parsed.matches("PUSH VINES"))
		return nearDoor ? sayOverRoomWork(kTextRoom56PushVinesFirst, 2) : sayOverRoomWork(farText());
	if (!cut && (parsed.matches("CARDSLOT") || parsed.matches("BUTTON")))
		return sayOverRoomWork(kTextRoom56HiddenControls);
	if (parsed.matches("LOOK BUTTON"))
		return sayOverRoomWork(kTextRoom56LookButton);
	if (parsed.matches("LOOK SLOT"))
		return sayOverRoomWork(kTextRoom56LookSlot);
	if (parsed.matches("PUT CARD SLOT"))
		return sayOverRoomWork(kTextRoom56PutCardSlot);
	if (parsed.matches("CUT VINES") || parsed.matches("REMOVE VINES") ||
			parsed.matches("CLEAR VINES")) {
		if (cut)
			return sayOverRoomWork(kTextRoom56AlterAlready);
		if (!nearDoor)
			return sayOverRoomWork(farText());
		if (parsed.matches("HACKSAW"))
			return _state.inventory[kInventoryHacksaw] ? sayOverRoomWork(kTextRoom56HacksawRefusalFirst, 3) :
					sayOverRoomWork(kTextRoom56HacksawMissing);
		if (!parsed.matches("KNIFE"))
			return sayOverRoomWork(kTextRoom56NonKnife);
		if (!_state.inventory[kInventoryKnife])
			return sayOverRoomWork(kTextRoom56KnifeMissing);
		if (!_host.readRoomPassage(kTextRoom56CutSuccessFirst, 4) ||
				!draw(_room.pixels, _images[9].icon, 128, 65) || !draw(_room.pixels, _images[13].icon, 135, 75))
			return false;
		copy(_room.pixels, _work, 128, 65, 20, 59);
		if (!waitOverRoomWork(0, false) || !_host.roomMove())
			return false;
		copy(_work, _live, 128, 65, 20, 59);
		_state.flags[kFlagVinesCut] = true;
		scoreOnce(8, kScoreCutVines);
		return true;
	}
	if (parsed.matches("PRESS BUTTON")) {
		if (!nearDoor)
			return sayOverRoomWork(farText());
		if (actor.y <= 86)
			return sayOverRoomWork(kTextRoom56ButtonVertical);
		_state.flags[kFlagGreenhouseDoorOpen] = !open;
		if (open && !drawAttributes(_images[11].icon, 128, 105))
			return false;
		if (!playDoorToCompletion(0, 10, 128, 65, !open, open ? kSoundCueCloseNormal : kSoundCueOpenNormal))
			return false;
		return open || drawAttributes(_images[12].icon, 128, 105);
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
