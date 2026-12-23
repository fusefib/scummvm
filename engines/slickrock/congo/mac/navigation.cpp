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

void Game::newGame() {
	memset(&_state, 0, sizeof(_state));
	_gong.expiresAt = 0;
	_helpMinute = now();
	_state.set(5011);
	_state.tracker = 1;
	_state.set(5017);
	_state.give(kKnife);
	_held = 0;
	go(kJungle, 1, kNorth);
}

// Each area has four views per room. The maze reuses pictures for
// different locations, so an IWIG ID cannot identify a saved room.
const byte *Game::record(const Location &place) const {
	static const struct {
		int first, last, offset, stride;
	} tables[] = {
		{ 1,  7, 0xb0f2,  8 },
		{ 1, 29, 0x9cb0, 24 },
		{ 1, 22, 0x6f02, 36 },
		{16, 47, 0x611c, 20 },
		{ 1,  9, 0x390a,  8 }
	};
	if ((uint)place.area >= ARRAYSIZE(tables) || (uint)place.dir >= 4)
		return nullptr;
	const int first = tables[place.area].first;
	if (place.room < first || place.room > tables[place.area].last)
		return nullptr;
	// The Zinj table numbers two unused locations with no windows.
	if (place.area == kZinj && (place.room == 20 || place.room == 28))
		return nullptr;
	const int index = (place.room - first) * 4 + place.dir;
	return _res.data(tables[place.area].offset + tables[place.area].stride * index);
}

int Game::viewFor(const Location &place) const {
	const byte *row = record(place);
	if (!row)
		return 0;
	switch (place.area) {
	case kZinj:
	case kMaze:
		return READ_BE_UINT16(row + 4);
	case kHall:
		return READ_BE_UINT16(row + 2);
	default:
		return READ_BE_UINT16(row);
	}
}

void Game::go(int area, int room, int dir) {
	Location next;
	next.area = area;
	next.room = room;
	next.dir = dir;
	const int view = viewFor(next);
	if (!view)
		return;
	// gCleanUpInventItemsBetweenAreas lists obsolete items for each
	// departing area. A checkpoint in the same area retains the slots.
	if (_state.place.area != area) {
		static const uint16 lists[] = {0xce76, 0xce54, 0, 0xce48, 0xce36};
		const int offset = lists[_state.place.area];
		if (offset) {
			for (int i = 0; i < 22; ++i) {
				const int item = READ_BE_UINT16(_res.data(offset + i * 2));
				if (!item)
					break;
				_state.remove(item);
			}
		}
		_held = 0;
	}
	if (area == kZinj && _state.place.area == kZinj && room != _state.place.room)
		moveAmy(_state.place.room, room);
	if (_view == 2051 && view != 2051)
		_state.set(2013, false);
	if (_view == 3068 || _view == 3072)
		_state.set(_view == 3068 ? 5120 : 5119, false);
	if (_view == 3117)
		_state.set(5121, false);
	if (_view == 3085)
		_state.set(5074, false);
	if (_view == 3075 && !_state.has(5069))
		_state.set(5071, false);
	if (_state.place.area == kHall && _state.place.room == 22 && room != 22) {
		_state.set(5056, false);
		_state.set(5067, false);
		_state.set(5071, false);
	}
	_state.place = next;
	_pending = view;
}

// StartAmbientRoomSound uses different recordings when facing away
// from the river or falls. Turning between two such views keeps the loop.
static int waterSound(const Location &p) {
	if (p.area == kJungle) {
		switch (p.room) {
		case 1:
		case 4: return p.dir == kEast ? 10073 : 10074;
		case 3: return p.dir == kSouth ? 10073 : 10074;
		case 5: return p.dir == kWest ? 10073 : 10074;
		case 7: return p.dir == kNorth ? 10070 : 10071;
		}
	} else if (p.area == kEnd) {
		if (p.room == 5)
			return p.dir == kWest ? 10073 : 10074;
		if (p.room == 7)
			return p.dir == kEast ? 10070 : 10071;
	}
	return 0;
}

void Game::loadRoom() {
	const Location &p = _state.place;
	if (!_bar.find(4100)) {
		_bar.add(_res, 4100);
		_bar.add(_res, 4600);
		_bar.show(666, false);
	}
	_sound.ambient(waterSound(p));
	// The mine room constructors turn rectangle 1 into a forward
	// control, even where IWIG only marks the rectangle visible.
	if (p.area == kMaze || p.area == kHall) {
		Item *exit = _room.find(1, Item::kHotRect);
		if (exit) {
			exit->flags |= Item::kClick;
			exit->cursor = 501;
		}
	}
	switch (p.area) {
	case kJungle:
		palette(1100);
		_sound.music(p.room == 6 ? "JRUIN.MID" : p.room == 7 ? "JVISTA.MID" : "JBASIC.MID");
		loadJungle();
		if (_view == 1202 && !_state.has(1507)) {
			_state.set(1507);
			transmit(3);
		} else if (_view == 1301 && _state.has(1509) && !_state.has(1508)) {
			_state.set(1508);
			transmit(6);
		} else if (_view == 1602 && _state.has(1506) && !_state.has(1515)) {
			_state.set(1515);
			transmit(4);
		}
		break;
	case kZinj:
		palette(p.room == 12 || p.room == 18 || p.room == 19 || p.room >= 22 ? 2001 : 2002);
		loadZinj();
		zinjEncounter();
		if (_view == 2290) {
			movie("SMKSPRIT", "Z29NOPEN.SMK", kPlayThrough, 257, 111);
			if (!_state.has(2053)) {
				_state.set(2053);
				transmit(7);
			}
		}
		break;
	case kMaze:
		palette(3001);
		_sound.music("MMAZE.MID");
		break;
	case kHall:
		palette(p.room < 35 || p.room == 47 ? 3050 : 3125);
		loadMines();
		if (_view == 3118 && !_state.has(5137))
			transmit(12);
		break;
	case kEnd:
		palette(p.room <= 5 ? 5000 : 5600);
		loadEnd();
		if (_view == 5503 && !_state.has(5139))
			transmit(14);
		break;
	}
	cursor(_held ? _held + 50 : 500);
}

