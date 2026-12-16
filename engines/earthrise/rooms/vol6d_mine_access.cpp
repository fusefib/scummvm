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

// ROOM129 mine entrance and ROOM131 equipment store with the laser and cutters.

namespace Earthrise {

bool Route::prepareMineAccess(uint16 from) {
	CharacterState &actor = _state.character;
	if (_state.roomNumber == 129) {
		if (!loadHeldImages("R129DA", 9, 24, 61, 1, true) || !loadHeldImages("R129DB", 9, 24, 61, 1, true))
			return false;
		setDepthBands(1, 129);
		_state.left = 12;
		_state.right = 134;
		if (from == 128 || from == 130)
			actor.setPosition(from == 128 ? 134 : 12, 93);
	} else {
		memset(_state.depth + 1, 7, sizeof(_state.depth) - 1);
		if (!loadHeldImages("R131NOC", 1, 10, 5, 1, true) || !loadHeldImages("R131NOL", 1, 16, 6, 1, true))
			return false;
		_state.bottom = 130;
		if (from == 130)
			actor.setPosition(67, 130);
	}
	return true;
}

bool Route::moveMineAccess() {
	CharacterState &actor = _state.character;
	if (_state.roomNumber == 131) {
		if ((int16)actor.y > (int16)_state.bottom)
			return changeRoom(130);
		return true;
	}
	if ((int16)actor.x < (int16)_state.left || (int16)actor.x > (int16)_state.right)
		return changeRoom((int16)actor.x < (int16)_state.left ? 130 : 128);
	return updateDoorPair(actorSpecial(), 0, 9, 21, 73, 123, 72);
}

bool Route::mineStoreCommand(const ParsedCommand &parsed) {
	if (parsed.matches("LOOK BIT"))
		return sayOverRoomWork(kTextRoom131LookBitFirst, 2);
	if (parsed.matches("TAKE BIT"))
		return sayOverRoomWork(kTextRoom131TakeBit);
	if (parsed.matches("LOOK SHELF")) {
		GameTextId lines[5];
		uint count = 0;
		lines[count++] = kTextRoom131ShelfFirst;
		if (!_state.inventory[kInventoryCutters])
			lines[count++] = kTextRoom131ShelfSecond;
		lines[count++] = kTextRoom131ShelfThird;
		if (!_state.inventory[kInventoryLaser])
			lines[count++] = kTextRoom131ShelfFourth;
		lines[count++] = kTextRoom131ShelfFifth;
		return _host.readRoomLines(lines, count) && waitOverRoomWork(0, false);
	}
	const bool take = parsed.matches("TAKE");
	const bool look = parsed.matches("LOOK");
	for (uint item = 0; item < 2; ++item) {
		const bool laser = item == 1;
		const uint slot = laser ? kInventoryLaser : kInventoryCutters;
		if (!parsed.matches(laser ? "LASER" : "CUTTERS"))
			continue;
		const bool owned = _state.inventory[slot];
		if ((!look || owned) && !take)
			continue;
		if (owned)
			return sayOverRoomWork(laser ? kTextRoom131LaserOwned : kTextRoom131CuttersOwned);
		const CharacterState &actor = _state.character;
		if (ABS((int)actor.x - (laser ? 63 : 48)) > 5 || ABS((int)actor.y - 86) > 5)
			return sayOverRoomWork(farText());
		if (look)
			return sayOverRoomWork(laser ? kTextRoom131LookLaserFirst : kTextRoom131LookCuttersFirst, laser ? 3 : 2);
		if (!sayOverRoomWork(laser ? kTextRoom131TakeLaserFirst : kTextRoom131TakeCuttersFirst, 2))
			return false;
		// VOL6D writes INV5 before MOVE and again after SCORE. The cutters'
		// inventory flag is set after the score acknowledgment.
		if (laser)
			_state.inventory[slot] = true;
		const IconData &patch = _images[item].icon;
		if (!showRoomPatch(patch, laser ? 64 : 52, laser ? 82 : 92, patch.width / 2, patch.height))
			return false;
		if (!scoreAndPublish(15, laser ? kScoreTakeLaser : kScoreTakeCutters))
			return false;
		_state.inventory[slot] = true;
		return true;
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
