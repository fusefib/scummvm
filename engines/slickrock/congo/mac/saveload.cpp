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

#include "common/serializer.h"

namespace SlickRock {
namespace CongoMac {

bool Game::canSaveGameStateCurrently(Common::U32String *msg) {
	return playing() && _view != 5803 && _view != 5703 && !_pending && !_busy && !_animation &&
		!_held && !gunRising() && !_state.has(5009) && !_state.has(5020);
}

bool Game::canLoadGameStateCurrently(Common::U32String *msg) {
	return (playing() || _view == 6004) && !_pending && !_busy;
}

static bool syncState(Common::Serializer &s, State &state) {
	uint32 tag = MKTAG('C', 'N', 'G', 'M');
	s.syncAsUint32BE(tag);
	if (tag != MKTAG('C', 'N', 'G', 'M') || !s.syncVersion(1) || s.getVersion() != 1)
		return false;
	s.syncAsSint16LE(state.place.area);
	s.syncAsSint16LE(state.place.room);
	s.syncAsSint16LE(state.place.dir);
	s.syncAsUint16LE(state.amy);
	if (state.amy > 17)
		return false;
	s.syncAsByte(state.transmission);
	s.syncAsByte(state.nextPhoto);
	if (state.transmission > 20 || state.nextPhoto >= ARRAYSIZE(state.photos))
		return false;
	s.syncAsUint16LE(state.recording);
	if (state.recording && (state.recording < 10000 || state.recording > 11000))
		return false;
	for (uint i = 0; i < ARRAYSIZE(state.photos); ++i) {
		uint16 &image = state.photos[i];
		s.syncAsUint16LE(image);
		if (image && !((image >= 31101 && image <= 31149 && image != 31143) || (image >= 31200 && image <= 31215)))
			return false;
	}
	s.syncBytes(state.flags, sizeof(state.flags));
	s.syncBytes(state.traps, sizeof(state.traps));
	for (uint i = 0; i < ARRAYSIZE(state.traps); ++i)
		if (state.traps[i] > 3)
			return false;
	for (uint i = 0; i < ARRAYSIZE(state.slots); ++i) {
		uint16 &id = state.slots[i];
		s.syncAsUint16LE(id);
		if (id && (id < kRaft || id > kGreyHand || state.slot(id) != (int)i))
			return false;
	}
	return !s.err();
}

Common::Error Game::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	Common::Serializer s(nullptr, stream);
	return canSaveGameStateCurrently() && syncState(s, _state) ? Common::kNoError : Common::kWritingFailed;
}

Common::Error Game::loadGameStream(Common::SeekableReadStream *stream) {
	Common::Serializer s(stream, nullptr);
	State saved;
	memset(&saved, 0, sizeof(saved));
	if (!canLoadGameStateCurrently() || !syncState(s, saved) || stream->eos() || !viewFor(saved.place))
		return Common::kReadingFailed;

	checkpoint(&saved);
	return Common::kNoError;
}

void Game::checkpoint(const State *saved) {
	// CODE 1, GoBackToMarkerRoom. A load replaces the inventory.
	// JackDies returns the carried item to its existing slot instead.
	if (saved) {
		_state = *saved;
		// Apply the departure rules to the saved location before moving
		// to its marker. The current window belongs to the discarded game.
		_view = viewFor(_state.place);
	}
	_deadline = 0;
	_sample = 0;
	_chargeTime = 0;
	_animation = nullptr;
	stopSprite();
	_sound.silence(Sound::kVoice);
	_sound.silence(Sound::kEffect);
	const Location &p = _state.place;
	int room = p.room;
	int dir = kNorth;
	switch (p.area) {
	case kJungle:
		if (room < 3) {
			room = 1;
			dir = kEast;
		} else if (room != 7 || !_state.has(1513)) {
			room = 3;
			dir = kSouth;
		}
		break;
	case kZinj:
		_state.set(2013, false);
		room = room == 12 || room == 18 || room == 19 || room >= 22 ? 19 : 1;
		break;
	case kMaze:
		room = 3;
		break;
	case kHall:
		_state.set(5056, false);
		_state.set(5067, false);
		_state.set(5071, false);
		_state.set(5074, false);
		if (_state.has(5092) || _state.has(5101) || _state.has(5103)) {
			_state.set(5092, false);
			_state.set(5101, false);
			_state.set(5103, false);
			_state.give(kRaft);
		}
		_state.set(5084, false);
		_state.set(5119, false);
		_state.set(5120, false);
		_clacker = now() + 3000;
		if (room >= 27 && room <= 30) {
			room = room == 27 ? 27 : 28;
			dir = kWest;
		} else if (room >= 35 && room <= 46) {
			room = room < 38 ? 35 : 38;
		} else {
			room = 47;
		}
		break;
	case kEnd:
		if (room <= 4) {
			room = 1;
		} else {
			room = room <= 6 ? 5 : 7;
			dir = kWest;
		}
		break;
	}
	_held = 0;
	go(p.area, room, dir);
}

} // End of namespace CongoMac
} // End of namespace SlickRock
