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

// ROOM41 station security door and its black button.

namespace Earthrise {

namespace {

enum { kSecurityDoorBank = 6, kSecurityAttributes = kSecurityDoorBank + 7 };

} // End of anonymous namespace

bool Route::prepareStationGate(uint16 from) {
	_state.top = 76;
	for (uint row = 0; row < kDepthRowCount; ++row)
		_state.depth[row] = row <= 118 ? 9 : row <= 138 ? 7 : 5;
	_images.reserve(kSecurityAttributes + 2);
	if (!loadHeldImages("R41D", 6, 36, 56, 1, true) || !loadHeldImages("R41SD", 7, 38, 4, 1, true) ||
			!loadHeldImages("R41ATR", 2, 38, 4, 1, true))
		return false;
	if (from == 40 || from == 42) {
		CharacterState &actor = _state.character;
		actor.setPositionAndDirection(63, from == 40 ? _state.top + 1 : _state.bottom - 1,
				from == 40 ? kDirectionDown : kDirectionUp);
	}
	return true;
}

bool Route::drawStationGateEntry(byte code) {
	const bool closed = _state.flags[kFlagStationGateClosed];
	return draw(_room.pixels, _images[code == kFirstDoorCode ? 0 : 5].icon, 58, 56) &&
			draw(_room.pixels, _images[kSecurityDoorBank + (closed ? 0 : 6)].icon, 58, 142) &&
			drawAttributes(_images[kSecurityAttributes + (closed ? 0 : 1)].icon, 58, 142);
}

bool Route::moveStationGate() {
	const byte code = actorSpecial();
	if (code != _doorCode && (code == kSpecialNone || code == kFirstDoorCode)) {
		static const Door kStationGate = {0, 58, 56, 18, 56, kFirstDoorCode, 6};
		return beginDoor(kStationGate, code == kFirstDoorCode);
	}
	return finishStationGateMove();
}

bool Route::finishStationGateMove() {
	CharacterState &actor = _state.character;
	if ((int16)actor.y > (int16)_state.bottom)
		actor.room = 42;
	if ((int16)actor.y < (int16)_state.top)
		actor.room = 40;
	return finishRoomMove();
}

bool Route::operateStationGateDoor(bool opening) {
	if (!publishCue(opening ? kSoundCueOpenNormal : kSoundCueCloseNormal))
		return false;
	for (int step = 0; step < 6; ++step) {
		const int frame = opening ? 1 + step : 5 - step;
		if (!draw(_live, _images[kSecurityDoorBank + frame].icon, 58, 142) || !_host.roomHold(60))
			return false;
	}
	const IconData &end = _images[kSecurityDoorBank + (opening ? 6 : 0)].icon;
	if (!draw(_room.pixels, end, 58, 142) || !draw(_work, end, 58, 142) ||
			!drawAttributes(_images[kSecurityAttributes + (opening ? 1 : 0)].icon, 58, 142))
		return false;
	_state.flags[kFlagStationGateClosed] = !opening;
	if (!_host.sayRoomText(opening ? kTextRoom41SecurityOpened : kTextRoom41SecurityClosed))
		return false;
	if (opening)
		scoreOnce(5, kScoreOpenStationGate);
	return true;
}

bool Route::stationGateCommand(ParsedCommand &parsed) {
	static const char *const kButtonColors[] = {"YELLOW", "GREEN", "BLACK", "BLUE", "RED"};
	if (parsed.matches("BUTTON")) {
		uint i = 0;
		while (i < ARRAYSIZE(kButtonColors) && !parsed.matches(kButtonColors[i]))
			++i;
		if (i == ARRAYSIZE(kButtonColors)) {
			byte selection;
			if (!_host.roomMenu(kTextRoom41ButtonMenuFirst, kTextRoom41ButtonMenuSecond,
					ARRAYSIZE(kButtonColors), 4, 4, selection))
				return false;
			if (!selection)
				return true;
			if (!parsed.addWord(kButtonColors[selection - 1]))
				return false;
		}
	}
	static const char *const kDoorCommands[] = {"PRESS BLACK", "PRESS BLUE"};
	for (uint i = 0; i < ARRAYSIZE(kDoorCommands); ++i) {
		if (!parsed.matches(kDoorCommands[i]))
			continue;
		const CharacterState &actor = _state.character;
		if (ABS((int)actor.x - 102) > 23 || ABS((int)actor.y - 107) > 23) {
			if (!_host.sayRoomText(farText()))
				return false;
			continue; // VOL2B's FARSAY returns to the next predicate, then CHECKCOM.
		}
		const bool opening = i == 0;
		if (_state.flags[kFlagStationGateClosed] == opening)
			return operateStationGateDoor(opening);
		return _host.sayRoomText(kTextRoom41SecurityAlready);
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