void Game::action(int id) {
	const Location &p = _state.place;
	if (_view == 5803) {
		analyzer(id);
		return;
	}
	if (_view == 5703) {
		shoot(id);
		return;
	}
	const bool ahead = id == -1 || (id == 1 && (p.area == kMaze || p.area == kHall));
	if (_held && (ahead || id == -2 || id == -3))
		return;
	const int carried = _held;
	if ((p.area == kJungle && jungle(id)) || (p.area == kZinj && zinj(id)) ||
			(p.area == kHall && mines(id)) || (p.area == kEnd && endgame(id))) {
		if (carried && _state.slot(carried) < 0 && _held == carried)
			_held = 0;
		_dirty = true;
		return;
	}
	if (id == -2 || id == -3)
		go(p.area, p.room, (p.dir + (id == -2 ? 3 : 1)) % 4);
	else if (ahead)
		forward();
}

void Game::forward() {
	const Location p = _state.place;
	const byte *row = record(p);
	if (!row)
		return;
	int room = 0;
	int dir = p.dir;
	Common::String clip;
	const char *folder = "MINES";
	switch (p.area) {
	case kJungle:
	case kEnd: {
		const int target = READ_BE_INT16(row + 2);
		// J04E is the one forward exit whose destination is room zero.
		if (target < 0 || (!target && _view != 1101))
			return;
		room = target + 1;
		dir = READ_BE_INT16(row + 4);
		const int index = READ_BE_INT16(row + 6);
		folder = p.area == kJungle ? "JUNGLE" : "VOLCANO";
		if (index >= 0 && index < 7) {
			const uint pos = p.area == kJungle ? 0xb1d2 + index * 4 : 0x3ad0 + index * 6;
			const uint32 offset = READ_BE_UINT32(_res.data(pos));
			if (offset > 0 && offset < 0x10000)
				clip = Common::String((const char *)_res.data(offset), 13);
		}
		break;
	}
	case kZinj:
		if (_view == 2051 && _state.has(2013))
			return;
		room = READ_BE_INT16(row + 6);
		dir = READ_BE_INT16(row + 8);
		folder = "ZINJ";
		clip = Common::String((const char *)row + 10, 14);
		if (_view == 2193 && !_state.has(2043))
			clip = "Z1918NCL.SMK";
		if (_view == 2181 && !_state.has(2045))
			clip = "Z1819NCL.SMK";
		if (_view == 2273 && !_state.has(2049))
			clip = "Z2726NCL.SMK";
		if (_view == 2230 && !_state.has(2051))
			clip = "Z2327NCL.SMK";
		if (_view == 2262 && _state.has(2028))
			clip = "Z2619R.SMK";
		break;
	case kMaze:
		room = READ_BE_INT16(row + 6);
		// cMaze::ChangeRoom plays the old view's "from" clip before
		// the new view's "to" clip. The entrance has only one clip.
		clip = Common::String((const char *)row + 22, 14);
		if (room == 100) {
			movie("MINES", clip.c_str(), kPlayThrough, 0, 28, 640, 340);
			movie("MINES", "KMZDIE1.SMK", kPlayThrough, 0, 12, 640, 344);
			checkpoint();
			return;
		}
		if (room == 101) {
			movie("MINES", clip.c_str(), kPlayThrough, 0, 28, 640, 340);
			movie("MINES", "KM1316B.SMK", kPlayThrough, 0, 28, 640, 340);
			_state.set(5045);
			go(kHall, 16, kNorth);
			return;
		}
		break;
	case kHall:
		room = row[4];
		dir = row[5];
		if (room == 41 && dir == kNorth && !_state.has(5100))
			room = 40;
		if (room == 50) {
			movie("MINES", "KM4648A.SMK", kPlayThrough, 0, 28, 640, 340);
			go(kEnd, 1, kNorth);
			return;
		}
		break;
	}
	if (!room)
		return;
	go(p.area, room, dir);
	// cMaze always plays both halves of a move, even with transitions off.
	if (!_pending || (!_transitions && p.area != kMaze))
		return;
	const byte *dest = record(_state.place);
	if (p.area == kHall) {
		hallTransition(dest);
		return;
	}
	if (clip.c_str()[0])
		movie(folder, clip.c_str(), p.area == kZinj || p.area == kJungle ? kAllowSkip : kPlayThrough, 0, 28, 640, 340);
	if (p.area == kZinj && p.room == 11 && room == 19)
		movie(folder, "Z1119B.SMK", kAllowSkip);
	if (p.area == kZinj && p.room == 19 && room == 11)
		movie(folder, "Z1911B.SMK", kAllowSkip);
	if (p.area == kMaze && !(room == 22 && dir == kSouth)) {
		const Common::String arrival((const char *)dest + 8, 14);
		movie(folder, arrival.c_str(), kPlayThrough, 0, 28, 640, 340);
	}
}

} // End of namespace CongoMac
} // End of namespace SlickRock
