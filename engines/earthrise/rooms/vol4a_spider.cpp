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

// ROOM57 spider encounter.

namespace Earthrise {

bool Route::prepareSpiderRoom(uint16 from) {
	memset(_state.depth + 1, 7, sizeof(_state.depth) - 1);
	if (!loadHeldImages("R57S", 3, 12, 8, 1, true))
		return false;
	_state.left = 10;
	if (from == 54)
		_state.character.setPosition(10, 81);
	return true;
}

bool Route::updateSpider() {
	if (++_state.panelCounter != 6)
		return true;
	_state.panelCounter = 0;
	if (!--_state.panelFrame)
		_state.panelFrame = 10 + turboRandomRealScaled(_state.randomSeed, 10);
	const uint frame = _state.panelFrame == 4 ? 2 : _state.panelFrame;
	return frame > 3 || draw(_live, _images[frame - 1].icon, 46, 43);
}

bool Route::moveSpiderRoom() {
	if (_state.character.x > 14)
		return spiderAttack();
	if (_state.character.x < _state.left)
		return changeRoom(54);
	return true;
}

bool Route::spiderAttack() {
	const int x = (int16)_state.character.x, y = (int16)_state.character.y;
	const bool helmet = _state.flags[kFlagHelmetWorn];
	const char *archive = roomResourceArchive(57);
	const char *bodyName = helmet ? "R57CH" : "R57C";
	IconData bodies[9];
	IconData spinner[8];
	if (!draw(_live, _images[0].icon, 46, 43) ||
			!_resources.loadIcon(archive, numberedResourceName(bodyName, 1), bodies[0]))
		return false;
	// VOL4A loads the first pose through scratch, restoring the work plane.
	resetWorkFromRoom();
	if (!draw(_work, bodies[0], x, y))
		return false;
	copy(_work, _live, x, y, 10, 33);
	if (!sayOverRoomWork(kTextRoom57WarningFirst, 2, 1))
		return false;
	if (!loadFrames(archive, "R57W", spinner, ARRAYSIZE(spinner)))
		return false;
	for (uint i = 1; i < ARRAYSIZE(bodies); ++i)
		if (!_resources.loadIcon(archive, numberedResourceName(i < 6 ? bodyName : "R57C", i + 1), bodies[i]))
			return false;
	int spin = 0;
	int step = 1;
	for (uint body = 1; body < ARRAYSIZE(bodies); ++body) {
		for (uint pulse = 0; pulse < 13; ++pulse) {
			spin += step;
			if (spin == 0 || spin == 7)
				step = -step;
			copy(_room.pixels, _work, x, 61, 25, 60);
			if (!draw(_work, spinner[spin], 19, 61) || !draw(_work, bodies[body], x, y))
				return false;
			copy(_work, _live, x, 61, 25, 60);
			if (!_host.roomHold(20))
				return false;
		}
	}
	if (!_host.roomHold(1000))
		return false;
	memset(_work.begin(), canonicalLiveColor(_resources.graphicsProfile(), 0), _work.size());
	copyPlane(_work, _live);
	if (!sayOverRoomWork(kTextRoom57Dark) || !sayOverRoomWork(kTextRoom57Lifted) ||
			!sayOverRoomWork(kTextRoom57ImprisonedFirst, 3) || !sayOverRoomWork(kTextRoom57BleakFutureFirst, 5))
		return false;
	return publishCue(kSoundCueTaps) && sayOverRoomWork(kTextRoom57Terminal, 1, 0, true) && _host.postGameMenu();
}

} // End of namespace Earthrise
