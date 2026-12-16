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

// Rooms 118-122 share the maintenance passage layout. ROOM120 contains the damaged cable.

namespace Earthrise {

namespace {

struct Passage {
	byte left, right;
	byte leftRoom, rightRoom;
};

const Passage kPassages[] = {
	{9, 144, 119, 117}, {2, 139, 120, 118}, {5, 141, 121, 119},
	{1, 139, 0, 120}, {4, 148, 111, 0}
};

} // End of anonymous namespace

void Route::prepareMaintenancePassage(uint16 from) {
	const uint room = _state.roomNumber;
	const Passage &passage = kPassages[room - 118];
	for (uint row = 1; row < kDepthRowCount; ++row)
		_state.depth[row] = 7;
	_state.left = passage.left;
	_state.right = passage.right;
	CharacterState &actor = _state.character;
	if (from && from == passage.leftRoom) {
		actor.setPosition(passage.left, 93);
		if (room == 122)
			actor.direction = actor.lastDirection = kDirectionRight;
	} else if (from && from == passage.rightRoom) {
		actor.setPosition(passage.right, 93);
		if (room != 121)
			actor.direction = actor.lastDirection = kDirectionLeft;
	}
}

bool Route::moveMaintenancePassage() {
	const Passage &passage = kPassages[_state.roomNumber - 118];
	CharacterState &actor = _state.character;
	if (passage.rightRoom && (int16)actor.x > (int16)_state.right)
		actor.room = passage.rightRoom;
	if (passage.leftRoom && (int16)actor.x < (int16)_state.left)
		actor.room = passage.leftRoom;
	return actor.room == _state.roomNumber ? daemon() : changeRoom();
}

bool Route::drawRepairedCable() {
	if (!_state.flags[kFlagEngineCableRepaired])
		return true;
	IconData fixed;
	return loadValidatedIcon(fixed, "R120FIX", roomResourceArchive(120), 22, 23, 1, true) &&
			draw(_room.pixels, fixed, 64, 101);
}

bool Route::holdWeldingFrame(const IconData &frame, uint milliseconds) {
	return draw(_live, frame, 63, 88) && _host.roomHold(milliseconds);
}

bool Route::weldCable() {
	const char *archive = roomResourceArchive(120);
	const char *prefix = _state.flags[kFlagHelmetWorn] ? "R120W" : "R120WH";
	IconData frames[16];
	IconData fixed;
	for (uint i = 0; i < ARRAYSIZE(frames); ++i) {
		if (!loadValidatedIcon(frames[i], numberedResourceName(prefix, i + 1), archive, 32, 36, 1, true))
			return false;
	}
	if (!loadValidatedIcon(fixed, "R120FIX", archive, 22, 23, 1, true))
		return false;
	resetWorkFromRoom();
	const int x = (int16)_state.character.x;
	// MOVEMAN executes its first horizontal step even when X already equals 66.
	if (!walkManually(x > 66 ? kDirectionLeft : kDirectionRight, MAX(1, ABS(x - 66))) || !walkManually(kDirectionUp, 8) ||
			!draw(_live, frames[0], 63, 88) || !sayOverRoomWork(kTextRoom120RepairOpening, 1, 2))
		return false;
	for (uint frame = 2; frame <= 6; ++frame)
		if (!holdWeldingFrame(frames[frame - 1], 250))
			return false;
	static const byte kWeldingArcFrames[][5] = {{7, 8, 7, 8, 6}, {9, 10, 9, 10, 11}};
	for (uint phase = 0; phase < ARRAYSIZE(kWeldingArcFrames); ++phase) {
		const uint repeats = phase == 0 ? 2 : 6;
		for (uint cycle = 0; cycle < repeats; ++cycle) {
			for (uint step = 0; step < ARRAYSIZE(kWeldingArcFrames[phase]); ++step) {
				if (!holdWeldingFrame(frames[kWeldingArcFrames[phase][step] - 1], step == 4 ? 200 : 20))
					return false;
			}
		}
	}
	for (uint frame = 11; frame <= 16; ++frame)
		if (!holdWeldingFrame(frames[frame - 1], 250))
			return false;
	if (!draw(_room.pixels, fixed, 64, 101))
		return false;
	copy(_room.pixels, _work, 63, 88, 16, 36);
	if (!sayOverRoomWork(kTextRoom120RepairClosingFirst, 3) || !_host.roomMove())
		return false;
	if (!scoreAndPublish(30, kScoreRepairEngineCable))
		return false;
	_state.flags[kFlagEngineCableRepaired] = true;
	return true;
}

bool Route::cableCommand(const ParsedCommand &parsed) {
	if (parsed.matches("LOOK CABLE")) {
		const bool fixed = _state.flags[kFlagEngineCableRepaired];
		const GameTextId detail = fixed ? kTextRoom120CableRepairedFirst : kTextRoom120CableBrokenFirst;
		return _host.readRoomPassage(kTextRoom120CableCommonFirst, 2) &&
				_host.appendRoomPassage(detail, fixed ? 3 : 7) && waitOverRoomWork(0, false);
	}
	if (parsed.matches("FIX CABLE") || parsed.matches("CONNECT WIRE") ||
			parsed.matches("WELD WIRE")) {
		if (_state.flags[kFlagEngineCableRepaired])
			return sayOverRoomWork(kTextRoom120RepairAlready);
		if (!atPosition(65, 97, 10))
			return sayOverRoomWork(farText());
		if (parsed.matches("LASER"))
			return sayOverRoomWork(kTextRoom120RepairLaserFirst, 2);
		if (!parsed.matches("TORCH") && !parsed.matches("WELD"))
			return sayOverRoomWork(kTextRoom120RepairToolFirst, 5);
		if (!_state.inventory[kInventoryTorch])
			return sayOverRoomWork(kTextRoom120RepairMissingFirst, 2);
		return weldCable();
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
