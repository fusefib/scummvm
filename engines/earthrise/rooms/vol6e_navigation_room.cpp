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
#include "earthrise/random.h"

// ROOM113 navigation computer and wiring repair.

namespace Earthrise {

bool Route::prepareNavigationRoom(uint16 from) {
	_tapeIdle = _tapeSteps = _tapeFrame = _tapeDirection = 1;
	_flashY = 0;
	_state.computerSoundCountdown = 1;
	setDepthBands(1, 124);
	if (!loadHeldImages("R113TD", 4, 32, 17, 1, true) || !loadHeldImages("R113CP", 8, 28, 9, 1, true) ||
			!loadHeldImages("R113D", 6, 24, 60, 1, false) || !loadHeldImages("R113CL", 12, 14, 29, 1, true))
		return false;
	_state.left = 21;
	if (from == 111)
		_state.character.setPosition(21, 87);
	return true;
}

bool Route::drawNavigationEntry(byte code) {
	return draw(_room.pixels, _images[0].icon, 43, 67) && draw(_room.pixels, _images[18].icon, 80, 86) &&
			(code == kFirstDoorCode || draw(_room.pixels, _images[17].icon, 24, 66)) &&
			(!_state.flags[kFlagNavigationRepaired] || drawRoomIcon("R113FIX", 121, 72));
}

bool Route::updateNavigationComputer() {
	if (!_state.flags[kFlagNavigationRepaired])
		return true;
	if (_tapeIdle) {
		if (!--_tapeIdle) {
			_tapeSteps = turboRandomRealScaled(_state.randomSeed, 15) + 5;
			_tapeDirection = 2 * (int)turboRandomRealScaled(_state.randomSeed, 2) - 1;
		}
	} else {
		_tapeFrame += _tapeDirection;
		if (!_tapeFrame)
			_tapeFrame = 4;
		else if (_tapeFrame == 5)
			_tapeFrame = 1;
		if (!draw(_work, _images[_tapeFrame - 1].icon, 43, 67))
			return false;
		if (!--_tapeSteps)
			_tapeIdle = turboRandomRealScaled(_state.randomSeed, 30) + 1;
	}
	_flashY = 0;
	if (turboRandomRealScaled(_state.randomSeed, 10) == 1) {
		_flashY = 86 + 10 * turboRandomRealScaled(_state.randomSeed, 3);
		const IconData &flash = _images[4 + turboRandomRealScaled(_state.randomSeed, 8)].icon;
		if (!draw(_room.pixels, flash, 66, _flashY) || !draw(_work, flash, 66, _flashY))
			return false;
	}
	advancePanel(4, 12);
	return draw(_work, _images[17 + _state.panelFrame].icon, 80, 86);
}

void Route::publishNavigationComputer() {
	if (!_state.flags[kFlagNavigationRepaired])
		return;
	copy(_work, _live, 43, 67, 16, 17);
	if (_flashY)
		copy(_work, _live, 66, _flashY, 14, 9);
	copy(_work, _live, 80, 86, 7, 29);
}

bool Route::moveNavigationRoom() {
	advanceComputerSound(_state.flags[kFlagNavigationRepaired]);
	CharacterState &actor = _state.character;
	if ((int16)actor.x < (int16)_state.left && (int16)actor.y >= 85 && (int16)actor.y <= 91)
		return changeRoom(111);
	const byte code = actorSpecial();
	if (code != _doorCode && code <= kFirstDoorCode &&
			!playDoorToCompletion(12, 6, 24, 66, code == kFirstDoorCode, code ? kSoundCueOpenNormal : kSoundCueCloseNormal))
		return false;
	_doorCode = code;
	return true;
}

bool Route::navigationCommand(ParsedCommand &parsed) {
	if (parsed.matches("PANEL") && !parsed.addWord("BOX"))
		return false;
	const bool look = parsed.matches("LOOK");
	const bool box = parsed.matches("BOX");
	const bool powered = _state.flags[kFlagNavigationRepaired];
	if (look && parsed.matches("COMPUTER"))
		return powered ? sayOverRoomWork(kTextRoom113ComputerActiveFirst, 2) : sayOverRoomWork(kTextRoom113ComputerInactive);
	if (look && (parsed.matches("TAPE") || parsed.matches("DRIVE")))
		return powered ? sayOverRoomWork(kTextRoom113DriveActiveFirst, 3) : sayOverRoomWork(kTextRoom113DriveInactive);
	if ((parsed.matches("SWITCH") || parsed.matches("TURN")) && parsed.matches("ON"))
		return sayOverRoomWork(kTextRoom113SwitchOn);
	if (look && box) {
		if (!atPosition(117, 98, 10))
			return sayOverRoomWork(farText());
		const GameTextId lines[] = {
			kTextRoom113BoxCommonFirst, kTextRoom113BoxCommonSecond,
			powered ? kTextRoom113BoxActiveFirst : kTextRoom113BoxInactiveFirst,
			powered ? kTextRoom113BoxActiveSecond : kTextRoom113BoxInactiveSecond,
			kTextRoom113BoxInactiveThird
		};
		return _host.readRoomLines(lines, powered ? 4 : 5) && waitOverRoomWork(0, false);
	}
	const bool link = parsed.matches("LINK");
	const bool wire = parsed.matches("WIRE");
	const bool put = parsed.matches("PUT");
	const bool fix = parsed.matches("FIX") || parsed.matches("REPLACE");
	if (look && link)
		return powered ? sayOverRoomWork(kTextRoom113LinkActiveFirst, 3) : sayOverRoomWork(kTextRoom113LinkInactiveFirst, 4);
	if (fix && link && !wire) {
		if (powered)
			return sayOverRoomWork(kTextRoom113RepairAlready);
		return parsed.matches("WITH") ? sayOverRoomWork(kTextRoom113RepairWrongQualifierFirst, 2) :
				sayOverRoomWork(kTextRoom113RepairMissingQualifierFirst, 3);
	}
	if (put && link && parsed.matches("IN") && box)
		return sayOverRoomWork(kTextRoom113PutLink);
	if (wire && ((fix && link) || (box && (put || parsed.matches("INSTALL"))))) {
		if (powered)
			return sayOverRoomWork(kTextRoom113QualifiedRepairAlready);
		if (!atPosition(115, 97, 8))
			return sayOverRoomWork(farText());
		if (!_state.inventory[kInventoryWire])
			return sayOverRoomWork(kTextRoom113RepairMissingWire);
		if (!_state.flags[kFlagWireStripped])
			return sayOverRoomWork(kTextRoom113RepairInsulatedFirst, 4);
		IconData repair;
		if (!_host.readRoomPassage(kTextRoom113RepairSuccessFirst, 7) ||
				!_resources.loadIcon(roomResourceArchive(113), "R113FIX", repair))
			return false;
		resetWorkFromRoom();
		if (!waitOverRoomWork(0, false) || !draw(_room.pixels, repair, 121, 72) ||
				!draw(_work, repair, 121, 72) || !_host.roomMove())
			return false;
		copy(_work, _live, 121, 72, 6, 38);
		_state.flags[kFlagNavigationRepaired] = true;
		_state.inventory[kInventoryWire] = false;
		return scoreAndPublish(30, kScoreRepairNavigation) && _host.waitForScoreVoice();
	}
	if (powered && look && wire)
		return sayOverRoomWork(kTextRoom113WireRepairedFirst, 2);
	return commonCommand(parsed);
}

} // End of namespace Earthrise
