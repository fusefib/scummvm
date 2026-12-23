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

struct Pickup {
	int view, object, flag, item;
};

static const Pickup pickups[] = {
	{2013, 20151, 2000, kStone1},
	{2032, 20351, 2008, kIdol},
	{2051, 20551, 2009, kMug},
	{2051, 20552, 2011, kStake},
	{2051, 20555, 2014, kChip},
	{2051, 20556, 2015, kMic},
	{2051, 20557, 2018, kTwoClips},
	{2082, 20851, 2001, kStone2},
	{2113, 21150, 2022, kRemote},
	{2122, 21251, 2002, kStone3},
	{2152, 21551, 2003, kStone4},
	{2221, 22251, 2033, kBeacon},
	{2231, 22301, 2037, kVisualizer},
	{2240, 22451, 2004, kStone5},
	{2273, 22750, 2041, kRope},
	{2291, 22957, 2064, kID}
};

static int gunIndex(int view) {
	static const int stations[] = {2183, 2191, 2223, 2263, 2270};
	for (uint i = 0; i < ARRAYSIZE(stations); ++i)
		if (stations[i] == view)
			return i;
	return -1;
}

void Game::moveAmy(int from, int to) {
	// Amy moves when Jack enters her room. Her exit depends on the
	// room he came from, even where several routes share a picture.
	if (!_state.has(1) || !_state.has(5035) || to != _state.amy)
		return;
	switch (to) {
	case 2:  _state.amy = from == 5 ? 4 : 5; break;
	case 3:  _state.amy = from == 4 ? 9 : 4; break;
	case 4:  _state.amy = from == 2 ? 3 : 2; break;
	case 5:
	case 8:
		break;
	case 9:
		if (from == 10)
			_state.amy = 8;
		else if (from == 16 || from == 3)
			_state.amy = from == 16 ? 3 : 16;
		break;
	case 10: _state.amy = from == 4 ? 17 : 4; break;
	case 16: _state.amy = from == 9 ? 17 : 9; break;
	case 17: _state.amy = from == 16 ? 10 : 16; break;
	default: _state.amy = 5; break;
	}
}

void Game::zinjEncounter() {
	// CODE 5 chains the shots on sprite completion. Only a room entry
	// starts an encounter, never a refresh after an inventory change.
	if (_view == 2020 && !_state.has(2007)) {
		movie("SMKSPRIT", "Z02N2A00.SMK", kPlayThrough, 192, 198);
		_sound.play(10476, Sound::kVoice);
		_state.set(2007);
	} else if (_view == 2190 && _state.has(2007) && !_state.has(2027)) {
		movie("SMKSPRIT", "Z19N2A10.SMK", kPlayThrough, 0, 195);
		movie("SMKSPRIT", "Z19N2A20.SMK", kPlayThrough, 171, 176);
		for (int i = 0; i < 2; ++i) {
			movie("SMKSPRIT", "Z19N2B00.SMK", kPlayThrough, 171, 179);
			_sound.play(10493 + i, Sound::kVoice);
			for (int j = 0; j < 3 - i; ++j)
				movie("SMKSPRIT", "Z19N2C00.SMK", kPlayThrough, 215, 187);
		}
		movie("SMKSPRIT", "Z19N2D10.SMK", kPlayThrough, 142, 144);
		movie("SMKSPRIT", "Z19N2D20.SMK", kPlayThrough, 0, 188);
		_state.set(2027);
	} else if (_view == 2053 && _state.has(2027) && !_state.has(5035) && !_state.has(2)) {
		_campStep = 0;
		camp();
	} else if (_view == 2053 && _state.has(1) && _state.has(5035) && _state.amy == 5) {
		// If chased back into camp Amy retreats again. Jack has already
		// used the sap and cannot start the chase a second time.
		movie("SMKSPRIT", "Z05W2H00.SMK", kPlayThrough, 0, 86);
		_state.amy = 2;
	}
}

