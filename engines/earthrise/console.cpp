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
#include "gui/debugger.h"

namespace Earthrise {

class Console : public GUI::Debugger {
public:
	explicit Console(EarthriseEngine &engine) : _engine(engine) {
		registerCmd("teleport", WRAP_METHOD(Console, cmdTeleport));
		registerCmd("cpsolve", WRAP_METHOD(Console, cmdCpSolve));
	}

private:
	bool cmdCpSolve(int, const char **) {
		debugPrintf("%s\n", _engine._manualWord[0] ? _engine._manualWord : "No active question.");
		return true;
	}

	bool cmdTeleport(int argc, const char **argv);
	EarthriseEngine &_engine;
};

bool Console::cmdTeleport(int argc, const char **argv) {
	if (argc != 2) {
		if (argc == 1)
			debugPrintf("Current room: %u\n", (uint)_engine._state.roomNumber);
		debugPrintf("Usage: teleport <room>\n");
		return true;
	}
	char *end;
	const long room = strtol(argv[1], &end, 10);
	if (argv[1][0] < '0' || argv[1][0] > '9' || *end || room <= 0 ||
			room > 0xffff || !Route::supportsRoom(room)) {
		debugPrintf("Enter a registered room number in decimal.\n");
		return true;
	}
	if (!_engine._pollingRoomEvents || !_engine.canSaveGameStateCurrently() ||
			_engine._state.restored || _engine._state.gameOver || !_engine._movementKeys.empty()) {
		debugPrintf("Resume ordinary play before teleporting.\n");
		return true;
	}
	_engine._teleportRoom = (uint16)room;
	detach();
	return false;
}

void EarthriseEngine::initDebugger() {
	setDebugger(new Console(*this));
}

bool EarthriseEngine::teleport(uint16 room) {
	// Most rooms have clear floor near the center. These spots avoid exits,
	// obstacles and live creatures or put the actor on the shaft ladder.
	static const struct { byte room, x, y; } kArrivals[] = {
		{1, 62, 107}, {3, 60, 115}, {4, 52, 102}, {5, 60, 106},
		{7, 26, 106}, {12, 13, 121}, {13, 50, 115}, {15, 59, 114},
		{17, 21, 125}, {18, 45, 111}, {19, 127, 116}, {38, 77, 142},
		{39, 105, 125}, {48, 27, 85}, {52, 61, 119}, {57, 14, 92},
		{59, 97, 100}, {62, 117, 108}, {70, 132, 95}, {77, 18, 96},
		{80, 80, 115}, {83, 80, 110}, {84, 116, 124}, {85, 45, 5},
		{86, 43, 103}, {90, 55, 108}, {91, 51, 96}, {94, 64, 108},
		{95, 48, 96}, {98, 63, 92}, {105, 63, 97}, {110, 24, 95},
		{111, 26, 104}, {112, 80, 109}, {113, 51, 110}, {115, 24, 95},
		{117, 30, 111}, {131, 56, 104}, {136, 134, 86}, {137, 49, 99},
		{140, 80, 123}, {141, 80, 123}, {142, 80, 118}, {143, 80, 118},
		{144, 80, 111}, {149, 72, 145}
	};
	CharacterState &actor = _state.character;
	actor.setPosition(80, room >= 8 && room <= 30 ? 115 : 95);
	for (uint i = 0; i < ARRAYSIZE(kArrivals); ++i) {
		if (kArrivals[i].room == room) {
			actor.setPosition(kArrivals[i].x, kArrivals[i].y);
			break;
		}
	}
	actor.direction = kDirectionNone;
	actor.lastDirection = kDirectionDown;
	actor.figureCount = 1;
	_state.flags[kFlagOnLadder] = room == 38 || room == 85 || room == 149;
	_state.flags[kFlagMultiuse41] = false;
	_state.specialCode = kSpecialNone;
	_status.clear();
	clearTunes(gameTime());
	// Reconstruct the scene at these coordinates as when loading a save.
	return _route.enter(room, 0, true);
}

} // End of namespace Earthrise
