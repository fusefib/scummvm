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

// Rooms 79-83 and 140-144 are the powered and dark versions of the projection complex.

namespace Earthrise {

namespace {

// Room/routine-specific values of the native special attribute.
enum {
	kProjectionNorthExitCode = 3,
	kRoom79WallCode = 2
};

struct WaterAnimation {
	const char *prefix;
	byte xPacked, y, widthPixels, height;
	byte variant;
};

const WaterAnimation kWater[] = {
	{"R79R",     7, 164, 30, 14, 1},
	{"R81WAT",   2,  97, 24, 23, 2},
	{"R81FALL", 39, 123, 34, 44, 2},
	{"R81ROCK", 91, 157, 34, 18, 2},
	{"R82W",     6, 150, 32, 31, 1}
};

} // End of anonymous namespace

bool Route::prepareProjection(uint16 from) {
	const uint room = _state.roomNumber;
	CharacterState &actor = _state.character;
	_projectionWaterNotice = false;
	// VOL3B holds the images before assigning depth in the three southern rooms.
	if (room == 81 || room == 82) {
		const uint first = room == 81 ? 1 : 4;
		const uint end = room == 81 ? 4 : 5;
		for (uint i = first; i < end; ++i)
			if (!loadHeldImages(kWater[i].prefix, 6, kWater[i].widthPixels, kWater[i].height, kWater[i].variant, true))
				return false;
	} else if (room == 83 && !loadHeldImages("R83D", 6, 12, 65, 1, true)) {
		return false;
	}
	for (uint row = 1; row < kDepthRowCount; ++row) {
		switch (room) {
		case 79: _state.depth[row] = row <= 137 ? 10 : row <= 158 ? 8 : 6; break;
		case 80: _state.depth[row] = row <= 164 ? 6 : 4; break;
		case 81: _state.depth[row] = row <= 134 ? 8 : 4; break;
		case 82: _state.depth[row] = row <= 122 ? 8 : 6; break;
		case 83: _state.depth[row] = row <= 148 ? 10 : row <= 156 ? 8 : 6; break;
		}
	}
	switch (room) {
	case 79:
		if (!loadHeldImages(kWater[0].prefix, 6, kWater[0].widthPixels, kWater[0].height, kWater[0].variant, true))
			return false;
		_state.right = 149;
		if (from == 81) {
			actor.y = 145;
		} else if (from == 80) {
			actor.setPosition(149, MAX<uint16>(actor.y, 114));
		}
		break;
	case 80:
		if (!loadHeldImages("R80D", 6, 20, 57, 2, true))
			return false;
		_state.left = 2;
		_state.right = 150;
		if (from == 78) {
			actor.setPosition(150, 118);
		} else if (from == 79) {
			actor.setPosition(2, MAX<uint16>(actor.y, 112));
		} else if (from == 82) {
			actor.y = 145;
		}
		break;
	case 81:
		_state.right = 146;
		if (from == 79) {
			const uint entryX = actor.x;
			actor.setPosition(entryX < 47 ? 19 : entryX < 91 ? 65 : 112, entryX < 47 ? 69 : entryX < 91 ? 94 : 93);
		} else if (from == 82) {
			actor.setPosition(146, CLIP<uint16>(actor.y, 115, 145));
		} else if (from == 83) {
			actor.y = 145;
		}
		break;
	case 82:
		_state.left = 2;
		if (from == 80) {
			const uint entryX = actor.x;
			actor.setPosition(entryX < 44 ? 25 : entryX < 68 ? 48 : 78, entryX < 44 ? 90 : 84);
		} else if (from == 81) {
			actor.setPosition(2, MAX<uint16>(actor.y, 119));
		}
		break;
	case 83:
		_state.top = 96;
		_state.right = 152;
		if (from == 84) {
			actor.setPosition(152, 124);
		} else if (from == 81) {
			actor.setPosition(CLIP<uint16>(actor.x, 68, 108), 96);
		}
		break;
	}
	return true;
}

bool Route::drawProjectionWater(bool publish) {
	const uint room = _state.roomNumber;
	const uint first = room == 79 ? 0 : room == 81 ? 1 : 4;
	const uint count = room == 81 ? 3 : 1;
	if (!publish)
		advancePanel(room == 81 ? 4 : 5, 6, room == 82 ? 0 : 1);
	for (uint i = 0; i < count; ++i) {
		const WaterAnimation &water = kWater[first + i];
		if (publish)
			copy(_work, _live, water.xPacked, water.y, water.widthPixels / 2, water.height);
		else if (!draw(_work, _images[i * 6 + _state.panelFrame - 1].icon, water.xPacked, water.y))
			return false;
	}
	return true;
}

bool Route::moveProjection() {
	const uint room = _state.roomNumber;
	CharacterState &actor = _state.character;
	// Lit and dark rooms share the same layout. The last matching exit wins.
	switch (room) {
	case 79:
	case 140:
		if (actor.y > _state.bottom)
			actor.room = room + 2;
		if (actor.x > _state.right)
			actor.room = room + 1;
		break;
	case 80:
	case 141:
		if (actor.x < _state.left)
			actor.room = room - 1;
		if (actor.x > _state.right && (room == 80 || (actor.y >= 118 && actor.y <= 121)))
			actor.room = 78;
		if (actor.y > _state.bottom)
			actor.room = room + 2;
		break;
	case 81:
		if (actorSpecial() == kProjectionNorthExitCode)
			actor.room = 79;
		if (actor.y > _state.bottom)
			actor.room = 83;
		if (actor.x > _state.right)
			actor.room = 82;
		break;
	case 142:
		if (actor.x > _state.right)
			actor.room = 143;
		if (actor.y < _state.top)
			actor.room = 140;
		if (actor.y > _state.bottom)
			actor.room = 144;
		break;
	case 82:
	case 143:
		if (actor.x < _state.left)
			actor.room = room - 1;
		if (room == 82 ? actorSpecial() == kProjectionNorthExitCode : actor.y < _state.top)
			actor.room = room - 2;
		break;
	case 83:
	case 144:
		if (actor.x > _state.right)
			actor.room = 84;
		if (actor.y < _state.top)
			actor.room = room - 2;
		break;
	}
	if (actor.room != room)
		return changeRoom();
	if (room >= 140)
		return moveDarkProjection();
	if (!daemon())
		return false;
	if (decompressing())
		return true;
	byte code = actorSpecial();
	if ((room == 79 && _state.specialCode == kRoom79WallCode) || (room == 80 && actor.y <= 96) ||
			(room == 82 && (actor.x == 146 || actor.y == 146)) || (room == 83 && actor.x == 4))
		code = 2;
	if (room == 81 && actor.x < 3)
		code = 1;
	const bool atWater = room == 81 ? (_doorCode == 2 && code == kSpecialNone) :
			((room == 79 || room == 82) && _doorCode == kSpecialNone && code == 1);
	if (atWater && !_projectionWaterNotice) {
		const GameTextId text = room == 79 ? kTextRoom79WaterNoticeFirst :
				room == 81 ? kTextRoom81WaterNoticeFirst : kTextRoom82WaterNoticeFirst;
		if (room == 79)
			_projectionWaterNotice = true;
		if (!sayOverRoomWork(text, room == 82 ? 3 : 2))
			return false;
		_projectionWaterNotice = true;
	} else if (_doorCode == kSpecialNone && code == (room == 81 ? 1 : 2)) {
		static const GameTextId kInvisibleWallMessages[] = {
			kTextRoom79InvisibleWallFirst, kTextRoom80InvisibleWallFirst, kTextRoom81InvisibleWallFirst,
			kTextRoom82InvisibleWallFirst, kTextRoom83InvisibleWallFirst
		};
		if (room == 79)
			actor.direction = kDirectionNone;
		if (!sayOverRoomWork(kInvisibleWallMessages[room - 79], 2))
			return false;
	} else if (room == 80 || room == 83) {
		static const Door kDoor80 = {0, 146, 103, 10, 67, kFirstDoorCode, 6};
		static const Door kDoor83 = {0, 149, 100, 6, 65, kFirstDoorCode, 6};
		return updateProximityDoor(code, room == 80 ? kDoor80 : kDoor83);
	}
	_doorCode = code;
	return true;
}

bool Route::prepareDarkProjection(uint16 from) {
	const uint room = _state.roomNumber;
	CharacterState &actor = _state.character;
	if (room == 141 || room == 144)
		setDepthBands(1, room == 141 ? 155 : 171);
	else
		memset(_state.depth + 1, 7, sizeof(_state.depth) - 1);
	switch (room) {
	case 140:
		if (from == 141)
			actor.x = 148;
		else if (from == 142)
			actor.y = 145;
		break;
	case 141:
		if (!loadHeldImages("R141D", 6, 16, 55, 1, true))
			return false;
		_state.left = 2;
		_state.right = 147;
		if (from == 140) {
			actor.x = 2;
		} else if (from == 143) {
			actor.y = 145;
		} else if (from == 78) {
			actor.setPosition(147, 119);
		}
		break;
	case 142:
		_state.top = 118;
		_state.bottom = 143;
		if (from == 140) {
			actor.y = 118;
		} else if (from == 144) {
			actor.y = 143;
		} else if (from == 143) {
			actor.setPosition(148, CLIP<uint16>(actor.y, 118, 143));
		}
		break;
	case 143:
		_state.top = 118;
		_state.left = 2;
		if (from == 142)
			actor.x = 2;
		else if (from == 141)
			actor.y = 118;
		break;
	case 144:
		if (!loadHeldImages("R144D", 6, 14, 53, 1, true))
			return false;
		_state.top = 111;
		_state.right = 136;
		if (from == 142) {
			actor.setPosition(CLIP<uint16>(actor.x, 17, 96), 111);
		} else if (from == 84) {
			actor.setPosition(136, 135);
		}
		break;
	}
	return true;
}

bool Route::moveDarkProjection() {
	const uint room = _state.roomNumber;
	// VOL3C services the daemon before the east door in 144 and after it in 141.
	if (room != 141) {
		if (!daemon())
			return false;
		if (decompressing())
			return true;
	}
	if (room == 141 || room == 144) {
		static const Door kDoor141 = {0, 140, 105, -1, -1, kFirstDoorCode, 6};
		static const Door kDoor144 = {0, 129, 121, -1, -1, kFirstDoorCode, 6};
		if (!updateProximityDoor(actorSpecial(), room == 141 ? kDoor141 : kDoor144))
			return false;
	}
	return room != 141 || daemon();
}

} // End of namespace Earthrise
