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

// ROOM50 observatory junction and ROOM52 observatory with the glasses.

namespace Earthrise {

bool Route::prepareObservatory(uint16 from) {
	const bool junction = _state.roomNumber == 50;
	const char *archive = roomResourceArchive(_state.roomNumber);
	_images.resize(junction ? 12 : 18);
	if (!junction) {
		_state.left = 2;
		memset(_state.depth, 7, sizeof(_state.depth));
	}
	// VOL3D loads one frame of every bank before advancing to the next frame.
	for (uint i = 0; i < 6; ++i) {
		if (junction) {
			if (!loadHeldImage(_images[i], numberedResourceName("R50D", i + 1), archive, 38, 55, 1, true) ||
					!loadHeldImage(_images[6 + i], numberedResourceName("TPANEL", i + 1), "VOLUMEX", 22, 9, 1, true))
				return false;
		} else if (!loadHeldImage(_images[i], numberedResourceName("R52D", i + 1), archive, 18, 57, 2, true) ||
				!loadHeldImage(_images[6 + i], numberedResourceName("R52COM", i + 1), archive, 30, 4, 2, true) ||
				!loadHeldImage(_images[12 + i], numberedResourceName("R52CD", i + 1), archive, 12, 6, 2, true)) {
			return false;
		}
	}
	CharacterState &actor = _state.character;
	if (junction) {
		_state.left = 2;
		_state.right = 156;
		_state.bottom = 101;
		memset(_state.depth, 7, sizeof(_state.depth));
		if (from == 49 || from == 51) {
			actor.setPosition(from == 49 ? 3 : 155, 94);
		} else if (from == 53) {
			actor.setPositionAndDirection(83, 100, kDirectionUp);
		}
	} else if (from == 51) {
		actor.setPositionAndDirection(3, 112, kDirectionRight);
	}
	return true;
}

bool Route::drawObservatoryEntry(byte code) {
	if (_state.roomNumber == 50)
		return (code || draw(_room.pixels, _images[5].icon, 78, 79)) && draw(_room.pixels, _images[6].icon, 54, 83);
	return draw(_room.pixels, _images[code == kFirstDoorCode ? 0 : 5].icon, 7, 90) &&
			draw(_room.pixels, _images[6].icon, 122, 122) && draw(_room.pixels, _images[12].icon, 131, 129);
}

bool Route::moveObservatory() {
	const byte code = actorSpecial();
	if (_state.roomNumber == 50) {
		if (code != _doorCode) {
			// A zero publication rectangle makes ROOMSUBS draw straight to live.
			static const Door kJunctionDoor = {0, 78, 79, 0, 0, kFirstDoorCode, 6};
			return beginDoor(kJunctionDoor, code != kSpecialNone);
		}
	} else if (code != _doorCode) {
		const bool animate = !_doorCode || !code;
		_doorCode = code;
		if (animate) {
			static const Door kObservatoryDoor = {0, 7, 90, 10, 57, kFirstDoorCode, 6};
			return beginDoor(kObservatoryDoor, code != kSpecialNone);
		}
	}
	return finishObservatoryMove();
}

bool Route::finishObservatoryMove() {
	CharacterState &actor = _state.character;
	if (_state.roomNumber == 50) {
		if (actor.x > _state.right)
			actor.room = 51;
		if (actor.x < _state.left)
			actor.room = 49;
		if (actor.y > _state.bottom)
			actor.room = 53;
	} else if (actor.x < _state.left) {
		actor.room = 51;
	}
	return finishRoomMove();
}

bool Route::observatoryCommand(const ParsedCommand &parsed) {
	if (!_state.inventory[kInventoryGlasses] && parsed.matches("LOOK GLASSES"))
		return _host.sayRoomText(kTextRoom52LookGlasses);
	if (parsed.matches("LOOK DESK") || parsed.matches("SEARCH DESK")) {
		const bool held = _state.inventory[kInventoryGlasses];
		const GameTextId lines[] = {
			kTextRoom52DeskPrefix,
			held ? kTextRoom52DeskHeldSecond : kTextRoom52DeskPresentSecond,
			held ? kTextRoom52DeskHeldThird : kTextRoom52DeskPresentThird
		};
		return _host.sayRoomText(lines, ARRAYSIZE(lines));
	}
	if (!parsed.matches("TAKE GLASSES"))
		return commonCommand(parsed);
	const CharacterState &actor = _state.character;
	if (_state.inventory[kInventoryGlasses] || ABS((int)actor.x - 79) > 10 || ABS((int)actor.y - 106) > 10)
		return _host.sayRoomText(_state.inventory[kInventoryGlasses] ? kTextRoom52GlassesOwned : farText());
	IconData empty;
	if (!loadValidatedIcon(empty, "R52NOBIN", roomResourceArchive(52), 26, 14, 2, true))
		return false;
	resetWorkFromRoom();
	if (!_host.readRoomPassage(kTextRoom52TakeGlassesFirst, 2))
		return false;
	_state.inventory[kInventoryGlasses] = true;
	if (!scoreAndPublish(15, kScoreTakeGlasses) || !_host.waitRoomDialog() ||
			!draw(_room.pixels, empty, 79, 113) || !draw(_work, empty, 79, 113) || !_host.roomMove())
		return false;
	copy(_work, _live, 79, 113, 13, 14);
	return true;
}

} // End of namespace Earthrise
