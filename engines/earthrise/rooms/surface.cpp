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
#include "common/util.h"

// Rooms 8-30 and 85 share the surface movement, depth and exit tables.

namespace Earthrise {

namespace {

// Room/routine-specific values of the native special attribute.
enum {
	kRoom27FallCode = 7,
	kSeaMonsterCode = 1,
	kRoom18DeepWaterBoundary = 1,
	kRoom29ExitCode = 7
};

enum SurfaceExit {
	kExitNone = 0,
	kExitUp = 1 << 0,
	kExitDown = 1 << 1,
	kExitLeft = 1 << 2,
	kExitRight = 1 << 3,
	kExitAll = kExitUp | kExitDown | kExitLeft | kExitRight
};

} // End of anonymous namespace

struct Route::SurfaceRoom {
	byte room;
	byte top, left, right, bottom;
	byte exits;
	bool seaMonster;
	struct { byte lastRow, depth; } bands[4];
};

const Route::SurfaceRoom *Route::findSurfaceRoom(uint16 room) {
	static const SurfaceRoom kSurfaceRooms[] = {
		{ 8, 75, 1, 148, 145, kExitDown | kExitRight, false, {{135, 7}, {167, 5}, {179, 3}}},
		{ 9, 85, 1, 148, 145, kExitDown | kExitLeft | kExitRight, false, {{144, 8}, {179, 6}}},
		{10, 104, 1, 106, 145, kExitDown | kExitLeft, true, {{179, 7}}},
		{11, 77, 8, 148, 145, kExitDown | kExitRight, false, {{179, 7}}},
		{12, 84, 1, 148, 145, kExitAll, false, {{127, 12}, {135, 7}, {179, 5}}},
		{13, 64, 1, 148, 145, kExitAll, false, {{164, 8}, {179, 5}}},
		{14, 81, 1, 89, 145, kExitUp | kExitDown | kExitLeft, true, {{179, 7}}},
		{15, 66, 40, 148, 145, kExitUp | kExitDown | kExitRight, false, {{130, 10}, {162, 8}, {179, 5}}},
		{16, 89, 1, 148, 145, kExitAll, false, {{179, 5}}},
		{17, 60, 1, 148, 145, kExitAll, false, {{144, 8}, {179, 6}}},
		{18, 65, 1, 114, 145, kExitUp | kExitDown | kExitLeft, true, {{179, 7}}},
		{19, 67, 35, 148, 145, kExitUp | kExitDown | kExitRight, false, {{114, 8}, {142, 6}, {166, 4}, {179, 2}}},
		{20, 68, 1, 148, 145, kExitAll, false, {{179, 5}}},
		{21, 64, 1, 148, 145, kExitAll, false, {{115, 8}, {179, 7}}},
		{22, 59, 1, 106, 145, kExitUp | kExitDown | kExitLeft, true, {{179, 7}}},
		{23, 58, 34, 148, 145, kExitUp | kExitDown | kExitRight, false, {{179, 5}}},
		{24, 62, 1, 148, 145, kExitAll, false, {{122, 8}, {179, 5}}},
		{25, 64, 1, 148, 145, kExitAll, false, {{179, 7}}},
		{26, 59, 1, 103, 145, kExitUp | kExitDown | kExitLeft, true, {{179, 7}}},
		{27, 18, 1, 148, 130, kExitUp, false, {{113, 8}, {179, 5}}},
		{28, 50, 1, 148, 140, kExitUp | kExitRight, false, {{179, 7}}},
		{29, 50, 1, 148, 137, kExitUp | kExitLeft | kExitRight, false, {{179, 5}}},
		{30, 50, 1, 122, 132, kExitUp | kExitLeft, true, {{179, 7}}},
		{85, 4, 42, 115, 146, kExitNone, false, {{179, 6}}}
	};
	for (uint i = 0; i < ARRAYSIZE(kSurfaceRooms); ++i)
		if (kSurfaceRooms[i].room == room)
			return &kSurfaceRooms[i];
	return nullptr;
}

bool Route::prepareSurface() {
	_state.top = _surface->top;
	_state.left = _surface->left;
	_state.right = _surface->right;
	_state.bottom = _surface->bottom;
	for (uint y = 0, band = 0; y < kDepthRowCount; ++y) {
		if (y > _surface->bands[band].lastRow)
			++band;
		_state.depth[y] = _surface->bands[band].depth;
	}
	if (_state.roomNumber == 19)
		return prepareExcavation();
	if (_state.roomNumber == 16)
		return !_state.falling || loadHeldImages("R16POD", 3, 46, 23, 1, false);
	if (_state.roomNumber != 12)
		return true;
	if (_state.flags[kFlagMainEngineStarted] && _state.flags[kFlagSlimeAlive] && !loadHeldImages("R12SM", 6, 26, 6, 1, true))
		return false;
	return loadHeldImages("R12OP1", 1, 32, 36, 1, true);
}

uint Route::antennaBoxStage() const {
	if (!_state.flags[kFlagAntennaPowered])
		return kCutWires;
	if (!_state.flags[kFlagAntennaBoxCoverAttached])
		return kRemoveCover;
	return _state.flags[kFlagAntennaBoxLocked] ? 0 : kUnlockBox;
}

bool Route::drawSurfaceEntry() {
	IconData icon;
	const uint16 room = _state.roomNumber;
	const char *archive = roomResourceArchive(room);
	if (room == 15) {
		const uint stage = antennaBoxStage();
		return !stage || (_resources.loadIcon(archive, numberedResourceName("R15O", stage), icon) &&
				draw(_room.pixels, icon, icon.x / 2, icon.y));
	}
	if (room == 19)
		return drawExcavationEntry();
	if (room == 21 && _state.flags[kFlagSkylightBroken])
		return _resources.loadIcon(archive, "R21O1", icon) && draw(_room.pixels, icon, icon.x / 2, icon.y);
	if ((room == 23 && !_state.flags[kFlagForcefieldsActive]) || (room == 25 && !_state.flags[kFlagSkylightBroken]))
		return _resources.loadIcon(archive, room == 23 ? "R23O1" : "R25O1", icon) &&
				draw(_room.pixels, icon, icon.x / 2, icon.y);
	if (room == 16)
		return _state.falling || (_resources.loadIcon(archive, "R16OP1", icon) && draw(_room.pixels, icon, 74, 81));
	if (room != 12)
		return true;
	if (_state.falling && (!_resources.loadIcon(archive, "R12L7", icon) || !draw(_room.pixels, icon, 86, 128) ||
			!_resources.loadIcon(archive, "R12D7", icon) || !draw(_room.pixels, icon, 83, 92)))
		return false;
	if (!_state.flags[kFlagSlimeAlive])
		return _resources.loadIcon(archive, "R12MM14", icon) && draw(_room.pixels, icon, 89, 141);
	return !_state.flags[kFlagMainEngineStarted] || draw(_room.pixels, _images[5].icon, 86, 94);
}

bool Route::finishSurfaceEntry(uint16 from, bool restore) {
	const uint16 room = _state.roomNumber;
	if (room == 12 && _state.flags[kFlagMultiuse41]) {
		if (_state.falling)
			return true;
		const IconData &seat = _images.back().icon;
		return draw(_work, seat, 46, 104) && draw(_live, seat, 46, 104);
	}
	if (restore || (room == 16 && _state.falling))
		return true;

	CharacterState &actor = _state.character;
	if (room == 85)
		actor.x -= 5;
	if (!_state.flags[kFlagOnLadder]) {
		actor.setPosition(CLIP<uint16>(actor.x, _state.left + 1, _state.right - 1),
				CLIP<uint16>(actor.y, _state.top + 1, _state.bottom - 1));
	}
	if (room == 13 && from == 40)
		actor.setPosition(74, 144);
	if (room == 15) {
		if (from == 36 || from == 38)
			actor.setPosition(113, from == 36 ? _state.bottom : 4);
		else if (from == 16)
			actor.y = actor.y <= 105 ? 90 : 119;
	}
	if (room == 23 && from == 27)
		actor.setPosition(130, 144);
	if (room == 24 && from == 149)
		actor.setPosition(69, 129);
	if (room == 29 && from == 31)
		actor.setPosition(78, 136);
	if (room == 27 && (from == 23 || from == 85))
		actor.setPosition(from == 23 ? 119 : 51, from == 23 ? 19 : 120);
	if (room == 85 && _state.flags[kFlagOnLadder]) {
		actor.x = 45;
		if (from == 27)
			actor.y = 5;
		else if (from == 130)
			actor.y = 145;
	}
	return true;
}

bool Route::updateLandingSlime() {
	if (!_state.flags[kFlagMainEngineStarted] || !_state.flags[kFlagSlimeAlive])
		return true;
	advancePanel(21, 6);
	return draw(_work, _images[_state.panelFrame - 1].icon, 86, 94);
}

bool Route::moveSurface() {
	CharacterState &actor = _state.character;
	if (_state.roomNumber == 27) {
		if (_state.specialCode == kRoom27FallCode && !_state.flags[kFlagOnLadder]) {
			if (!sayOverRoomWork(kTextRoom27FallPrelude, 1, 0, true) ||
					!fall((int16)actor.x, (int16)actor.y, 128, 8, 1))
				return false;
			_state.falling = true;
			return changeRoom(85);
		}
		if (_state.flags[kFlagOnLadder] && actor.y > 122)
			return changeRoom(85);
	}
	if (_state.roomNumber == 85 && !updateLadder())
		return false;
	if (_surface->seaMonster && _state.roomNumber != 10 && _state.specialCode == kSeaMonsterCode)
		return seaMonster();
	if (_state.roomNumber == 18 && _state.specialCode > kRoom18DeepWaterBoundary)
		return deepWater();
	if (_state.roomNumber == 12 && _state.flags[kFlagMainEngineStarted] && _state.flags[kFlagSlimeAlive] &&
			_state.character.y == 100 && _state.character.x > 83 && _state.character.x < 91)
		return slimeAttack();
	if (!daemon())
		return false;
	if (decompressing())
		return true;
	if (_state.restored || actor.room != _state.roomNumber)
		return changeRoom();
	if (_state.roomNumber == 85) {
		if (actor.y <= _state.top)
			actor.room = 27;
		else if (actor.y >= _state.bottom)
			actor.room = 130;
		return actor.room == 85 || changeRoom();
	}
	if (_state.roomNumber == 27 && !updateLadder())
		return false;
	if (_state.roomNumber == 15) {
		if (!updateLadder())
			return false;
		if (_state.flags[kFlagOnLadder] && (actor.y < 3 || actor.y > _state.bottom))
			return changeRoom(actor.y < 3 ? 38 : 36);
	}
	// ROOM10 checks its shoreline after DEAMON. The other five check before it.
	if (_state.roomNumber == 10 && _state.specialCode == kSeaMonsterCode)
		return seaMonster();
	if (_state.roomNumber == 13 || _state.roomNumber == 24) {
		if (!updateLadder())
			return false;
		const bool station = _state.roomNumber == 13;
		if (_state.flags[kFlagOnLadder] && (station ? actor.y == _state.bottom : (int16)actor.y >= 134))
			return changeRoom(station ? 40 : 149);
	}
	if (_state.flags[kFlagOnLadder] || (_state.roomNumber == 12 && _state.flags[kFlagMultiuse41]))
		return true;
	if (actor.y == _state.top && (_surface->exits & kExitUp)) {
		actor.room -= 4;
		actor.y = kRoomBottom;
	} else if (actor.y == _state.bottom && (_surface->exits & kExitDown)) {
		actor.room += 4;
		actor.y = kRoomTop;
	} else if (actor.x == _state.left && (_surface->exits & kExitLeft)) {
		--actor.room;
		actor.x = kRoomRight;
	} else if (actor.x == _state.right && (_surface->exits & kExitRight)) {
		++actor.room;
		actor.x = kRoomLeft;
	} else if (_state.roomNumber == 29 && _state.specialCode == kRoom29ExitCode) {
		actor.room = 31;
		actor.x = 99;
	}
	return actor.room == _state.roomNumber || changeRoom();
}

bool Route::landingDoor(bool opening) {
	const char *archive = roomResourceArchive(12);
	IconData lift[7];
	IconData door[7];
	for (uint i = 0; i < 7; ++i) {
		if (!_resources.loadIcon(archive, numberedResourceName("R12L", i + 1), lift[i]) ||
				!_resources.loadIcon(archive, numberedResourceName("R12D", i + 1), door[i]))
			return false;
	}
	if (opening && (!drawHeld(_work, "R12OP1", 46, 104) || !drawHeld(_live, "R12OP1", 46, 104)))
		return false;
	for (uint bank = 0; bank < 2; ++bank) {
		const bool outer = opening == (bank == 0);
		const IconData *frames = outer ? door : lift;
		const int x = outer ? 83 : 86, y = outer ? 92 : 128;
		if (!publishCue(outer ? (opening ? kSoundCueOpenLock : kSoundCueCloseLock) :
				(opening ? kSoundCueOpenNormal : kSoundCueCloseNormal)))
			return false;
		for (int step = 0; step < 7; ++step) {
			if (!draw(_live, frames[opening ? 6 - step : step], x, y) || !_host.roomHold(100))
				return false;
		}
	}
	return !opening || (draw(_room.pixels, door[0], 83, 92) && draw(_work, door[0], 83, 92) &&
			draw(_room.pixels, lift[0], 86, 128) && draw(_work, lift[0], 86, 128));
}

bool Route::runSurfaceArrival() {
	if (_state.roomNumber == 12) {
		if (!landingDoor(true))
			return false;
		_state.falling = false;
		_state.flags[kFlagMultiuse41] = true;
		_state.character.setPosition(145, 28);
		_state.character.lastLocationX = 54;
		_state.character.lastLocationY = 99;
		return true;
	}
	const bool landing = _state.flags[kFlagMultiuse41];
	const int step = landing ? 1 : -1;
	int repeats = landing ? 1 : 5;
	uint flash = 0;
	for (int y = landing ? 1 : 80; y >= 1 && y <= 80; y += step) {
		if (y % 21 == 0) {
			repeats += step;
			flash = 7;
		}
		for (int sub = 1; sub <= repeats; ++sub) {
			const uint frame = flash ? sub % 2 + 1 : 0;
			copy(_room.pixels, _work, 76, y - 1, 25, 25);
			if (!draw(_work, _images[frame].icon, 77, y))
				return false;
			copy(_work, _live, 77, y, 25, 25);
			if (!_host.roomHold(landing ? 40 : 30))
				return false;
			if (flash)
				--flash;
		}
	}
	_state.falling = landing;
	return changeRoom(landing ? 12 : 65);
}

bool Route::landingCommand(const ParsedCommand &parsed) {
	CharacterState &actor = _state.character;
	const bool liveSlime = _state.flags[kFlagMainEngineStarted] && _state.flags[kFlagSlimeAlive];
	if (liveSlime && parsed.matches("SHOOT SLIME"))
		return _host.sayRoomText(kTextRoom12ShootFirst, 2);
	if (parsed.matches("LOOK POD")) {
		if (liveSlime)
			return _host.sayRoomText(kTextRoom12LookPodPrefix, 4);
		const GameTextId pod[] = {kTextRoom12LookPodPrefix, kTextRoom12LookPodInactiveSecond};
		return _host.sayRoomText(pod, ARRAYSIZE(pod));
	}
	if (_state.flags[kFlagMainEngineStarted] && parsed.matches("LOOK SLIME"))
		return _host.sayRoomText(liveSlime ? kTextRoom12LookSlimeLiveFirst : kTextRoom12LookSlimeInactive, liveSlime ? 3 : 1);
	if (_state.flags[kFlagMainEngineStarted] && (parsed.matches("TAKE SLIME") || parsed.matches("TAKE PUDDLE")))
		return _host.sayRoomText(liveSlime ? kTextRoom12TakeSlimeLiveFirst : kTextRoom12TakeSlimeInactive, liveSlime ? 2 : 1);
	if (!_state.inventory[kInventoryCake] && parsed.matches("CAKE") && !parsed.matches("LOOK"))
		return _host.sayRoomText(kTextRoom12CakeMissing);
	if (liveSlime && parsed.matches("GIVE CAKE SLIME"))
		return _host.sayRoomText(kTextRoom12GiveCakeFirst, 2);
	if (liveSlime && (parsed.matches("THROW CAKE POD") || parsed.matches("THROW CAKE SLIME")))
		return actor.y >= 112 ? throwCake() : _host.sayRoomText(kTextRoom12ThrowNearFirst, 2);
	if (liveSlime && parsed.matches("THROW CAKE"))
		return _host.sayRoomText(kTextRoom12ThrowWhereFirst, 2);
	if (parsed.matches("SIT")) {
		if (_state.flags[kFlagMultiuse41])
			return _host.sayRoomText(kTextRoom12SitAlready);
		if (ABS((int)actor.x - 54) > 4 || ABS((int)actor.y - 98) > 4)
			return _host.sayRoomText(farText());
		actor.lastLocationX = actor.x;
		actor.lastLocationY = actor.y;
		actor.setPosition(147, 28);
		if (!_host.roomMove() || !drawHeld(_work, "R12OP1", 46, 104) || !drawHeld(_live, "R12OP1", 46, 104) ||
				!_host.sayRoomText(kTextRoom12PodSitFirst, 2))
			return false;
		_state.flags[kFlagMultiuse41] = true;
		return true;
	}
	if (_state.flags[kFlagMultiuse41] && parsed.matches("LOOK DOWN"))
		return _host.sayRoomText(kTextRoom12LookDown);
	if (_state.flags[kFlagMultiuse41] && (parsed.matches("GET UP") || parsed.matches("STAND"))) {
		copy(_room.pixels, _live, 46, 104, 16, 36);
		copy(_room.pixels, _work, 46, 104, 16, 36);
		actor.setPosition(actor.lastLocationX, actor.lastLocationY);
		if (!_host.roomMove())
			return false;
		_state.flags[kFlagMultiuse41] = false;
		return true;
	}
	if (parsed.matches("LOOK PANEL") || parsed.matches("PRESS")) {
		if (!_state.flags[kFlagMultiuse41])
			return _host.sayRoomText(kTextRoom12PanelUnseatedFirst, 3);
		if (parsed.matches("LOOK PANEL"))
			return _host.sayRoomText(kTextRoom12PanelSeatedFirst, 6);
		bool depart = parsed.matches("PRESS RETURN");
		if (!depart && !parsed.matches("PRESS FLIGHT")) {
			if (!parsed.matches("PRESS BUTTON"))
				return commonCommand(parsed);
			byte selected = 0;
			if (!_host.roomMenu(kTextRoom12PanelMenuFirst, kTextRoom12PanelMenuSecond, 2, 10, 10, selected))
				return false;
			if (!selected)
				return true;
			depart = selected == 2;
		}
		const GameTextId prefix[] = {
			kTextRoom12PodButtonPrefix,
			depart ? kTextRoom12PodReturnSecond : kTextRoom12PodFlightInitialSecond
		};
		if (!_host.sayRoomText(prefix, ARRAYSIZE(prefix)))
			return false;
		if (depart) {
			if (!landingDoor(false))
				return false;
			_state.falling = true;
			_state.flags[kFlagMultiuse41] = false;
			return changeRoom(16);
		}
		return _host.sayRoomText(kTextRoom12PodFlightFinalFirst, 5);
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
