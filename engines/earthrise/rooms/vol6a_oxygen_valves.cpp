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

// ROOM109 bleeder valve and ROOM112 oxygen refill valve.

namespace Earthrise {

bool Route::oxygenValveCommand(const ParsedCommand &parsed) {
	const bool fill = parsed.matches("TAKE OXYGEN") ||
			parsed.matches("FILL BOTTLE") ||
			parsed.matches("CONNECT BOTTLE VALVE");
	if (_state.roomNumber == 109) {
		if (fill || parsed.matches("FILL OXYGEN"))
			return sayOverRoomWork(kTextRoom109BleederFirst, 2);
		if (parsed.matches("TURN VALVE OFF"))
			return sayOverRoomWork(kTextRoom109ValveOff);
		if (parsed.matches("TURN VALVE") || parsed.matches("OPEN VALVE")) {
			if (!atPosition(105, 90, 3))
				return sayOverRoomWork(farText());
			if (!_state.inventory[kInventoryWrench])
				return sayOverRoomWork(kTextRoom109MissingWrench);
			if (!_state.flags[kFlagGlittenAlive])
				return sayOverRoomWork(kTextRoom109AlreadyReleasedFirst, 4);
			if (!sayOverRoomWork(kTextRoom109ValveSuccessFirst, 8))
				return false;
			_state.flags[kFlagGlittenAlive] = false;
			scoreOnce(20, kScoreReleaseOxygenValve);
			return true;
		}
	} else if (parsed.matches("LOOK PLAQUE") || parsed.matches("READ SIGN") ||
			parsed.matches("READ NOTE")) {
		return atPosition(80, 94, 5) ? sayOverRoomWork(kTextRoom112Plaque, 1, 0, true) : sayOverRoomWork(farText());
	} else if (fill) {
		if (!atPosition(82, 97, 4))
			return sayOverRoomWork(farText());
		if (_state.flags[kFlagHelmetWorn])
			return sayOverRoomWork(kTextRoom112HelmetFirst, 4);
		if (!draw(_live, _images[0].icon, 78, 87))
			return false;
		const GameTextId lines[] = {
			kTextRoom112OxygenPrefix,
			(int16)_state.character.oxygen < 1000 ? kTextRoom112OxygenFillSecond : kTextRoom112OxygenFullSecond
		};
		if (!_host.readRoomLines(lines, ARRAYSIZE(lines)) || !waitOverRoomWork(2, false))
			return false;
		_state.character.oxygen = 1000;
		copy(_work, _live, 78, 87, 18, 51);
		return true;
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
