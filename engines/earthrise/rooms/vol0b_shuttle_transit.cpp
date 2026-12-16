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

// ROOM64 and ROOM65 shuttle flight sequences between the ship, orbit and the surface.

namespace Earthrise {

bool Route::prepareTransit() {
	const bool departing = _state.flags[kFlagMultiuse41];
	if (_state.roomNumber == 65)
		return loadHeldImages(departing ? "R65DOWN" : "R65UP", 5, 50, 17, 1, false);
	if (departing)
		return loadHeldImages("R64A", 17, 50, 17, 1, false);
	return loadHeldImages("R64A", 5, 50, 17, 1, false) && loadHeldImages("R64B", 3, 50, 17, 1, false);
}

bool Route::drawOrbitFrame(int frame, int x, int y) {
	// The orbit view restores and publishes the same window around the
	// current pod position. X and width count packed pixel pairs.
	copy(_room.pixels, _work, x - 1, y - 1, 27, 19);
	if (!compositeFigure3D(_room, _images[frame - 1].icon, x, y, 7, _work))
		return false;
	copy(_work, _live, x - 1, y - 1, 27, 19);
	_host.present();
	return true;
}

bool Route::flyOrbitVertical(bool departing) {
	for (int y = departing ? 160 : 55; y >= 55 && y <= 160; y += departing ? -1 : 1) {
		const int delay = y >= 88 && y <= 126 ? 62 : ABS(109 - y) * 3 + 20;
		int frame = 5;
		if (y > 127)
			frame = (y & 1) ? 1 : 2;
		else if (y < 87)
			frame = (y & 1) ? 3 : 4;
		// The vertical leg waits before restoring or drawing this position.
		if (!_host.waitRoomDeadline(_host.gameTime() + delay) || !drawOrbitFrame(frame, 73, y))
			return false;
	}
	return true;
}

bool Route::flyOrbitAcross(bool departing) {
	for (int x = departing ? 73 : 132; x >= 73 && x <= 132; x += departing ? 1 : -1) {
		// On return, B1..3 occupy the slots after A1..5.
		const int phase = (x - 3) % 10;
		const int frame = (departing ? 15 : 6) + (phase < 5 ? 1 + phase % 2 : 0);
		if (!drawOrbitFrame(frame, x, 55) || !_host.waitRoomDeadline(_host.gameTime() + (133 - x) * 4))
			return false;
	}
	return true;
}

bool Route::flyPodArc(bool down) {
	int previousX = 0, previousY = 0;
	const int margin = down ? 1 : 2;
	const int width = down ? 27 : 31, height = down ? 18 : 20;
	for (int counter = down ? 1 : 64; counter >= 1 && counter <= 64; counter += down ? 1 : -1) {
		// This view repairs the previous work window but publishes only
		// the new one. The final pod is held for the same 70 ms.
		copy(_room.pixels, _work, previousX - margin, previousY, width, height);
		const double angle = counter / 40.0;
		const int x = (int)(sin(angle) * 108 + 5);
		const int y = (int)(166 - cos(angle) * 120);
		const int frame = MIN(5, counter / 12 + 1);
		if (!compositeFigure3D(_room, _images[frame - 1].icon, x, y, 7, _work))
			return false;
		copy(_work, _live, x - margin, y, width, height);
		if (!_host.roomHold(70))
			return false;
		previousX = x;
		previousY = y;
	}
	return true;
}

bool Route::playEntrySequence() {
	if (_state.roomNumber == 78)
		return faceBrelt();
	if (_state.roomNumber == 130)
		return landInCave();
	if (_state.roomNumber == 101)
		return playEnding();
	if (_state.roomNumber == 139)
		return fallOntoPipes();
	if (_state.roomNumber == 146)
		return driftOutOfAirlock();
	if (_state.roomNumber == 3)
		return flyShuttle(false);
	if (!inTransit())
		return runSurfaceArrival();
	const bool departing = _state.flags[kFlagMultiuse41];
	_host._clockValid = false;
	if (_state.roomNumber == 65) {
		if (!flyPodArc(departing))
			return false;
		if (departing)
			_state.falling = true;
		_state.character.room = departing ? 16 : 64;
	} else {
		if (departing) {
			_host.present();
			if (!flyOrbitVertical(true))
				return false;
		} else if (!flyOrbitAcross(false)) {
			return false;
		}

		static const byte kDockFrames[] = {5, 6, 7, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
		const uint count = departing ? ARRAYSIZE(kDockFrames) : 1;
		for (uint i = 0; i < count; ++i) {
			const int holdTime = i == 0 || i + 1 == count ? 500 : 200;
			if (!drawOrbitFrame(kDockFrames[i], 73, 55) || !_host.waitRoomDeadline(_host.gameTime() + holdTime))
				return false;
		}

		if (departing) {
			if (!flyOrbitAcross(true))
				return false;
			_state.character.room = 65;
		} else {
			if (!flyOrbitVertical(false))
				return false;
			_state.falling = true;
			_state.character.room = 3;
		}
		_state.flags[kFlagMultiuse41] = true;
	}
	return changeRoom();
}

} // End of namespace Earthrise
