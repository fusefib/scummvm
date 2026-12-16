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

// ROOM146 drift into space after leaving the airlock.

namespace Earthrise {

bool Route::driftOutOfAirlock() {
	{
		IconData spinners[4][8];
		IconData impact;
		const char *archive = roomResourceArchive(146);
		for (uint stage = 0; stage < 4; ++stage) {
			for (uint frame = 0; frame < 8; ++frame) {
				const Common::String name = Common::String::format("SPIN%c%u", 'A' + stage, frame + 1);
				if (!_resources.loadIcon(archive, name, spinners[stage][frame]))
					return false;
			}
		}
		if (!_resources.loadIcon(archive, "R146SPLT", impact))
			return false;

		_host._clockValid = false;
		_host.present();
		uint stage = 0;
		int offset = 0;
		for (uint step = 5; step <= 135; ++step) {
			const double angle = step / 80.0;
			const int x = offset + 130 - (int)(sin(angle) * 120);
			const int y = offset + (int)(cos(angle) * 110 + 9);
			// VOL0B computes this position before shrinking the spinner at 32, 64 and 96.
			if (step % 32 == 0 && stage < 3) {
				++stage;
				offset += 4 - stage;
			}
			const uint delay = (3 - stage) * 20;
			if (!_host.waitRoomDeadline(_host.gameTime() + delay) ||
					!compositeFigure3D(_room, spinners[stage][(step - 5) % 8], x, y, 7, _work))
				return false;
			copy(_work, _live, x, y, 21, 38);
			copy(_room.pixels, _work, x, y, 21, 38);
			const uint32 now = _host.gameTime();
			if (delay || (int32)(now - _host._screenDeadline) >= 0) {
				_host.advanceScreenDeadline(now);
				_host.present();
			}
		}

		if (!draw(_work, impact, 16, 1))
			return false;
		copy(_work, _live, 16, 1, 12, 19);
	}
	if (!sayOverRoomWork(kTextRoom146Splat, 1, 1, true) || !sayOverRoomWork(kTextRoom146WarningFirst, 2))
		return false;
	return publishCue(kSoundCueTaps) && sayOverRoomWork(kTextRoom146Terminal, 1, 0, true) && _host.postGameMenu();
}

} // End of namespace Earthrise
