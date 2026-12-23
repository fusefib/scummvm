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

void Game::loadJungle() {
	switch (_view) {
	case 1001:
	case 1202:
	case 1301:
	case 1403:
		_room.show(24, false);
		_room.show(23, true);
		break;
	case 1102: {
		const bool open = _state.has(1501);
		_room.show(10009, !open);
		_room.show(10008, !open);
		_room.show(10000, open);
		_room.show(10001, open);
		_room.show(10002, open && !_state.has(1502));
		_room.show(10007, open && !_state.has(1502));
		_room.show(10004, _state.has(1502) && !_state.has(1503) && _held != kPda);
		_room.show(10005, _state.has(1502) && !_state.has(1503));
		_room.show(10003, _state.has(1503) && !_state.has(1504));
		_room.show(10006, _state.has(1503) && !_state.has(1504));
		break;
	}
	case 1201:
		_room.show(1222, !_state.has(1506));
		_room.show(1223, !_state.has(1506));
		break;
	case 1400:
		_room.show(23, _state.has(1510));
		_room.show(24, _state.has(1510));
		_room.show(30, !_state.has(1511));
		_room.show(31, !_state.has(1511));
		_room.show(32, !_state.has(1511));
		break;
	case 1501:
		_room.show(1510, !_state.has(1509));
		_room.show(1511, !_state.has(1509));
		break;
	case 1600:
		_room.show(1, !_state.has(1513));
		_room.show(2, _state.has(1513));
		_room.show(10, false);
		_room.show(11, !_state.has(1513));
		if (_state.has(1513) && !_deadline)
			after(20000, kBridgeWarning);
		break;
	case 1601:
		_room.show(1630, !_state.has(1512));
		break;
	}
}

void Game::land(int area, int room, int dir) {
	// Take the goggles off over the new beach before its arrival call.
	go(area, room, dir);
	_room.clear();
	_room.add(_res, _pending);
	draw();
	movie("BRANCH", "KJGOGOFF.SMK", kOverlay);
}

void Game::river(int beach) {
	static const int start[] = {1, 351, 531, 638};
	const byte *raft = _res.data(0xadd6 + 4 * beach);
	const uint32 offset = READ_BE_UINT32(raft);
	if (offset >= 0x10000)
		return;
	const Common::String clip((const char *)_res.data(offset), 12);
	movie("SMKSPRIT", clip.c_str(), kPlayThrough);
	_room.clear();
	_room.add(_res, 1111);
	draw();
	_sound.music("RIVER.MID");
	if (!_state.has(1505)) {
		_state.set(1505);
		movie("BRANCH", "KJCURSOR.SMK", kAllowSkip, 124, 108);
	}
	const Common::String table = Common::String::format("RIVER%d_1.JMP", beach + 1);
	const int result = movie("BRANCH", "RIVER1_1.SMK", kPlayThrough, 124, 108, 400, 200, start[beach], table.c_str());
	if (result >= 2 && result <= 4) {
		static const int directions[] = {kSouth, kEast, kWest};
		land(kJungle, result + 1, directions[result - 2]);
	} else {
		// The river re-enters the departure beach after the death film.
		movie("GLOBAL", "KGDEATH.SMK", kAllowSkip, 0, 0);
		_pending = _view;
	}
}

void Game::spearTrap() {
	movie("SMKSPRIT", "JSPEAR2.SMK", kPlayThrough);
	movie("GLOBAL", "KGDEATH.SMK", kAllowSkip, 0, 0);
	_state.set(1513, false);
	_state.give(kIdol);
	go(kJungle, 3, kSouth);
}

