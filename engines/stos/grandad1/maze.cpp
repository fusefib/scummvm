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

#include "stos/grandad1/game.h"

#include "stos/grandad1/maze_data.h"

namespace Stos {

namespace Grandad1 {

static void initializeMaze(State &state) {
	if (state.roomInitialized[kRoomMaze])
		return;

	state.roomInitialized[kRoomMaze] = 1;
	for (int y = 0; y < kMazeHeight; ++y)
		for (int x = 0; x < kMazeWidth; ++x)
			state.darkMazeCells[x][y] = kMazeVariants[y][x];
}

void Grandad1Game::refreshMazeCell() {
	if (!isMazeCell(_state.mazeX, _state.mazeY))
		return;

	for (int y = 0; y < kGridHeight; ++y) {
		for (int x = 0; x < kGridWidth; ++x) {
			const byte code = kRoomHotspots[kRoomMaze][y][x];
			_state.roomHotspotGrid[kRoomMaze][x][y] = code;
			_state.currentHotspotGrid[x][y] = code;
		}
	}

	const byte variant = _state.darkMazeCells[_state.mazeX][_state.mazeY];
	const Barrel *barrel = findBarrel(_state.mazeX, _state.mazeY);
	if (mazeVariantOpens(variant, kMazeOpenUp))
		_state.replaceHotspotCode(50, kExitUp);
	if (mazeVariantOpens(variant, kMazeOpenRight))
		_state.replaceHotspotCode(51, kExitRight);
	if (!barrel && mazeVariantOpens(variant, kMazeOpenDown))
		_state.replaceHotspotCode(52, kExitDown);
	if (mazeVariantOpens(variant, kMazeOpenLeft))
		_state.replaceHotspotCode(53, kExitLeft);
	if (barrel) {
		// Even an empty barrel blocks the lower opening and its approach.
		_state.replaceHotspotCode(3, 4);
		for (int x = 13; x <= 15; ++x)
			_state.setPersistentHotspot(kRoomMaze, x, 8, 0);
	}

	_state.syncTargetCode();
}

void Grandad1Game::enterMaze() {
	initializeMaze(_state);
	afterMazeMove();
}

void Grandad1Game::afterMazeMove() {
	refreshMazeCell();

	if (_state.darkRoomLightOn)
		++_state.litMazeVisits;
	if (_state.litMazeVisits == 20 && _state.inventory.contains(kItemLighter)) {
		_state.inventory.remove(kItemLighter);
		if (_state.selectedItem == kItemLighter)
			_state.selectedItem = kItemNone;
		_state.darkRoomLightOn = 0;
		say(kTextLighterEmpty);
	}
}

void Grandad1Game::lookInMaze() {
	if (!_state.darkRoomLightOn)
		return say(kTextMazeDark);

	switch (_state.targetCode) {
	case 4: {
		// A consumed spare battery can be discovered again.
		const Barrel *barrel = findBarrel(_state.mazeX, _state.mazeY);
		if (!barrel || _state.inventory.contains(barrel->item))
			return say(kTextEmptyBarrel);
		_state.addRoomItem(barrel->item);
		return say(barrel->description);
	}
	case 3:
	case 9:
	case kExitUp:
	case kExitRight:
	case kExitDown:
	case kExitLeft:
		return say(kTextMazeRoom);
	default:
		return say(kTextNothingUnusual);
	}
}

void Grandad1Game::useInMaze() {
	const int item = _state.selectedItem;
	if (item != kItemLighter && item != kItemTorch)
		return say(kTextNothingHappens);
	if (item == kItemTorch && _state.darkRoomLightOn)
		return say(kTextTorchAlreadyLit);

	_state.darkRoomLightOn = 1;
	_state.score += 5;
	return say(item == kItemLighter ? kTextLightLighter : kTextTurnOnTorch);
}

} // namespace Grandad1

} // namespace Stos
