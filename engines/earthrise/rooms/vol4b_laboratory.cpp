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

// ROOM62 laboratory note and ROOM63 notepad, cabinets and bee jar.

namespace Earthrise {

bool Route::prepareLaboratory(uint16 from) {
	CharacterState &actor = _state.character;
	if (_state.roomNumber == 62) {
		_state.top = 83;
		if (!loadHeldImages("R62D", 6, 36, 56, 1, true) || !loadHeldImages("R62BK", 5, 14, 15, 1, true) ||
				!loadHeldImages("R62DS", 5, 36, 20, 1, true))
			return false;
		setDepthBands(0, 145);
		if (from == 61) {
			actor.setPositionAndDirection(89, 84, kDirectionDown);
		} else if (from == 63) {
			actor.x = 147;
		}
		return true;
	}

	_state.left = 2;
	setDepthBands(1, 128, 135);
	_images.resize(2 * kLabCabinetFrames);
	for (uint frame = 0; frame < kLabCabinetFrames; ++frame) {
		if (!loadHeldImage(_images[frame], numberedResourceName("R63IN", frame + 1),
				roomResourceArchive(63), 34, 34, 1, true) ||
				!loadHeldImage(_images[kLabEmptyCabinetBank + frame], numberedResourceName("R63OUT", frame + 1),
						roomResourceArchive(63), 34, 34, 1, true))
			return false;
	}
	if (from == 62)
		actor.x = 3;
	return true;
}

bool Route::moveLaboratory() {
	if (_state.roomNumber == 62) {
		const byte code = actorSpecial();
		if (code != _doorCode) {
			static const Door kLabDoor = {0, 83, 61, 18, 56, kFirstDoorCode, 6};
			return beginDoor(kLabDoor, code == kFirstDoorCode);
		}
	}
	return finishLaboratoryMove();
}

bool Route::finishLaboratoryMove() {
	CharacterState &actor = _state.character;
	if (_state.roomNumber == 62) {
		if ((int16)actor.y < (int16)_state.top)
			actor.room = 61;
		else if ((int16)actor.x > (int16)_state.right)
			actor.room = 63;
	} else if (actor.x < _state.left) {
		actor.room = 62;
	}
	return finishRoomMove();
}

bool Route::runLabCabinet(bool open) {
	const uint bank = _state.inventory[kInventoryBee] ? kLabEmptyCabinetBank : 0;
	if (!publishCue(open ? kSoundCueOpenCabinet : kSoundCueCloseCabinet))
		return false;
	for (uint step = 0; step < kLabCabinetFrames; ++step) {
		const IconData &frame = _images[bank + (open ? step : kLabCabinetFrames - 1 - step)].icon;
		if (!draw(_live, frame, 142, 90) || !_host.roomHold(100))
			return false;
	}
	const IconData &endpoint = _images[bank + (open ? kLabCabinetFrames - 1 : 0)].icon;
	if (!draw(_work, endpoint, 142, 90) || !draw(_room.pixels, endpoint, 142, 90))
		return false;
	_state.flags[kFlagLabCabinetOpen] = open;
	return true;
}

bool Route::laboratoryCommand(ParsedCommand &parsed) {
	CharacterState &actor = _state.character;
	if (_state.roomNumber == 62) {
		if (!parsed.matches("READ NOTE"))
			return commonCommand(parsed);
		if (ABS((int)actor.x - 37) > 15 || ABS((int)actor.y - 138) > 15)
			return sayOverRoomWork(farText());
		if (!sayOverRoomWork(kTextRoom62NotePage1First, 11))
			return false;
		return _host.readRoomPassage(kTextRoom62NotePage2First, 10) &&
				_host.appendRoomPassage(kTextRoom62NoteRepeatedLine, 1) && waitOverRoomWork(0, false) &&
				sayOverRoomWork(kTextRoom62NotePage3First, 10);
	}

	const bool look = parsed.matches("LOOK");
	if (look && (parsed.matches("PAD") || parsed.matches("NOTES"))) {
		if (ABS((int)actor.x - 11) > 5 || ABS((int)actor.y - 113) > 5)
			return sayOverRoomWork(farText());
		if (!sayOverRoomWork(kTextRoom63NotePage1First, 13) || !sayOverRoomWork(kTextRoom63NotePage2First, 12))
			return false;
		// Native SCORE(66) addresses the command length immediately after
		// SCORED[1..65]. The cursor and retained command characters survive.
		if (!actor.commandString[0]) {
			actor.commandString[0] = 1;
			actor.score += 10;
			_state.pendingScoreFeedback = true;
			_cues.push_back(kSoundCueScore);
		}
		return true;
	}
	bool filing = parsed.matches("FILING");
	bool storage = parsed.matches("STORAGE");
	if (!filing && !storage && parsed.matches("CABINET")) {
		byte selected;
		if (!_host.roomMenu(kTextRoom63CabinetMenuFirst, kTextRoom63CabinetMenuSecond, 2, 10, 10, selected))
			return false;
		if (!selected)
			return true;
		filing = selected == 1;
		storage = selected == 2;
		if (!parsed.addWord(filing ? "FILING" : "STORAGE"))
			return false;
	}
	const bool open = parsed.matches("OPEN");
	if ((open && filing) || parsed.matches("READ FILES")) {
		if (!atPosition(76, 91, 7))
			return sayOverRoomWork(kTextRoom63FilingFarFirst, 4);
		scoreOnce(10, kScoreReadLabFiles); // The WDS response follows the score.
	}
	const bool farStorage = ABS((int)actor.x - 133) > 10 || ABS((int)actor.y - 118) > 10;
	const bool opened = _state.flags[kFlagLabCabinetOpen];
	const bool carried = _state.inventory[kInventoryBee];
	if (storage && ((open && !opened) || (parsed.matches("CLOSE") && opened)))
		return farStorage ? sayOverRoomWork(farText()) : runLabCabinet(!opened);
	if (storage && look) {
		if (opened)
			return carried ? sayOverRoomWork(kTextRoom63StorageOpenHeld) :
					sayOverRoomWork(kTextRoom63StorageOpenPresentFirst, 2);
		if (carried)
			return sayOverRoomWork(kTextRoom63StorageSharedLine, 2);
		const GameTextId ids[] = {
			kTextRoom63StorageSharedLine,
			kTextRoom63StorageClosedPresentSecond,
			kTextRoom63StorageClosedPresentThird
		};
		return _host.readRoomLines(ids, ARRAYSIZE(ids)) && waitOverRoomWork(0, false);
	}
	const bool bee = parsed.matches("BEE") || parsed.matches("JAR");
	const bool take = bee && opened && parsed.matches("TAKE");
	const bool put = bee && storage && parsed.matches("PUT");
	if (take) {
		if (carried)
			return sayOverRoomWork(kTextRoom63TakeAlreadyHeld);
		if (farStorage)
			return sayOverRoomWork(farText());
		if (!_state.flags[kFlagZeldAlive])
			return sayOverRoomWork(kTextRoom63TakeFlagClearFirst, 2);
	} else if (bee && look && !carried && opened) {
		return sayOverRoomWork(kTextRoom63LookBee);
	} else if (put) {
		const int16 location = (int16)actor.beeIn;
		if (!carried)
			return sayOverRoomWork(kTextRoom63LookBee);
		if (location >= kBeeDeadInCylinder50)
			return sayOverRoomWork(kTextRoom63ReturnDead);
		if (location > kBeeInJar0)
			return sayOverRoomWork(kTextRoom63ReturnOutsideJarFirst, 3);
		if (!opened)
			return sayOverRoomWork(kTextRoom63ReturnClosed);
		if (farStorage)
			return sayOverRoomWork(farText());
	} else {
		return commonCommand(parsed);
	}
	const GameTextId ids[] = {
		kTextRoom63TransferSuccess,
		take ? kTextRoom63TakeSuccessSecond : kTextRoom63ReturnSuccessSecond
	};
	const IconData &endpoint = _images[take ? kLabEmptyCabinetOpen : kLabFullCabinetOpen].icon;
	if (!_host.readRoomLines(ids, ARRAYSIZE(ids)) || !draw(_work, endpoint, 142, 90) ||
			!draw(_room.pixels, endpoint, 142, 90) || !waitOverRoomWork(0, false))
		return false;
	if (take)
		actor.beeIn = kBeeInJar0;
	else
		_state.inventory[kInventoryBee] = _state.inventory[kInventoryJar] = false;
	if (!draw(_live, endpoint, 142, 90))
		return false;
	if (take) {
		_state.inventory[kInventoryBee] = _state.inventory[kInventoryJar] = true;
		scoreOnce(15, kScoreTakeBee);
	} else if (!_state.flags[kFlagZeldAlive]) {
		scoreOnce(10, kScoreReturnBee);
	}
	return true;
}

} // End of namespace Earthrise
