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

// ROOM68 operations passage and access door.

namespace Earthrise {

bool Route::prepareOperationsAccess(uint16 from) {
	_images.resize(17);
	for (uint i = 0; i < 6; ++i) {
		if (!loadHeldImage(_images[i], numberedResourceName("R68D", i + 1), roomResourceArchive(68), 38, 56, 1, true) ||
				!loadHeldImage(_images[6 + i], numberedResourceName("TPANEL", i + 1), "VOLUMEX", 22, 9, 1, true))
			return false;
		if (i < kTopDoorFrames && !loadHeldImage(_images[12 + i], numberedResourceName("TDOORLX", i + 1),
				"VOLUMEX", 12, 54, 1, true))
			return false;
	}
	_state.left = 2;
	_state.bottom = 120;
	memset(_state.depth, 7, sizeof(_state.depth));
	CharacterState &actor = _state.character;
	if (from == 67) {
		actor.setPosition(3, 87);
	} else if (from == 70) {
		actor.setPositionAndDirection(143, 119, kDirectionUp);
	}
	return true;
}

bool Route::moveOperationsAccess() {
	const byte code = actorSpecial();
	if (code != _doorCode) {
		// VOL4B resamples SPECCODE after any MOVE inside an earlier door.
		const byte previous[] = {kSpecialNone, kSpecialNone, kDoorApproachCode, kFirstDoorCode};
		const byte current[] = {kDoorApproachCode, kFirstDoorCode, kSpecialNone, kSpecialNone};
		for (uint i = 0; i < ARRAYSIZE(previous); ++i) {
			if (_doorCode != previous[i] || actorSpecial() != current[i])
				continue;
			const bool opening = i < 2;
			if (i == 0 || i == 2) {
				if (!operateTopDoor(10, 72, opening, false))
					return false;
			} else if (!playDoorToCompletion(0, 6, 138, 98, opening,
					opening ? kSoundCueOpenNormal : kSoundCueCloseNormal, 0, 0)) {
				return false;
			}
		}
		_doorCode = code;
	}
	CharacterState &actor = _state.character;
	if ((int16)actor.x < (int16)_state.left) {
		if (!operateTopDoor(10, 72, false, true))
			return false;
		actor.room = 67;
	}
	if ((int16)actor.y > (int16)_state.bottom)
		actor.room = 70;
	return (!_state.restored && actor.room == _state.roomNumber) || changeRoom();
}

} // End of namespace Earthrise
