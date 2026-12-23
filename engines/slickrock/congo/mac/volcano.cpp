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

#include "slickrock/congo/mac/game.h"

#include "common/endian.h"

namespace SlickRock {
namespace CongoMac {

void Game::loadEnd() {
	const int room = _state.place.room;
	if (room <= 4) {
		_sound.music("MLAVA.MID");
		if (!_state.has(30)) {
			movie("VOLCANO", "KM4648B.SMK", kPlayThrough);
			_state.set(30);
		}
		if (_state.place.dir == kNorth)
			after(2000, kLava);
	} else {
		_sound.music(room > 7 ? "ENDGAME3.MID" : "JBASIC.MID");
		if (_view == 5403 || _view == 5601)
			_sound.play(_view == 5403 ? 10073 : 10070, Sound::kAmbient, true);
		if (_view == 5803 || _view == 5703)
			loadCase();
	}
}

void Game::lava() {
	const int row = _state.place.room - 1;
	if (row < 0 || row > 3 || _state.place.area != kEnd)
		return;
	int choice = row == 3 ? 0 : _random.getRandomNumber(4);
	if (choice >= 3) {
		const int id = READ_BE_UINT16(_res.data((choice == 3 ? 0x31d2 : 0x31cc) + row * 2));
		animate(id, kNone);
		after(4000, kLava);
	} else {
		// CODE 7 uses the preceding rock if the third entry is empty.
		const byte *rock = _res.data(0x31d8 + (row * 3 + choice) * 12);
		if (!READ_BE_UINT32(rock))
			rock -= 12;
		const uint32 offset = READ_BE_UINT32(rock);
		if (offset && offset < 0x10000) {
			const Common::String name((const char *)_res.data(offset), 12);
			startSprite(name, READ_BE_INT16(rock + 4), READ_BE_INT16(rock + 6));
		}
		after(2000, kLava);
	}
}

bool Game::endgame(int id) {
	const int room = _state.place.room;
	if (_view == 5603 && id == -1 && !_held) {
		movie("ENDGAME", "EZOOM1.SMK", kPlayThrough, 0, 12, 640, 344);
		transmit(15);
		movie("ENDGAME", "EZOOM2.SMK", kPlayThrough, 0, 12, 640, 344);
		_sound.sprite("CASEOPEN.SMK");
		movie("ENDGAME", "CASEOPEN.SMK", kPlayThrough);
		go(kEnd, 9, kWest);
		return true;
	}
	if (room <= 4 && id >= 5000 && id <= 5003 && !_held) {
		// The safe rock is always hotspot 5000. The remaining hotspots
		// index the death clips separately for each crossing.
		if (id == 5000) {
			forward();
		} else {
			const int index = (room - 1) * 4 + id - 5001;
			const uint32 offset = READ_BE_UINT32(_res.data(0x3a2a + index * 4));
			if (offset && offset < 0x10000) {
				const Common::String clip((const char *)_res.data(offset), 12);
				movie("VOLCANO", clip, kPlayThrough);
				movie("GLOBAL", "KGDEATH.SMK", kAllowSkip, 0, 0);
				checkpoint();
			}
		}
		return true;
	}
	if (_view == 5403 || _view == 5601) {
		const bool back = _view == 5601;
		const int raft = back ? 5655 : 5666;
		if (id == 23 && _held == kRaft) {
			movie("SMKSPRIT", back ? "KE01EINF.SMK" : "M52WINFL.SMK", kPlayThrough, back ? 373 : 0, 252);
			_room.show(raft, true);
			_room.show(23, false);
			_room.show(24, true);
			return true;
		}
		if ((id == 24 || id == raft) && !_held) {
			movie("SMKSPRIT", back ? "KE01ERAF.SMK" : "KM52WRAF.SMK", kPlayThrough);
			_room.show(5556, true);
			draw();
			_sound.music("RIVER.MID");
			if (back) {
				movie("BRANCH", "MRIVER2.SMK", kPlayThrough, 124, 108);
				go(kEnd, 5, kWest);
			} else if (movie("BRANCH", "MRIVER1.SMK", kPlayThrough, 124, 108, 400, 200, 1, "MRIVER1.JMP") == 2) {
				movie("BRANCH", "KJGOGOFF.SMK", kPlayThrough);
				go(kEnd, 7, kEast);
			} else {
				movie("GLOBAL", "KGDEATH.SMK", kAllowSkip, 0, 0);
				_pending = _view;
			}
			return true;
		}
	}
	return false;
}

} // End of namespace CongoMac
} // End of namespace SlickRock