void Game::camp() {
	// Jack can attach the tracker during the visit. On later visits
	// Amy takes the shorter route out of camp.
	static const struct {
		const char *file;
		int x, y, voice;
	} shots[] = {
		{"Z05W2AB0.SMK", 242, 128, 0}, {"Z05W2C00.SMK", 265, 121, 0},
		{"Z05W2D00.SMK", 268, 114, 10480}, {"Z05W2E00.SMK", 267, 120, 0},
		{"Z05W2F00.SMK", 185, 115, 0}, {"Z05W2C00.SMK", 265, 121, 10481},
		{"Z05W2G10.SMK", 178, 118, 0}, {"Z05W2G20.SMK", 0, 81, 0},
		{"Z05W2H10.SMK", 253, 118, 0}, {"Z05W2H20.SMK", 0, 97, 0}
	};
	if (_campStep == 2 && _state.has(1))
		_campStep = 8;
	if ((_campStep == 8 && !_state.has(1)) || _campStep == ARRAYSIZE(shots)) {
		_room.show(20504, false);
		_state.set(2016);
		_state.set(1);
		return;
	}
	_room.show(20504, _campStep < (_state.has(1) ? 9 : 7));
	if (shots[_campStep].voice)
		_sound.play(shots[_campStep].voice, Sound::kVoice);
	startSprite(shots[_campStep].file, shots[_campStep].x, shots[_campStep].y, "SMKSPRIT", kCamp);
	++_campStep;
}

void Game::loadZinj() {
	const int room = _state.place.room;
	if (room == 29)
		_sound.music("ZDOOR.MID");
	else if (room >= 22 && room <= 25)
		_sound.music("ZSHRINE.MID");
	else if (room <= 4 || (room >= 6 && room <= 10) || (room >= 13 && room <= 17) || room == 21)
		_sound.music("ZJUNGLE.MID");
	else
		_sound.music("ZBASIC.MID");

	for (uint i = 0; i < ARRAYSIZE(pickups); ++i) {
		const Pickup &p = pickups[i];
		if (p.view == _view)
			_room.show(p.object, !_state.has(p.flag));
	}
	switch (_view) {
	case 2032:
		_room.show(20351, _state.has(2021) && !_state.has(2008));
		break;
	case 2051: {
		const bool zoom = _state.has(2013);
		const bool ammo = _state.has(2017);
		_room.show(20551, !zoom && !_state.has(2009));
		_room.show(20552, !zoom && !_state.has(2011), _state.has(2010) ? 1 : 0);
		_room.show(20553, !zoom && !_state.has(2012));
		_room.show(20501, !zoom && !_state.has(2012));
		_room.show(20554, !zoom && _state.has(2012));
		_room.show(20502, !zoom && _state.has(2012));
		_room.show(20503, zoom);
		_room.show(2054, zoom);
		_room.show(20555, zoom && !_state.has(2014));
		_room.show(20556, zoom && !_state.has(2015));
		_room.show(20557, zoom && ammo && !_state.has(2018));
		_room.show(20559, zoom && ammo);
		_room.show(20560, zoom && !ammo);
		_room.show(20504, zoom && !ammo);
		break;
	}
	case 2053:
		_room.show(20504, false);
		_room.show(20570, false);
		_room.show(20571, false);
		break;
	case 2060:
		_room.show(20650, _state.has(2020), 3);
		_room.show(20651, !_state.has(2020), 0);
		_room.show(20600, !_state.has(2020));
		_gasStep = 0;
		if (!_state.has(2020))
			after(1000, kGasPuff);
		break;
	case 2082: {
		const bool visit = _state.has(1) && _state.amy == 8;
		_room.show(20852, visit);
		_room.show(20851, _state.has(2) && !_state.has(2001));
		if (visit)
			after(500, kAmyVisit);
		break;
	}
	case 2111:
		_room.show(21151, !_state.has(2021));
		break;
	case 2122:
		_room.show(21250, !_state.has(2023));
		_room.show(21251, _state.has(2023) && !_state.has(2002));
		_room.show(21252, !_state.has(2023));
		_room.show(21253, _state.has(2023));
		break;
	case 2141:
		_room.show(2144, !_state.has(2025));
		break;
	case 2192:
		_room.show(21951, _state.has(2028));
		_room.show(21952, _state.has(2028));
		break;
	case 2221:
		_room.show(22251, _state.has(2032) && !_state.has(2033));
		_room.show(22250, true, _state.has(2032) ? 1 : 0);
		break;
	case 2231:
		_room.show(22303, !_state.has(2037));
		if (!_state.has(2036)) {
			_state.set(2036);
			startSprite("Z23E2000.SMK", 174, 28);
		}
		break;
	case 2240:
	case 2250: {
		const int base = _view * 10 + 50;
		const int flag = _view == 2240 ? 2030 : 2034;
		_room.show(base + 3, _state.has(flag + 1));
		_room.show(base + 4, _state.has(flag));
		_room.show(base + 2, !_state.has(flag) && !_state.has(flag + 1));
		if (_view == 2250)
			_room.show(22551, _state.has(2038) && !_state.has(2005));
		break;
	}
	case 2252:
		_room.show(22555, !_state.has(2039) && !_state.has(2040));
		_room.show(22556, _state.has(2039));
		_room.show(22557, _state.has(2040));
		break;
	case 2273:
		_room.show(22750, _state.has(2042) && !_state.has(2041));
		_room.show(22751, true, _state.has(2042) ? 3 : 0);
		break;
	case 2290:
		for (int i = 0; i < 6; ++i) {
			_room.show(22901 + i, !_state.has(2058 + i));
			_room.show(22951 + i, _state.has(2058 + i));
		}
		break;
	}
	const int gun = gunIndex(_view);
	if (gun >= 0) {
		const byte *info = _res.data(0xa83c + 58 * gun);
		const bool loaded = _state.has(READ_BE_UINT16(info + 8));
		_room.show(READ_BE_UINT16(info), true);
		_room.show(READ_BE_UINT16(info + 2), loaded);
		_room.show(READ_BE_UINT16(info + 4), loaded);
		if (loaded && !_state.has(READ_BE_UINT16(info + 10)))
			after(500, kRaiseGun);
	}
	_dirty = true;
}

