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

// ROOM105 magnet pickup and commands for switching the carried magnet on and off.

namespace Earthrise {

bool Route::prepareMagnetRoom(uint16 from) {
	for (uint row = 1; row < kDepthRowCount; ++row)
		_state.depth[row] = row <= 95 ? 10 : row <= 106 ? 8 : row <= 117 ? 6 : row <= 133 ? 4 : 2;
	if (!loadHeldImages("R105D", 7, 50, 9, 1, true) || !loadHeldImages("R105ATR", 7, 52, 8, 1, true) ||
			!loadHeldImages("R105NOM", 1, 26, 13, 1, true))
		return false;
	if (from == 107) {
		CharacterState &actor = _state.character;
		actor.setPositionAndDirection(76, _state.bottom, kDirectionUp);
	}
	return true;
}

bool Route::drawMagnetRoomEntry(byte code) {
	if (code != kFirstDoorCode && (!draw(_room.pixels, _images[6].icon, 71, 145) || !drawAttributes(_images[13].icon, 71, 145)))
		return false;
	return !_state.inventory[kInventoryMagnet] || draw(_room.pixels, _images[14].icon, 80, 115);
}

bool Route::moveMagnetRoom() {
	if ((int16)_state.character.y > (int16)_state.bottom) {
		if (!_host.waitForScoreVoice())
			return false;
		return changeRoom(107);
	}
	const byte code = actorSpecial();
	const bool open = _doorCode == kSpecialNone && code == kFirstDoorCode;
	if (open || (_doorCode == kFirstDoorCode && code == kSpecialNone)) {
		if (!publishCue(open ? kSoundCueOpenNormal : kSoundCueCloseNormal))
			return false;
		for (int step = 0; step < 6; ++step) {
			const int index = open ? 5 - step : step + 1;
			if (!draw(_room.pixels, _images[index].icon, 71, 145) || !drawAttributes(_images[7 + index].icon, 71, 145))
				return false;
			copy(_room.pixels, _work, 71, 145, 25, 9);
			if (!waitForStep())
				return false;
			copy(_work, _live, 71, 145, 25, 9);
		}
	}
	_doorCode = code;
	return true;
}

bool Route::magnetRoomCommand(const ParsedCommand &parsed) {
	if (parsed.matches("LOOK BENCH")) {
		const bool owned = _state.inventory[kInventoryMagnet];
		const GameTextId lines[] = {
			kTextRoom105Bench,
			owned ? kTextRoom105BenchAbsent : kTextRoom105BenchPresentFirst,
			kTextRoom105BenchPresentSecond
		};
		return _host.readRoomLines(lines, owned ? 2 : 3) && waitOverRoomWork(0, false);
	}
	if (!_state.inventory[kInventoryMagnet] && parsed.matches("LOOK MAGNET"))
		return sayOverRoomWork(kTextRoom105MagnetLookFirst, 3);
	if (parsed.matches("TAKE MAGNET")) {
		if (_state.inventory[kInventoryMagnet])
			return sayOverRoomWork(kTextRoom105MagnetOwned);
		if (!atPosition(81, 105, 10))
			return sayOverRoomWork(farText());
		if (!sayOverRoomWork(kTextRoom105MagnetTakeFirst, 2))
			return false;
		_state.inventory[kInventoryMagnet] = true;
		if (!showRoomPatch(_images[14].icon, 80, 115, 13, 13))
			return false;
		scoreOnce(15, kScoreTakeMagnet);
		return true;
	}
	return commonCommand(parsed);
}

bool Route::magnetCommand(const ParsedCommand &parsed, bool &handled) {
	const bool on = parsed.matches("TURN MAGNET ON");
	handled = true;
	if (on || parsed.matches("TURN MAGNET OFF")) {
		GameTextId message;
		if (!_state.inventory[kInventoryMagnet])
			message = kTextGlobalMagnetMissing;
		else if (on && !_state.character.magnetPower)
			message = kTextGlobalMagnetDepleted;
		else if (on)
			message = _state.flags[kFlagMagnetOn] ? kTextGlobalMagnetAlreadyOn : kTextGlobalMagnetOn;
		else
			message = _state.flags[kFlagMagnetOn] ? kTextGlobalMagnetOff : kTextGlobalMagnetAlreadyOff;
		if (!_host.readRoomPassage(message, 1))
			return false;
		if (_state.inventory[kInventoryMagnet] && (!on || _state.character.magnetPower))
			_state.flags[kFlagMagnetOn] = on;
		return waitOverRoomWork(0, false);
	}
	if (_state.inventory[kInventoryMagnet] && parsed.matches("EXAM MAGNET")) {
		IconData figure;
		const GameTextId lines[] = {
			kTextCarryMagnetFirst, kTextCarryMagnetSecond,
			_state.flags[kFlagMagnetOn] ? kTextCarryMagnetOn : kTextCarryMagnetOff,
			kTextCarryPowerPrefix
		};
		if (!loadItemFigure(kTextCarryMagnetFigureName, figure) || !_host.readRoomLines(lines, ARRAYSIZE(lines)))
			return false;
		return appendItemPower(_state.character.magnetPower) && showItemFigure(figure, 1);
	}
	handled = false;
	return true;
}

} // End of namespace Earthrise
