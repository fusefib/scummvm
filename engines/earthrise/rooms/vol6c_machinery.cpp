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

// ROOM117 machinery, wrench and access controls.

namespace Earthrise {

namespace {

// Room/routine-specific values of the native special attribute.
enum {
	kMachineryExitCode = 5,
	kMachineryGooCode = 6
};

} // End of anonymous namespace

bool Route::prepareMachinery(uint16 from) {
	_machineAFrame = _machineBFrame = 1;
	for (uint row = 1; row < kDepthRowCount; ++row)
		_state.depth[row] = row <= 64 ? 5 : row <= 142 ? 3 : 1;
	if (!loadHeldImages("R117DA", 8, 22, 54, 1, false) || !loadHeldImages("R117DB", 8, 30, 45, 1, false) ||
			!loadHeldImages("R117MA", 4, 20, 16, 1, true) || !loadHeldImages("R117MB", 4, 26, 13, 1, true) ||
			!loadHeldImages("R117GOO", 8, 16, 64, 1, true) || !loadHeldImages("R117NOWR", 1, 22, 16, 1, false))
		return false;
	_state.left = 2;
	CharacterState &actor = _state.character;
	if (from == 116 || from == 118)
		actor.setPositionAndDirection(from == 116 ? 2 : 65, from == 116 ? 105 : 88,
				from == 116 ? kDirectionRight : kDirectionDown);
	return true;
}

bool Route::drawMachineryEntry(byte code) {
	if (code != kDoorApproachCode && !draw(_room.pixels, _images[7].icon, 3, 82))
		return false;
	if (_state.flags[kFlagRoom117DoorOpen] && (!loadRoomAttributes("R117ATRO") || !draw(_room.pixels, _images[8].icon, 61, 78)))
		return false;
	const IconData &cover = _images.back().icon;
	return !_state.inventory[kInventoryWrench] || draw(_room.pixels, cover, cover.x / 2, cover.y);
}

bool Route::updateMachinery() {
	if (turboRandomRealScaled(_state.randomSeed, 20) == 0)
		_machineAFrame = turboRandom(_state.randomSeed, 4) + 1;
	if (turboRandomRealScaled(_state.randomSeed, 20) == 0)
		_machineBFrame = turboRandom(_state.randomSeed, 4) + 1;
	advancePanel(6, 8);
	return draw(_work, _images[15 + _machineAFrame].icon, 125, 113) &&
			draw(_work, _images[19 + _machineBFrame].icon, 79, 33) &&
			draw(_work, _images[kMachineryGooBank + _state.panelFrame - 1].icon, 144, 1);
}

bool Route::moveMachinery() {
	if (!updateLadder())
		return false;
	CharacterState &actor = _state.character;
	if ((int16)actor.x < (int16)_state.left)
		actor.room = 116;
	if (_state.specialCode == kMachineryExitCode)
		actor.room = 118;
	if (actor.room != 117)
		return changeRoom();
	if (_state.specialCode == kMachineryGooCode)
		return dissolveInGoo();
	if (!daemon())
		return false;
	if (decompressing())
		return true;
	const byte code = actorSpecial();
	const bool opening = _doorCode == kSpecialNone && code == kDoorApproachCode;
	if ((opening || (_doorCode == kDoorApproachCode && code == kSpecialNone)) &&
			!playDoorToCompletion(0, 8, 3, 82, opening, opening ? kSoundCueOpenCabinet : kSoundCueCloseCabinet))
		return false;
	_doorCode = code;
	return true;
}

bool Route::machineryCommand(ParsedCommand &parsed) {
	if (parsed.matches("PANEL") && !parsed.addWord("CONSOLE"))
		return false;
	const bool upper = (int16)_state.character.y < 50;
	if (parsed.matchesExactly("LOOK")) {
		if (upper)
			return sayOverRoomWork(kTextRoom117UpperLookFirst, _state.inventory[kInventoryWrench] ? 10 : 11);
		const GameTextId lines[] = {
			kTextRoom117LowerLookFirst, kTextRoom117LookSharedLine, kTextRoom117LowerLookThird,
			kTextRoom117LowerLookFourth, kTextRoom117LowerLookFifth, kTextRoom117LowerLookSixth,
			kTextRoom117LowerLookSeventh, kTextRoom117LowerLookEighth, kTextRoom117LowerLookNinth,
			kTextRoom117LowerLookTenth, kTextRoom117LowerLookEleventh, kTextRoom117LowerLookTwelfth
		};
		return _host.readRoomLines(lines, ARRAYSIZE(lines)) && waitOverRoomWork(0, false);
	}
	if (!_state.inventory[kInventoryWrench] && parsed.matches("LOOK WRENCH"))
		return sayOverRoomWork(atPosition(106, 28, 7) ? kTextRoom117WrenchLook : farText());
	if (parsed.matches("TAKE WRENCH")) {
		if (_state.inventory[kInventoryWrench])
			return sayOverRoomWork(kTextRoom117WrenchOwned);
		if (!atPosition(106, 28, 7))
			return sayOverRoomWork(farText());
		resetWorkFromRoom();
		if (!sayOverRoomWork(kTextRoom117WrenchTake) || !showRoomPatch(_images.back().icon, 107, 51, 10, 15))
			return false;
		if (!scoreAndPublish(15, kScoreTakeWrench))
			return false;
		_state.inventory[kInventoryWrench] = true;
		return true;
	}
	const bool lowerButton = atPosition(72, 92, 5);
	const bool press = parsed.matches("PRESS");
	if (press && !lowerButton && !atPosition(126, 32, 10))
		return sayOverRoomWork(kTextRoom117PressFar);
	if (press && upper && parsed.matches("BUTTON") &&
			!parsed.matches("UP") && !parsed.matches("DOWN")) {
		byte selected;
		if (!_host.roomMenu(kTextRoom117ButtonMenuFirst, kTextRoom117ButtonMenuSecond, 2, 10, 10, selected))
			return false;
		if (!selected)
			return true;
		if (!parsed.addWord(selected == 1 ? "UP" : "DOWN"))
			return false;
	}
	if (!upper && lowerButton && parsed.matches("LOOK BUTTON"))
		return sayOverRoomWork(kTextRoom117ButtonLook);
	if (lowerButton && parsed.matches("PRESS BUTTON")) {
		const bool opening = !_state.flags[kFlagRoom117DoorOpen];
		_state.flags[kFlagRoom117DoorOpen] = opening;
		if (!opening && !loadRoomAttributes("R117ATRC", true))
			return false;
		if (!playDoorToCompletion(8, 8, 61, 78, opening, opening ? kSoundCueOpenLock : kSoundCueCloseLock))
			return false;
		return !opening || loadRoomAttributes("R117ATRO", true);
	}
	if (parsed.matches("LOOK DOOR")) {
		Common::Array<byte> prefix, word, suffix;
		Common::Array<byte> last;
		if (!_host.readRoomPassage(kTextRoom117DoorLookFirst, 3) || !_host.text(kTextRoom117DoorStatePrefix, prefix) ||
				!_host.text(_state.flags[kFlagRoom117DoorOpen] ? kTextRoom117DoorStateOpen : kTextRoom117DoorStateClosed, word) ||
				!_host.text(kTextRoom117DoorStateSuffix, suffix) || !_host.text(kTextRoom117DoorLookLast, last))
			return false;
		prefix.push_back(word);
		prefix.push_back(suffix);
		_host._lines.push_back(Common::move(prefix));
		_host._lines.push_back(Common::move(last));
		return waitOverRoomWork(0, false);
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
