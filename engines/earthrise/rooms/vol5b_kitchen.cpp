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

// ROOM136 cake, ROOM137 kitchen knife and ROOM138 pantry cylinder.

namespace Earthrise {

bool Route::prepareKitchen(uint16 from) {
	CharacterState &actor = _state.character;
	const uint16 room = _state.roomNumber;
	if (room == 136) {
		setDepthBands(1, 121, 132);
		if (!loadHeldImages("R136BD", 5, 44, 10, 1, true) || !loadHeldImages("R136DR", 5, 12, 56, 1, true))
			return false;
		_state.top = 62;
		_state.bottom = 133;
		_state.right = 150;
		if (from == 137) {
			actor.setPosition((int16)actor.x < 80 ? 51 : 102, 62);
		} else if (from == 133) {
			actor.setPositionAndDirection(77, 133, kDirectionUp);
		} else if (from == 134) {
			actor.setPositionAndDirection(150, 86, kDirectionLeft);
		}
	} else if (room == 137) {
		setDepthBands(1, 112, 125);
		if (!loadHeldImages("R137D", 12, 32, 48, 1, true) || !loadHeldImages("R137NOK", 1, 10, 9, 1, true) ||
				!loadHeldImages("R137ATRO", 1, 42, 6, 1, true) || !loadHeldImages("R137ATRC", 1, 42, 6, 1, true))
			return false;
		_state.top = 58;
		if (from == 138) {
			actor.setPosition(74, _state.top);
		} else if (from == 136) {
			actor.setPosition((int16)actor.x < 84 ? 36 : 118, _state.bottom);
		}
	} else {
		memset(_state.depth + 1, 7, sizeof(_state.depth) - 1);
		if (!loadHeldImages("R138NOC", 1, 6, 15, 1, true))
			return false;
		_state.bottom = 138;
		if (from == 137)
			actor.setPosition(53, 138);
	}
	return true;
}

bool Route::moveKitchen() {
	CharacterState &actor = _state.character;
	const uint16 room = _state.roomNumber;
	if (room == 136) {
		if ((int16)actor.x > (int16)_state.right) {
			actor.room = 134;
		} else if ((int16)actor.y > (int16)_state.bottom) {
			actor.room = 133;
		} else if ((int16)actor.y < (int16)_state.top) {
			actor.room = 137;
		} else {
			return updateDoorPair(actorSpecial(), 0, 5, 72, 136, 145, 68);
		}
	} else if (room == 137) {
		if ((int16)actor.y < (int16)_state.top)
			actor.room = 138;
		else if ((int16)actor.y > (int16)_state.bottom)
			actor.room = 136;
	} else if ((int16)actor.y > (int16)_state.bottom) {
		actor.room = 137;
	}
	return actor.room == room || changeRoom();
}

bool Route::kitchenCommand(const ParsedCommand &parsed) {
	const bool take = parsed.matches("TAKE");
	if (_state.roomNumber == 136) {
		if (parsed.matches("CAKE")) {
			if (!_state.inventory[kInventoryCake] && parsed.matches("LOOK"))
				return sayOverRoomWork(kTextRoom136LookCakeFirst, 4);
			if (take) {
				if (_state.inventory[kInventoryCake])
					return sayOverRoomWork(kTextRoom136CakeOwnedFirst, 2);
				if (!atPosition(121, 86, 15))
					return sayOverRoomWork(farText());
				if (!(_state.flags[kFlagCakeEaten] ? sayOverRoomWork(kTextRoom136RepeatCakeFirst, 2) :
						sayOverRoomWork(kTextRoom136FirstCake)))
					return false;
				if (!scoreAndPublish(5, kScoreTakeCake))
					return false;
				_state.inventory[kInventoryCake] = true;
				return true;
			}
		}
	} else {
		return kitchenItemCommand(parsed, take);
	}
	return commonCommand(parsed);
}

bool Route::kitchenItemCommand(const ParsedCommand &parsed, bool take) {
	const bool knife = _state.roomNumber == 137;
	const uint item = knife ? kInventoryKnife : kInventoryCylinder;
	if (knife && parsed.matches("LOOK TABLE")) {
		const GameTextId ids[] = {
			kTextRoom137LookTableFirst, kTextRoom137LookTableSecond,
			_state.inventory[item] ? kTextRoom137TableKnifeOwned : kTextRoom137TableKnifePresent
		};
		return _host.readRoomLines(ids, ARRAYSIZE(ids)) && waitOverRoomWork(0, false);
	}
	if (knife && !_state.inventory[item] && parsed.matches("LOOK KNIFE"))
		return sayOverRoomWork(atPosition(88, 98, 12) ? kTextRoom137LookKnife : farText());
	if (!knife && parsed.matches("LOOK CYLINDERS"))
		return _state.inventory[item] ? sayOverRoomWork(kTextRoom138CylinderOwnedFirst, 3) :
				sayOverRoomWork(kTextRoom138CylinderPresentFirst, 8);
	if (take && parsed.matches(knife ? "KNIFE" : "CYLINDER")) {
		if (_state.inventory[item])
			return knife ? sayOverRoomWork(kTextRoom137KnifeOwned) :
					sayOverRoomWork(kTextRoom138CylinderAlreadyOwnedFirst, 4);
		if (knife ? !atPosition(88, 98, 12) : !atPosition(90, 90, 10))
			return sayOverRoomWork(farText());
		if (!(knife ? sayOverRoomWork(kTextRoom137TakeKnifeFirst, 2) : sayOverRoomWork(kTextRoom138TakeCylinderFirst, 5)))
			return false;
		_state.inventory[item] = true;
		const IconData &patch = _images[knife ? 12 : 0].icon;
		if (!showRoomPatch(patch, knife ? 91 : 101, knife ? 109 : 98, patch.width / 2, patch.height))
			return false;
		scoreOnce(15, knife ? kScoreTakeKnife : kScoreTakeCylinder);
		return true;
	}
	if (knife && parsed.matches("PRESS BUTTON")) {
		if (!atPosition(82, 58, 5))
			return sayOverRoomWork(farText());
		const bool opening = !_state.flags[kFlagRoom137DoorOpen];
		_state.flags[kFlagRoom137DoorOpen] = opening;
		if (!opening && !drawAttributes(_images[14].icon, 70, 87))
			return false;
		if (!playDoorToCompletion(0, 12, 71, 43, opening, opening ? kSoundCueOpenNormal : kSoundCueCloseNormal))
			return false;
		return !opening || drawAttributes(_images[13].icon, 70, 87);
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