void Game::gasPuff() {
	// CODE 5, cZ06N. The warnings coincide with the puffs at 1, 9,
	// 13 and 17 seconds. The last warning leaves eight seconds.
	static const int voices[] = {10483, 0, 10483, 10483, 10486, 0};
	if (_state.has(2020))
		return;
	if (_gasStep == ARRAYSIZE(voices)) {
		movie("ZINJ", "Z06NDETH.SMK", kAllowSkip, 0, 14, 640, 340);
		movie("GLOBAL", "KGDEATH.SMK", kAllowSkip, 0, 0);
		checkpoint();
		return;
	}
	_room.playOnce(20651);
	_sound.play(10262);
	if (!_state.has(2019)) {
		_state.set(2019);
		_sound.play(10485, Sound::kVoice);
	} else if (voices[_gasStep]) {
		_sound.play(voices[_gasStep], Sound::kVoice);
	}
	++_gasStep;
	after(4000, kGasPuff);
}

void Game::unloadGun(const byte *info) {
	_state.set(READ_BE_UINT16(info + 8), false);
	_state.set(READ_BE_UINT16(info + 10), false);
	if (_state.slot(kClip) >= 0)
		changeItem(kClip, kTwoClips);
	else
		_state.give(kClip);
}

void Game::gunMessage(Message msg) {
	const int index = gunIndex(_view);
	if (index < 0)
		return;
	const byte *info = _res.data(0xa83c + 58 * index);
	if (!_state.has(READ_BE_UINT16(info + 8)))
		return;
	const int x = READ_BE_UINT16(info + 54);
	const int y = READ_BE_UINT16(info + 56);
	// cMachineGunHR checks the remote only when the rise finishes.
	// Keep the inventory and the gun's rectangle live until then.
	if (msg == kRaiseGun) {
		for (int i = 0; i < 3; ++i)
			_room.show(READ_BE_UINT16(info + 2 * i), false);
		const Common::String rise((const char *)info + 12, 14);
		startSprite(rise.c_str(), x, y, "SMKSPRIT", kGunRaised);
	} else if (_state.has(READ_BE_UINT16(info + 10))) {
		const Common::String lower((const char *)info + 40, 14);
		movie("SMKSPRIT", lower.c_str(), kPlayThrough, x, y);
		loadZinj();
	} else {
		const Common::String fire((const char *)info + 26, 14);
		movie("SMKSPRIT", fire.c_str(), kPlayThrough, x, y);
		unloadGun(info);
		movie("GLOBAL", "KGDEATH.SMK", kAllowSkip, 0, 0);
		checkpoint();
	}
}

