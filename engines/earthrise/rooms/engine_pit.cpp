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

// ROOM4 engine pit and ROOM86 engine bay landing. The same falling animation also runs
// in rooms 27, 85, 115, 126, 130 and 139.

namespace Earthrise {

namespace {

// Room/routine-specific values of the native special attribute.
enum {
	kEnginePitFallCode = 7
};

} // End of anonymous namespace

bool Route::prepareEnginePit(uint16 from) {
	if (!loadHeldImages("R4P", 5, 14, 14, 1, true))
		return false;
	setDepthBands(1, 135);
	_state.bottom = 142;
	if (from == 7)
		_state.character.setPosition(36, 141);
	return true;
}

bool Route::fall(int xPacked, int y, int endY, byte depth, uint figure) {
	IconData frames[16];
	if (!loadFrames("VOLUMEX", _state.flags[kFlagHelmetWorn] ? "FALLH" : "FALL", frames, ARRAYSIZE(frames)))
		return false;
	eraseActor(_live);
	// ROOMSUBS FALL increments its figure by half a frame for every two rows.
	// Figure 16 is drawn once before the cycle restarts at 1.
	uint halfFrame = 2 * figure;
	for (;;) {
		copy(_room.pixels, _work, xPacked, y - 3, 10, 36);
		if (!compositeFigure3D(_room, frames[halfFrame / 2 - 1], xPacked, y, depth, _work))
			return false;
		copy(_work, _live, xPacked, y - 3, 10, 36);
		if (!_host.roomHold(25))
			return false;
		y += 2;
		if (y > endY)
			return true;
		if (++halfFrame == 33)
			halfFrame = 2;
	}
}

bool Route::moveEnginePit() {
	if (!updateLadder())
		return false;
	CharacterState &actor = _state.character;
	if (_state.flags[kFlagOnLadder] && (int16)actor.y > (int16)_state.bottom)
		return changeRoom(7);
	// SPECCODE samples the current actor after CHECKLAD's possible nested move.
	if (actorSpecial() == kEnginePitFallCode) {
		const int y = (int16)actor.y;
		if (!fall((int16)actor.x + (y >= 103 ? 4 : 5), y, 153, 7, 1))
			return false;
		return changeRoom(86);
	}
	return true;
}

bool Route::landInEngineBay() {
	if (!fall(38, 43, 117, 6, 14) ||
			!sayOverRoomWork(kTextRoom86LandingImpact, 1, 0, true) ||
			!sayOverRoomWork(kTextRoom86LandingWarningFirst, 2))
		return false;
	_state.character.setPosition(38, 112);
	_state.character.direction = kDirectionNone;
	_state.character.lastDirection = kDirectionDown;
	return true;
}

} // End of namespace Earthrise
