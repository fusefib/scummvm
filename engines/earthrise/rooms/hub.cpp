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

// ROOM45 and ROOM108 are the upper and lower hubs. ROOM75 is the elevator between them.

namespace Earthrise {

// Both station levels use the same floor codes and small actor at each passage.
// Code 1 serves both the north and south passages.
static const struct {
	byte upstairs, downstairs;
	byte x, y;
	byte direction;
} kHubPassages[] = {
	{66, 123,  72, 148, kDirectionUp}, // South half of code 1
	{44, 102,  72,  33, kDirectionDown}, // North half of code 1
	{46, 106,  93,  49, kDirectionDownLeft},
	{49,  34, 101,  90, kDirectionLeft},
	{60, 114,  91, 131, kDirectionUpLeft},
	{75,  75,  51, 130, kDirectionUpRight},
	{76, 127,  43,  90, kDirectionRight},
	{77, 132,  52,  49, kDirectionDownRight}
};

void Route::placeHubActor(uint16 from) {
	for (uint i = 0; i < ARRAYSIZE(kHubPassages); ++i) {
		if (from == (_state.roomNumber == 45 ? kHubPassages[i].upstairs : kHubPassages[i].downstairs)) {
			_state.character.setPositionAndDirection(kHubPassages[i].x, kHubPassages[i].y, kHubPassages[i].direction);
			return;
		}
	}
}

bool Route::finishHubMove() {
	const byte code = actorSpecial();
	if (code) {
		const uint passage = code == 1 && (int16)_state.character.y >= 80 ? 0 : code;
		return changeRoom(_state.roomNumber == 45 ? kHubPassages[passage].upstairs : kHubPassages[passage].downstairs);
	}
	return daemon();
}

bool Route::prepareElevator(uint16 from) {
	_state.top = 84;
	memset(_state.depth, 7, sizeof(_state.depth));
	if (!loadHeldImages("R75D", 6, 36, 55, 1, true) || !loadHeldImages("R75S", 2, 12, 13, 1, true))
		return false;
	if ((int16)from > 0) {
		_state.flags[kFlagMultiuse41] = from == 45;
		_state.character.setPositionAndDirection(69, 85, kDirectionDown);
	}
	return true;
}

bool Route::elevatorCommand(ParsedCommand &parsed) {
	if (!parsed.matches("PRESS"))
		return commonCommand(parsed);
	const CharacterState &actor = _state.character;
	if ((int16)actor.y < 87)
		return sayOverRoomWork(kTextRoom75Doorway);
	if (ABS((int)actor.x - 84) > 3 || ABS((int)actor.y - 87) > 3)
		return sayOverRoomWork(farText());

	bool up = parsed.matches("UP");
	if (!up && !parsed.matches("DOWN")) {
		if (!parsed.matches("BUTTON"))
			return commonCommand(parsed);
		byte selection;
		if (!_host.roomMenu(kTextRoom75MenuFirst, kTextRoom75MenuSecond, 2, 10, 10, selection))
			return false;
		if (!selection)
			return true;
		up = selection == 1;
		if (!parsed.addWord(up ? "UP" : "DOWN"))
			return false;
	}
	if (!sayOverRoomWork(up ? kTextRoom75UpStart : kTextRoom75DownStart, 1, 2))
		return false;
	if (_state.flags[kFlagMultiuse41] == up)
		return sayOverRoomWork(kTextRoom75Stationary, 1, 2);
	if (!playDoorToCompletion(0, 6, 68, 67, false, kSoundCueCloseNormal) ||
			!sayOverRoomWork(kTextRoom75Travel, 1, 2))
		return false;
	const IconData &status = _images[up ? 6 : 7].icon;
	if (!draw(_room.pixels, status, 61, 86) || !draw(_work, status, 61, 86) || !draw(_live, status, 61, 86) ||
			!playDoorToCompletion(0, 6, 68, 67, true, kSoundCueOpenNormal))
		return false;
	_state.flags[kFlagMultiuse41] = up;
	return true;
}

} // End of namespace Earthrise