bool Game::machineGun(int id) {
	const int index = gunIndex(_view);
	if (index < 0)
		return false;
	const byte *info = _res.data(0xa83c + 58 * index);
	if (id != READ_BE_UINT16(info + 6))
		return false;
	const int loaded = READ_BE_UINT16(info + 8);
	const int safe = READ_BE_UINT16(info + 10);
	if ((_held == kTwoClips || _held == kClip) && !_state.has(loaded)) {
		_state.set(loaded);
		if (_held == kTwoClips)
			changeItem(kTwoClips, kClip);
		else
			_state.remove(kClip);
		_room.show(READ_BE_UINT16(info + 2), true);
		_room.show(READ_BE_UINT16(info + 4), true);
		after(250, kRaiseGun);
	} else if (_held == kRemote && _state.has(loaded)) {
		_state.set(safe);
	} else if (!_held && _state.has(safe) && !gunRising()) {
		unloadGun(info);
		loadZinj();
	}
	return true;
}

void Game::door(int id) {
	if (id < 22901 || id > 22906 || _held < kStone1 || _held > kStone6)
		return;
	// PDoorCheckNiche tests the preceding niche, not the identity
	// of the stone. The middle socket on the left has no prerequisite.
	static const int previous[] = {2062, 0, 2063, 2058, 2059, 2061};
	const int index = id - 22901;
	if (!_state.has(2047) || !_state.has(2051) ||
			(previous[index] && !_state.has(previous[index]))) {
		if (_state.has(2047) && _state.has(2051))
			_state.set(5039);
		movie("SMKSPRIT", _state.has(2047) && _state.has(2051) ? "Z29DART.SMK" : "Z29N2A00.SMK", kPlayThrough);
		checkpoint();
		return;
	}
	_state.remove(_held);
	_state.set(2058 + index);
	static const int positions[][2] = {{267, 122}, {267, 188}, {266, 251}, {330, 126}, {330, 190}, {329, 251}};
	movie("SMKSPRIT", Common::String::format("Z29EYE%d.SMK", index), kPlayThrough, positions[index][0], positions[index][1]);
	for (int i = 0; i < 6; ++i)
		if (!_state.has(2058 + i))
			return;
	movie("ZINJ", "Z29N2800.SMK", kAllowSkip);
	movie("ZINJ", "Z2900.SMK", kAllowSkip);
	go(kMaze, 22, kNorth);
}