bool Game::jungle(int id) {
	if (_view == 1400 && _sprite.isVideoLoaded())
		return true;
	if (id == -2 || id == -3)
		return false;
	switch (_view) {
	case 1102:
		if (id == 10008 && _held == kKnife) {
			_state.remove(kKnife);
			_state.set(1501);
			_sound.play(10111);
			movie("SMKSPRIT", "KJ04W230.SMK", kAllowSkip);
			_sound.play(10455, Sound::kVoice);
		} else if (id == 10007 && pickUp(kCamera)) {
			_state.set(1502);
		} else if (id == 10005 && !_held) {
			_held = kPda;
		} else if (id == 10006 && pickUp(kRaft)) {
			_state.set(1504);
		}
		loadJungle();
		return true;
	case 1001:
	case 1202:
	case 1301:
	case 1403: {
		const int beach = _view == 1001 ? 0 : _view == 1202 ? 1 : _view == 1301 ? 2 : 3;
		static const int pictures[] = {1006, 1104, 1304, 1404};
		if (id == 23 && _held == kRaft) {
			const byte *pos = _res.data(0xad82 + beach * 4);
			const uint32 offset = READ_BE_UINT32(_res.data(0xad92 + beach * 4));
			if (offset < 0x10000) {
				const Common::String clip((const char *)_res.data(offset), 12);
				movie("SMKSPRIT", clip.c_str(), kPlayThrough, READ_BE_INT16(pos), READ_BE_INT16(pos + 2));
			}
			_room.show(pictures[beach], true);
			_held = 0;
			_room.show(23, false);
			_room.show(24, true);
		} else if ((id == 24 || id == pictures[beach]) && !_held) {
			river(beach);
		}
		return true;
	}
	case 1201:
		if (id == 1223 && pickUp(kDart)) {
			_state.set(1506);
			_sound.play(10456, Sound::kVoice);
			loadJungle();
		}
		return true;
	case 1400:
		if (id == 31 || id == 32) {
			if (_held == kPoisonGun) {
				_state.remove(kPoisonGun);
				_state.set(1511);
				loadJungle();
				startSprite("KJ15DETH.SMK", 146, 55, "JUNGLE");
			} else if (_held == kLoadedGun) {
				changeItem(kLoadedGun, kBlowgun);
				_state.set(1510);
				_sound.play(10063);
				_sound.play(10458, Sound::kVoice);
				animate(25, kDartFalls);
			} else if (_held == kDart) {
				_sound.play(10457, Sound::kVoice);
			}
		} else if (id == 23 && _state.has(1510) && pickUp(kDart)) {
			_state.set(1510, false);
			_room.show(25, false);
			loadJungle();
		} else if (id == -1) {
			if (_state.has(1511)) {
				if (_transitions)
					movie("JUNGLE", _state.has(1509) ? "KJ1516B.SMK" : "KJ1516A.SMK", kAllowSkip);
				go(kJungle, 6, kEast);
			} else {
				movie("JUNGLE", "KJ15N200.SMK", kAllowSkip, 0, 12, 640, 344);
				movie("GLOBAL", "KGDEATH.SMK", kAllowSkip, 0, 0);
				go(kJungle, 3, kSouth);
			}
		}
		return true;
	case 1501:
		if (id == 1511 && pickUp(kIdol)) {
			_state.set(1509);
			_sound.play(10459, Sound::kVoice);
			loadJungle();
		}
		return true;
	case 1601:
		if (id == 1630 && pickUp(kBlowgun)) {
			_state.set(1512);
			_sound.play(10461, Sound::kVoice);
			loadJungle();
		} else if (id == 1634) {
			if (_held == kDart)
				changeItem(kDart, kPoisonDart);
			else if (_held == kLoadedGun)
				changeItem(kLoadedGun, kPoisonGun);
			else
				_sound.play(10461, Sound::kVoice);
			if (_state.slot(kPoisonDart) >= 0 || _state.slot(kPoisonGun) >= 0)
				_sound.play(10462, Sound::kVoice);
		}
		return true;
	case 1600:
		if (id == 11 && _held == kIdol) {
			_state.remove(kIdol);
			_room.show(11, false);
			_sound.play(10068);
			animate(10, kBridgeDown);
		} else if (id == -1) {
			if (_state.has(1513)) {
				if (_transitions)
					movie("JUNGLE", "KJ18Z01.SMK", kAllowSkip, 0, 14, 640, 340);
				go(kZinj, 1, kNorth);
			} else {
				if (!_state.has(1514)) {
					_state.set(1514);
					_sound.play(10463, Sound::kVoice);
				}
				movie("JUNGLE", "KJBFALL.SMK", kPlayThrough, 0, 28, 640, 340);
				_sound.play(10422, Sound::kVoice);
			}
		}
		return true;
	case 1602:
		if (id == -1) {
			if (_state.has(1513)) {
				spearTrap();
			} else {
				if (_transitions)
					movie("JUNGLE", "KJ1711.SMK", kAllowSkip);
				go(kJungle, 4, kEast);
			}
		}
		return true;
	default:
		return false;
	}
}

} // End of namespace CongoMac
} // End of namespace SlickRock
