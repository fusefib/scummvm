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

// ROOM15 antenna lock, cover and wires. ROOM36 communications airlock door and ladder.

namespace Earthrise {

bool Route::moveCommunicationsAirlock() {
	if (!updateLadder() || !daemon())
		return false;
	if (decompressing())
		return true;
	CharacterState &actor = _state.character;
	if (_state.inventory[kInventoryBadge] && actor.x > _state.right && actor.y >= 92 && actor.y <= 98)
		return changeRoom(35);
	if (actor.y < _state.top) {
		actor.room = 15;
		return sayOverRoomWork(kTextRoom36VerticalAirlockFirst, 2) && changeRoom();
	}
	const byte code = actorSpecial();
	static const Door kAirlockDoor = {0, 104, 74, 13, 62, kDoorApproachCode, 10};
	return !_state.inventory[kInventoryBadge] || updateProximityDoor(code, kAirlockDoor);
}

uint Route::antennaBoxStage() const {
	if (!_state.flags[kFlagAntennaPowered])
		return kCutWires;
	if (!_state.flags[kFlagAntennaBoxCoverAttached])
		return kRemoveCover;
	return _state.flags[kFlagAntennaBoxLocked] ? 0 : kUnlockBox;
}

bool Route::inspectAntennaBox(bool lock) {
	const uint stage = lock ? 0 : antennaBoxStage();
	static const GameTextId kBoxStateDescriptions[] = {
		kTextRoom15BoxClosedFirst, kTextRoom15BoxUnlocked, kTextRoom15BoxOpen, kTextRoom15BoxCutFirst
	};
	const GameTextId first = lock ? kTextRoom15LookLockFirst : kBoxStateDescriptions[stage];
	GameTextId lines[] = {first, (GameTextId)(first + 1)};
	if (!_host.readRoomLines(lines, stage == 0 || stage == kCutWires ? 2 : 1))
		return false;
	IconData figure;
	if (!_resources.loadIcon(roomResourceArchive(15), numberedResourceName("R15P", stage + 1), figure))
		return false;
	resetWorkFromRoom();
	return showItemFigure(figure, 18);
}

bool Route::changeAntennaBox(BoxAction action, GameTextId reply, ScoreFlag award) {
	IconData overlay;
	if (!_resources.loadIcon(roomResourceArchive(15), numberedResourceName("R15O", action), overlay))
		return false;
	if (action == kUnlockBox)
		_state.flags[kFlagAntennaBoxLocked] = false;
	resetWorkFromRoom();
	if (!draw(_room.pixels, overlay, overlay.x / 2, overlay.y))
		return false;
	copy(_room.pixels, _work, 60, 121, 17, 21);
	if (!_host.roomMove())
		return false;
	if (action == kRemoveCover)
		_state.flags[kFlagAntennaBoxCoverAttached] = false;
	else if (action == kCutWires)
		_state.flags[kFlagAntennaPowered] = false;
	copy(_work, _live, 60, 121, 17, 21);
	if (!sayOverRoomWork(reply, action == kCutWires ? 3 : 2))
		return false;
	scoreOnce(action == kCutWires ? 5 : 7, award);
	return true;
}

bool Route::antennaBoxCommand(ParsedCommand &parsed) {
	CharacterState &actor = _state.character;
	const bool wire = parsed.matches("WIRE");
	const bool lock = parsed.matches("LOCK") || parsed.matches("DIAL");
	const bool far = ABS((int)actor.x - 66) > 10 || ABS((int)actor.y - 132) > 10;
	if (wire && _state.flags[kFlagAntennaBoxCoverAttached])
		return sayOverRoomWork(kTextRoom15WireHidden);
	if (wire && far)
		return sayOverRoomWork(farText());
	if (lock && !_state.flags[kFlagAntennaBoxLocked])
		return sayOverRoomWork(kTextRoom15LockDetachedFirst, 2);
	if (far && (lock || parsed.matches("BOX")))
		return sayOverRoomWork(farText());
	if (parsed.matchesExactly("LOOK BOX") || parsed.matchesExactly("LOOK WIRE"))
		return inspectAntennaBox(false);
	if (parsed.matchesExactly("LOOK LOCK"))
		return inspectAntennaBox(true);
	if (parsed.matchesExactly("TAKE WIRE"))
		return sayOverRoomWork(kTextRoom15TakeWireFirst, 2);
	if (parsed.matchesExactly("LOOK DIAL"))
		return sayOverRoomWork(kTextRoom15LookDialFirst, 4);
	if (parsed.matchesExactly("TURN LOCK"))
		return sayOverRoomWork(kTextRoom15TurnLock);
	if (parsed.matches("TURN DIAL")) {
		const bool right = parsed.matches("RIGHT");
		const bool left = parsed.matches("LEFT");
		if (!right && !left)
			return sayOverRoomWork(kTextRoom15MissingDirectionFirst, 2);
		int number = 1;
		while (number <= 10 && !parsed.containsWord(Common::String::format("%d", number)))
			++number;
		if (number > 10)
			return sayOverRoomWork(parsed.containsWord("0") ? kTextRoom15ZeroFirst : kTextRoom15MissingNumberFirst, 2);
		if (actor.combo == 0 && right && number == 3)
			actor.combo = 1;
		else if (actor.combo == 1 && left && number == 1)
			actor.combo = 2;
		else if (actor.combo == 2 && right && number == 6)
			actor.combo = 3;
		else if (actor.combo == 3 && left && number == 4)
			return changeAntennaBox(kUnlockBox, kTextRoom15UnlockFirst, kScoreUnlockAntennaBox);
		// Correct intermediate turns use the same acknowledgment.
		return sayOverRoomWork(kTextRoom15DialNothingHappens);
	}
	if (parsed.matchesExactly("CLOSE BOX"))
		return _state.flags[kFlagAntennaBoxCoverAttached] ? sayOverRoomWork(kTextRoom15AlreadyClosed) : sayOverRoomWork(kTextRoom15CoverLostFirst, 2);
	if (parsed.matches("PANEL") && !parsed.addWord("COVER"))
		return false;
	if (parsed.matchesExactly("OPEN BOX") || parsed.matchesExactly("REMOVE COVER") ||
			parsed.matchesExactly("OPEN COVER") || parsed.matchesExactly("TAKE COVER")) {
		if (_state.flags[kFlagAntennaBoxLocked] || !_state.flags[kFlagAntennaBoxCoverAttached])
			return sayOverRoomWork(_state.flags[kFlagAntennaBoxLocked] ? kTextRoom15OpenLocked : kTextRoom15AlreadyOpen);
		return changeAntennaBox(kRemoveCover, kTextRoom15OpenCoverFirst, kScoreRemoveAntennaBoxCover);
	}
	if (parsed.matchesExactly("CUT WIRE")) {
		if (!_state.inventory[kInventoryCutters])
			return sayOverRoomWork(kTextRoom15MissingCuttersFirst, 2);
		byte selected;
		if (!_host.roomMenu(kTextRoom15MenuFirst, kTextRoom15MenuSecond, 2, 1, 4, selected))
			return false;
		if (selected == 2)
			return changeAntennaBox(kCutWires, kTextRoom15CutWiresFirst, kScoreCutAntennaWires);
		return _state.flags[kFlagMultiuse42] ? sayOverRoomWork(kTextRoom15DeclineDoneFirst, 2) : sayOverRoomWork(kTextRoom15DeclineOpenFirst, 3);
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
