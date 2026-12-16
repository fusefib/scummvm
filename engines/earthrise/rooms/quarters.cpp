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

// Rooms 88, 91 and 95 serve the crew quarters. ROOM148 shares their door and entry code.

namespace Earthrise {

bool Route::prepareQuarters(uint16 from) {
	const uint room = _state.roomNumber;
	CharacterState &actor = _state.character;
	if (room == 148) {
		setDepthBands(1, 131);
		_state.left = 2;
		if (from == 95)
			actor.setPosition(2, 98);
		return true;
	}
	if (room == 88) {
		if (!loadHeldImages("R88D", 12, 30, 47, 1, true) || !loadHeldImages("TPANEL", kTunnelPanelFrames, 22, 9, 1, true, "VOLUMEX") ||
				!loadHeldImages("TDOORLX", kTopDoorFrames, 12, 54, 1, true, "VOLUMEX"))
			return false;
		memset(_state.depth, 7, sizeof(_state.depth));
		_state.top = 81;
		_state.left = 2;
		_state.right = 149;
		return true;
	}

	const bool west = room == 91;
	_images.reserve(west ? 18 : 18 + kTunnelPanelFrames);
	memset(_state.depth + 1, 7, sizeof(_state.depth) - 1);
	if (!loadHeldImages(west ? "R91LD" : "R95LD", west ? 13 : 12, west ? 34 : 30, west ? 50 : 45, 1, true))
		return false;
	for (uint frame = 8; frame <= (west ? 12U : 13U); ++frame) {
		_images.resize(_images.size() + 1);
		if (!loadHeldImage(_images.back(), numberedResourceName(west ? "R91RD" : "R95RD", frame),
				roomResourceArchive(room), west ? 30 : 34, west ? 45 : 50, 1, true))
			return false;
	}
	if (!west && !loadHeldImages("TPANEL", kTunnelPanelFrames, 22, 9, 1, true, "VOLUMEX"))
		return false;
	_state.left = 2;
	_state.right = west ? 147 : 146;
	_state.top = 84;
	_state.bottom = west ? 109 : 111;
	if (from == (west ? 88 : 91) || from == (west ? 95 : 148)) {
		actor.setPosition(from == (west ? 88 : 91) ? 2 : _state.right, 97);
	} else if (from == (west ? 94 : 96)) {
		actor.setPosition(west ? 120 : 43, _state.top);
	} else if (from == (west ? 93 : 98)) {
		actor.setPosition(west ? 34 : 85, _state.bottom);
	}
	return true;
}

bool Route::quartersAttributes(bool left, bool opening, bool resetWork) {
	const uint room = _state.roomNumber;
	const Common::String name = room == 88 ? Common::String(opening ? "R88ATRO" : "R88ATRC") :
			Common::String::format("R%uATR%c%c", room, left ? 'L' : 'R', opening ? 'O' : 'C');
	IconData image;
	const uint height = room == 88 ? 11 : room == 91 ? (left ? 51 : 21) : (left ? 16 : 71);
	if (!loadValidatedIcon(image, name, roomResourceArchive(room), 42, height, 1, true))
		return false;
	if (resetWork)
		resetWorkFromRoom();
	return drawAttributes(image, image.x / 2, image.y);
}

bool Route::drawQuartersEntry() {
	switch (_state.roomNumber) {
	case 148:
		return true;
	case 88:
		return draw(_room.pixels, _images.back().icon, 12, 78) && (!_state.flags[kFlagRoom88DoorOpen] ||
				(draw(_room.pixels, _images[0].icon, 46, 73) && quartersAttributes(true, true, false)));
	case 91:
		return (_state.flags[kFlagRoom91LeftDoorOpen] || (draw(_room.pixels, _images[12].icon, 30, 88) && quartersAttributes(true, false, false))) &&
				(!_state.flags[kFlagRoom91RightDoorOpen] || (drawRoomIcon("R91RD1", 118, 73) && quartersAttributes(false, true, false)));
	default:
		return (!_state.flags[kFlagRoom95LeftDoorOpen] || (draw(_room.pixels, _images[0].icon, 40, 73) && quartersAttributes(true, true, false))) &&
				(_state.flags[kFlagRoom95RightDoorOpen] || (draw(_room.pixels, _images[17].icon, 82, 88) && quartersAttributes(false, false, false)));
	}
}

bool Route::enterApartmentHall(uint16 from) {
	CharacterState &actor = _state.character;
	// VOL5A places the player after LOADROOM has saved its previous coordinates.
	if (from == 99) {
		actor.setPositionAndDirection(3, 95, kDirectionRight);
	} else if (from == 91) {
		actor.setPosition(148, 95);
		actor.direction = kDirectionLeft;
	} else if (from == 90) {
		actor.setPosition(49, 81);
	}
	if (from == 99 && actorSpecial() == kDoorApproachCode) {
		_host._status.clear();
		if (!_host.roomHold(500) || !operateTopDoor(12, 78, true, true))
			return false;
	}
	_doorCode = actorSpecial();
	return true;
}

bool Route::moveQuarters() {
	const uint room = _state.roomNumber;
	CharacterState &actor = _state.character;
	if (room == 88) {
		const byte code = actorSpecial();
		if (code != _doorCode && !operateTopDoor(12, 78, code == kDoorApproachCode, false))
			return false;
		_doorCode = code;
	}
	const int16 x = actor.x, y = actor.y;
	if (room == 88) {
		if (x < (int16)_state.left) {
			actor.room = 99;
			if (!operateTopDoor(12, 78, false, true))
				return false;
		} else if (x > (int16)_state.right) {
			actor.room = 91;
		} else if (y < (int16)_state.top) {
			actor.room = 90;
		} else {
			return daemon() && (!_state.restored || changeRoom());
		}
	} else if (room == 148) {
		if (x < (int16)_state.left)
			actor.room = 95;
	} else if (room == 91) {
		if (x < (int16)_state.left)
			actor.room = 88;
		else if (x > (int16)_state.right)
			actor.room = 95;
		else if (y < (int16)_state.top)
			actor.room = 94;
		else if (y > (int16)_state.bottom)
			actor.room = 93;
	} else {
		if (x > (int16)_state.right)
			actor.room = 148;
		if (x < (int16)_state.left)
			actor.room = 91;
		if (y > (int16)_state.bottom)
			actor.room = 98;
		if (y < (int16)_state.top)
			actor.room = 96;
	}
	return actor.room == room && !_state.restored ? daemon() : changeRoom();
}

bool Route::operateQuartersDoor(bool left) {
	const uint room = _state.roomNumber;
	if (room == 88) {
		const bool opening = !_state.flags[kFlagRoom88DoorOpen];
		if (!playDoorToCompletion(0, 12, 46, 73, opening, opening ? kSoundCueOpenLock : kSoundCueCloseLock) ||
				!quartersAttributes(true, opening, true))
			return false;
		_state.flags[kFlagRoom88DoorOpen] = !_state.flags[kFlagRoom88DoorOpen];
		return true;
	}
	const bool west = room == 91;
	const bool immediate = left == west;
	const uint overlap = west ? 6 : 5;
	const char *prefix = west ? (left ? "R91LD" : "R91RD") : (left ? "R95LD" : "R95RD");
	const uint first = left ? overlap + 1 : 1;
	if (numberedResourceName(prefix, first) != _images[overlap].name) {
		// Seven DOS image slots are shared between the two door banks.
		for (uint i = 0; i < 7; ++i)
			if (!loadHeldImage(_images[overlap + i], numberedResourceName(prefix, first + i),
					roomResourceArchive(room), immediate ? 34 : 30, immediate ? 50 : 45, 1, true))
				return false;
	}
	const GameFlag flag = west ? (left ? kFlagRoom91LeftDoorOpen : kFlagRoom91RightDoorOpen)
			: (left ? kFlagRoom95LeftDoorOpen : kFlagRoom95RightDoorOpen);
	const bool opening = !_state.flags[flag];
	_state.flags[flag] = opening;
	const uint bank = left ? 0 : overlap;
	const SoundCueCode cue = opening ? kSoundCueOpenLock : kSoundCueCloseLock;
	if (immediate) {
		if (!publishCue(cue))
			return false;
		const int x = west ? 30 : 82;
		for (uint i = 0; i < 13; ++i) {
			const IconData &frame = _images[bank + (opening ? 12 - i : i)].icon;
			if (!draw(_work, frame, x, 88))
				return false;
			copy(_work, _live, x, 88, 17, 50);
			_host.present();
		}
		if (!draw(_room.pixels, _images[bank + (opening ? 0 : 12)].icon, x, 88))
			return false;
	} else if (!playDoorToCompletion(bank, 12, west ? 118 : 40, 73, opening, cue)) {
		return false;
	}
	return quartersAttributes(left, opening, true);
}

bool Route::pressQuartersButton() {
	const CharacterState &actor = _state.character;
	switch (_state.roomNumber) {
	case 148:
		return sayOverRoomWork(!atPosition(50, 109, 4) && !atPosition(72, 91, 4) ?
				kTextRoom148DistanceFirst : kTextRoom148LockedFirst, 2);
	case 88:
		if ((!atPosition(57, 87, 5) && !atPosition(114, 107, 6)) || (int16)actor.y < 87)
			return sayOverRoomWork(kTextRoom88DistanceFirst, 2);
		if (!atPosition(57, 87, 6))
			return sayOverRoomWork(kTextRoom88LockedFirst, 2);
		return operateQuartersDoor(true);
	case 91:
		if (atPosition(51, 103, 4))
			return operateQuartersDoor(true);
		if (atPosition(72, 89, 5) || atPosition(105, 108, 5))
			return sayOverRoomWork(kTextRoom91LockedFirst, 2);
		if (atPosition(129, 89, 5))
			return operateQuartersDoor(false);
		return sayOverRoomWork(kTextRoom91DistanceFirst, 2);
	default:
		if (atPosition(52, 90, 4))
			return operateQuartersDoor(true);
		if (atPosition(102, 103, 3))
			return operateQuartersDoor(false);
		if (atPosition(136, 90, 4))
			return sayOverRoomWork(kTextRoom95ButtonLockedFirst, 2);
		return sayOverRoomWork(kTextRoom95ButtonDistanceFirst, 2);
	}
}

} // End of namespace Earthrise