bool Game::zinj(int id) {
	if (machineGun(id) || gunRising())
		return true;
	if (id == -2 || id == -3)
		return false;
	if (_view == 2231 && id == 22303)
		id = 22301;
	for (uint i = 0; i < ARRAYSIZE(pickups); ++i) {
		const Pickup &p = pickups[i];
		if (p.view != _view || p.object != id || _held)
			continue;
		if (id == 20552 && !_state.has(2010))
			_state.set(2010);
		else if (pickUp(p.item))
			_state.set(p.flag);
		loadZinj();
		return true;
	}

	switch (_view) {
	case 2051:
		if (id == 20501 && _held == kID) {
			_state.remove(kID);
			_state.set(2012);
			movie("SMKSPRIT", "Z05E2200.SMK", kPlayThrough, 141, 170);
		} else if (id == 20502 && !_held) {
			_state.set(2013);
		} else if (id == 20503) {
			_state.set(2013, false);
		} else if (id == 20504 && !_held) {
			_state.set(5036, false);
			_sound.play(10586, Sound::kVoice);
		}
		break;
	case 2053:
		if (id == 20504 && _held == kBeacon) {
			_sound.play(10479, Sound::kVoice);
		} else if (id == 20504 && _held == kSap) {
			_room.show(20504, false);
			_state.remove(kSap);
			_state.set(1);
			_state.set(5035);
			// The first retreat from camp places Amy in room two.
			movie("SMKSPRIT", "Z05W2H00.SMK", kPlayThrough, 0, 86);
			_state.amy = 2;
			_sound.play(10482, Sound::kVoice);
		}
		return true;
	case 2060:
		if (id == 20600 && _held == kRaft) {
			_state.remove(kRaft);
			_state.set(2020);
			_deadline = 0;
			_room.show(20600, false);
			_room.show(20651, false);
			_room.playOnce(20650);
			_sound.play(10263);
		}
		return id != -1 || !_state.has(2020);
	case 2111:
		if (id == 21151 && !_held) {
			_state.set(2021);
			movie("SMKSPRIT", "Z11E2000.SMK", kPlayThrough, 436, 183);
		}
		break;
	case 2122:
		if (id == 21254 || id == -1) {
			_state.set(2023, false);
			if (_transitions)
				movie("ZINJ", "Z1219.SMK", kAllowSkip);
			go(kZinj, 19, kSouth);
		} else if (!_held && id >= 21250 && id <= 21253) {
			_state.set(2023, !_state.has(2023));
		}
		break;
	case 2141:
		if (_state.has(2025))
			return false;
		startSprite("Z14E2A00.SMK", 107, 179);
		_sound.play(10268);
		return true;
	case 2160:
		if (id == 21650 && _held == kBeacon) {
			changeItem(kBeacon, kSap);
			_state.set(2026);
		}
		break;
	case 2192:
		if (id == 21950 && _held == kHook) {
			_state.remove(kHook);
			_state.set(2028);
			movie("ZINJ", "Z19SPNUP.SMK", kAllowSkip);
		} else if ((id == 21951 || id == 21952) && !_held) {
			if (_transitions)
				movie("ZINJ", "Z1912.SMK", kAllowSkip);
			go(kZinj, 12, kSouth);
		} else if (id == -1)
			return false;
		break;
	case 2211:
		if (id == 22101 && (_held == kStake || _held == kRopeStick)) {
			changeItem(_held, _held == kStake ? kBentStick : kHook);
			movie("SMKSPRIT", "Z21EQ100.SMK", kPlayThrough, 462, 315);
		}
		break;
	case 2221:
		if (id == 22250 && !_held)
			_state.set(2032);
		break;
	case 2220:
	case 2230:
		if ((id == 22202 || id == 22302) && (_held == kMug || _held == kIdol)) {
			const int room = _state.place.room;
			_state.set((room == 22 ? 2030 : 2034) + (_held == kIdol ? 1 : 0));
			_state.remove(_held);
			movie("ZINJ", Common::String::format("Z%d%d%c.SMK", room, room + 2, _held == kIdol ? 'I' : 'M'), kPlayThrough,
				0, 12, 640, 344);
			go(kZinj, room + 2, kNorth);
		} else if (id == -1)
			return false;
		break;
	case 2240:
	case 2250:
		if (_view == 2250 && (id == 22550 || id == 22551) && !_held && !_state.has(2005)) {
			// The larger eye rectangle covers the stone. The opposite
			// pedestal must be weighted before the eye will open.
			if (!_state.has(2039) && !_state.has(2040))
				return true;
			if (!_state.has(2038)) {
				movie("SMKSPRIT", "Z25N2300.SMK", kPlayThrough, 257, 103);
				_state.set(2038);
			} else if (_state.give(kStone6)) {
				_state.set(2005);
			}
		} else if (!_held && (id % 100 == 53 || id % 100 == 54)) {
			const bool idol = id % 100 == 53;
			_state.give(idol ? kIdol : kMug);
			_state.set((_view == 2240 ? 2030 : 2034) + (idol ? 1 : 0), false);
			movie("ZINJ", _view == 2240 ? "Z2422.SMK" : "Z2523.SMK", kPlayThrough, 0, 12, 640, 344);
			go(kZinj, _view == 2240 ? 22 : 23, kNorth);
		}
		break;
	case 2252:
		if (id == 22555 && !_state.has(2039) && !_state.has(2040) && (_held == kMug || _held == kIdol)) {
			_state.set(_held == kIdol ? 2039 : 2040);
			_state.remove(_held);
		} else if (!_held && (id == 22556 || id == 22557)) {
			_state.set(id == 22556 ? 2039 : 2040, false);
			_state.give(id == 22556 ? kIdol : kMug);
			_state.set(2038, false);
		}
		break;
	case 2273:
		if (id == 22751 && !_held)
			_state.set(2042, !_state.has(2042));
		else if (id == -1)
			return false;
		break;
	case 2290:
		door(id);
		break;
	default:
		return false;
	}
	if (!_pending)
		loadZinj();
	return true;
}

} // End of namespace CongoMac
} // End of namespace SlickRock
