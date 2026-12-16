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

#include "earthrise/route.h"

// ROOM40 station vestibule, ladder and corridor exits.

namespace Earthrise {

bool Route::prepareStationAccess() {
	_state.top = 3;
	_state.right = 122;
	memset(_state.depth, 7, sizeof(_state.depth));
	return loadHeldImages("TPANEL", kTunnelPanelFrames, 22, 9, 1, true, "VOLUMEX") &&
			loadHeldImages("TDOORR", kTopDoorFrames, 12, 54, 1, true, "VOLUMEX");
}

void Route::enterStationAccess(uint16 from) {
	// VOL2B places the actor after LOADROOM has saved its incoming position.
	CharacterState &actor = _state.character;
	if (from == 13) {
		actor.setPositionAndDirection(40, _state.top, kDirectionDown);
	} else if (from == 41) {
		actor.setPositionAndDirection(_state.right, 94, kDirectionLeft);
		_tunnelPhase = kTunnelEntryDelay;
		_doorStep = -1;
		_doorFrame = kTopDoorFrames - 1;
		return;
	}
	_tunnelCode = actorSpecial();
}

bool Route::finishStationAccessMove(bool voiceActive) {
	if (!updateLadder())
		return false;
	CharacterState &actor = _state.character;
	if ((int16)actor.y < (int16)_state.top)
		actor.room = 13;
	if ((int16)actor.x > (int16)_state.right) {
		// DOS assigns ROOM41 before the door closes over the last walking frame.
		actor.room = 41;
		return closeTimedTunnelDoor(voiceActive);
	}
	return finishRoomMove();
}

} // End of namespace Earthrise
