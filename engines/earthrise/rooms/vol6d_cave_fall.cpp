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

// ROOM130 landing in the mine after a fall from the surface.

namespace Earthrise {

bool Route::landInCave() {
	const char *archive = roomResourceArchive(130);
	IconData frames[7];
	if (!loadFrames(archive, "R130D", frames, ARRAYSIZE(frames)))
		return false;
	if (!fall(57, 2, 90, 5, 14))
		return false;
	for (uint i = 0; i < ARRAYSIZE(frames); ++i) {
		if (!draw(_work, frames[i], 55, 95))
			return false;
		copy(_work, _live, 55, 95, 14, 39);
		if (!_host.roomHold(50))
			return false;
	}

	if (!_host.readRoomPassage(kTextRoom130PickAftermathFirst, 5))
		return false;
	if (!loadFrames(archive, "R130D", frames, 4, 8))
		return false;
	// OUTPUT's code 4 carries its frame and random reset threshold across
	// the two SAYIT calls. It only draws the first four ticks in each cycle.
	uint frame = 1;
	uint threshold = 20;
	for (uint page = 0; page < 2; ++page) {
		const int row = page ? 4 : 2;
		if (page) {
			if (!_host.readRoomPassage(kTextRoom130PickTerminal, 1))
				return false;
			if (!publishCue(kSoundCueTaps))
				return false;
		}
		const Common::Rect window = _host.present(row, page != 0);
		uint32 deadline = _host.gameTime() + 30;
		for (;;) {
			bool acknowledged;
			if (!_host.waitDialogFrame(deadline, acknowledged))
				return false;
			if (acknowledged)
				break;
			deadline += 30;
			if (++frame <= 4) {
				if (!draw(_work, frames[frame - 1], 55, 95))
					return false;
				copy(_work, _live, 55, 95, 14, 39);
				_host.present(row, page != 0);
			}
			if (frame == threshold) {
				frame = 0;
				threshold = 4 + turboRandomRealScaled(_state.randomSeed, 20);
			}
		}
		_host._lines.clear();
		restoreLiveFromWork(window);
		_host.present();
	}
	return _host.postGameMenu();
}

} // End of namespace Earthrise
