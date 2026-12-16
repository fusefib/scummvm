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

// ROOM126 emergency shaft, ladder, chains and jump.

namespace Earthrise {

namespace {

// Room/routine-specific values of the native special attribute.
enum {
	kShaftFallCode = 6
};

} // End of anonymous namespace

bool Route::prepareLadderRoom(uint16 from) {
	setDepthBands(1, 137);
	if (!loadHeldImages("R126CUT", 1, 28, 53, 0, true) || !loadHeldImages("R126L", 7, 28, 53, 0, true) ||
			!loadHeldImages("R126GONE", 1, 28, 53, 0, true) || !loadHeldImages("R126ATRL", 1, 32, 46, 0, true) ||
			!loadHeldImages("R126D", 5, 10, 54, 1, false) || !loadHeldImages("R126SC", 4, 10, 11, 0, true))
		return false;
	_state.top = 3;
	_state.left = 25;
	CharacterState &actor = _state.character;
	if (from == 125) {
		actor.setPositionAndDirection(25, 99, kDirectionRight);
	} else if (from == 149) {
		actor.setPosition(108, 3);
	}
	return true;
}

bool Route::drawLadderEntry() {
	if (!_state.inventory[kInventoryBadge] && !loadRoomAttributes("R126ATRD"))
		return false;
	if (_state.flags[kFlagLadderChainsCut] && !draw(_room.pixels, _images[0].icon, 106, 85))
		return false;
	if (_state.inventory[kInventoryLadder] || _state.flags[kFlagCrackBridged]) {
		const IconData &mask = _images[9].icon;
		if (!draw(_room.pixels, _images[8].icon, 106, 85) || !drawAttributes(mask, mask.x / 2, mask.y))
			return false;
	}
	return draw(_room.pixels, _images[actorSpecial() == kDoorApproachCode ? 10 : 14].icon, 32, 84);
}

bool Route::moveLadderRoom() {
	if (!updateLadder())
		return false;
	CharacterState &actor = _state.character;
	if ((int16)actor.x < (int16)_state.left)
		actor.room = 125;
	if ((int16)actor.y < (int16)_state.top)
		actor.room = 149;
	if (actor.room != 126)
		return changeRoom();
	if (_state.specialCode == kShaftFallCode) {
		if (!fall((int16)actor.x, (int16)actor.y, 110, 7, 2))
			return false;
		actor.y = 100;
		actor.direction = kDirectionNone;
		actor.lastDirection = kDirectionDown;
		_state.flags[kFlagOnLadder] = false;
		return sayOverRoomWork(kTextRoom126Fall);
	}
	if (!daemon())
		return false;
	if (decompressing())
		return true;
	const byte code = actorSpecial();
	if (!_state.inventory[kInventoryBadge]) {
		_doorCode = code;
		return true;
	}
	static const Door kShaftDoor = {10, 32, 84, 6, 54, kDoorApproachCode, 5};
	return updateProximityDoor(code, kShaftDoor);
}

bool Route::jumpPose(const IconData &pose, int xPacked, int y, uint milliseconds) {
	if (!_host.roomHold(milliseconds))
		return false;
	copy(_room.pixels, _work, xPacked - 1, y - 1, 12, 40);
	if (!compositeFigure3D(_room, pose, xPacked, y, 7, _work))
		return false;
	copy(_work, _live, xPacked - 1, y - 1, 12, 40);
	return true;
}

bool Route::jumpToRungs() {
	IconData jumps[8];
	if (!loadFrames(roomResourceArchive(126), "R126J", jumps, ARRAYSIZE(jumps)))
		return false;
	CharacterState &actor = _state.character;
	const int dx = (int16)(actor.x - 107), dy = (int16)(actor.y - 94);
	if (!walkManually(dx > 0 ? kDirectionLeft : kDirectionRight, MAX(1, ABS(dx))) ||
			!walkManually(dy > 0 ? kDirectionUp : kDirectionDown, MAX(1, ABS(dy))))
		return false;
	const int xPacked = (int16)actor.x;
	int y = (int16)actor.y - 5;
	for (uint frame = 0; frame < 4; ++frame)
		if (!jumpPose(jumps[frame], xPacked, y, 200))
			return false;
	for (uint frame = 4; frame < 8; ++frame)
		if (!jumpPose(jumps[frame], xPacked, --y, 2))
			return false;
	uint milliseconds = 2;
	// Both poses are drawn at row 56 as the jump slows toward the rungs.
	for (; y >= 56; --y)
		if (!jumpPose(jumps[7], xPacked, y, ++milliseconds))
			return false;
	for (y = 56; y >= 54; --y)
		if (!jumpPose(jumps[6], xPacked, y, ++milliseconds))
			return false;
	actor.y = 55;
	actor.direction = kDirectionNone;
	_state.flags[kFlagOnLadder] = true;
	copy(_room.pixels, _work, xPacked - 1, 53, 12, 40);
	if (!_host.roomMove())
		return false;
	copy(_work, _live, xPacked - 1, 53, 12, 40);
	return true;
}

bool Route::ladderRoomCommand(const ParsedCommand &parsed) {
	const bool near = atPosition(108, 96, 5);
	const bool removed = _state.inventory[kInventoryLadder] || _state.flags[kFlagCrackBridged];
	if (parsed.matches("LOOK CHAINS")) {
		if (!near)
			return sayOverRoomWork(farText());
		return _state.flags[kFlagLadderChainsCut] ? sayOverRoomWork(kTextRoom126LookChainsCutFirst, 4) : sayOverRoomWork(kTextRoom126LookChainsIntactFirst, 5);
	}
	if (parsed.matches("CUT CHAINS")) {
		if (!near)
			return sayOverRoomWork(farText());
		if (!_state.inventory[kInventoryHacksaw])
			return sayOverRoomWork(kTextRoom126CutNoHacksawFirst, 2);
		if (_state.flags[kFlagLadderChainsCut])
			return sayOverRoomWork(kTextRoom126CutAlready);
		if (!sayOverRoomWork(kTextRoom126CutSuccessFirst, 2) || !showRoomPatch(_images[0].icon, 106, 85, 14, 53))
			return false;
		_state.flags[kFlagLadderChainsCut] = true;
		return scoreAndPublish(7, kScoreCutLadderChains);
	}
	if (parsed.matches("TAKE LADDER")) {
		if (removed)
			return sayOverRoomWork(kTextRoom126TakeOwned);
		if (!near)
			return sayOverRoomWork(farText());
		if (_state.flags[kFlagOnLadder])
			return sayOverRoomWork(kTextRoom126TakeStandingFirst, 2);
		if (!_state.flags[kFlagLadderChainsCut])
			return sayOverRoomWork(kTextRoom126TakeChainedFirst, 3);
		if (!sayOverRoomWork(kTextRoom126TakeSuccessFirst, 2) ||
				!playDoorToCompletion(0, 9, 106, 85, false, kSoundCueNone) || !drawAttributes(_images[9].icon, 106, 83))
			return false;
		if (!scoreAndPublish(15, kScoreTakeLadder))
			return false;
		_state.inventory[kInventoryLadder] = true;
		return true;
	}
	if (!removed && parsed.matches("LOOK LADDER"))
		return sayOverRoomWork(kTextRoom126LookLadderFirst, _state.flags[kFlagLadderChainsCut] ? 7 : 6);
	if (removed && parsed.matches("JUMP"))
		return atPosition(108, 96, 10) ? jumpToRungs() : sayOverRoomWork(farText());
	return commonCommand(parsed);
}

} // End of namespace Earthrise
