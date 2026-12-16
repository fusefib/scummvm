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

#include "earthrise/game_state.h"

namespace Earthrise {

namespace {

static const int16 kDirectionDeltaX[kDirectionCount] = {0, 0, 0, -1, 1, 1, 1, -1, -1};
static const int16 kDirectionDeltaY[kDirectionCount] = {0, -1, 1, 0, 0, -1, 1, 1, -1};

} // End of anonymous namespace

void resetRoomBoundaries(GameState &state) {
	state.left = kRoomLeft;
	state.right = kRoomRight;
	state.top = kRoomTop;
	state.bottom = kRoomBottom;
}

void resetGameState(GameState &state, bool initialRun) {
	state = GameState();
	resetRoomBoundaries(state);

	state.initialRun = initialRun;
	state.soundOn = true;
	state.randomSeed = 0x12345678U;
	state.computerSoundCountdown = 40;
	initializePlayer(state);
}

void initializePlayer(GameState &state) {
	// TOPSUBS:INITIALIZE also runs inside MOVE. The room keeps its artwork
	// and local counters until the old caller reaches its return.
	state.gameOver = state.falling = false;
	state.turnCounter = state.moveCounter = state.decompressionCount = 0;
	state.character.direction = kDirectionNone;
	state.character.commandString[0] = 0;
	state.character.beeIn = kBeeInJar0;
	state.character.turns = state.character.combo = 0;
	state.character.zeldCorpsePosition = state.character.deviceStep = state.character.score = 0;
	memset(state.character.scored + 1, 0, sizeof(state.character.scored) - sizeof(state.character.scored[0]));
	memset(state.inventory, 0, sizeof(state.inventory));
	memset(state.flags, 0, sizeof(state.flags));
	state.character.room = 5;
	state.character.speed = kSpeedNormal;
	state.character.lastDirection = kDirectionDown;
	state.character.figureCount = 1;
	state.character.keyPosition = 68;
	state.character.lampPower = 100;
	state.character.magnetPower = 100;
	state.character.oxygen = 160;
	state.previousX = 1;
	state.previousY = 1;

	for (uint index = 2; index <= 11; ++index)
		state.flags[index] = true;
	state.flags[kFlagUnknown17] = true;
	state.flags[kFlagStationGateClosed] = true;
	state.flags[kFlagAntennaScrewPresent] = true;
	state.flags[kFlagAirlockPressurized] = true;
	state.flags[kFlagSlimeAlive] = true;

	if (state.initialRun) {
		state.flags[kFlagMultiuse41] = true;
		state.character.x = 137;
		state.character.y = 29;
		state.character.lastLocationX = 41;
		state.character.lastLocationY = 101;
	} else {
		state.character.x = 41;
		state.character.y = 101;
	}
}

int16 directionDeltaX(uint16 direction) {
	return direction < kDirectionCount ? kDirectionDeltaX[direction] : 0;
}

int16 directionDeltaY(uint16 direction) {
	return direction < kDirectionCount ? kDirectionDeltaY[direction] : 0;
}

} // End of namespace Earthrise
