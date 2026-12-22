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

#include "common/util.h"

namespace Stos {

namespace Grandad1 {

static int frameFor(Direction direction, int gridY) {
	switch (direction) {
	case kDirDown:  return gridY + 1;
	case kDirUp:    return gridY + 10;
	case kDirRight: return gridY + 19;
	case kDirLeft:  return gridY + 28;
	}
	return 1;
}

struct RoomExit {
	byte room, trigger, destination;
	int8 entryX, entryY;
	Direction facing;
};

static const int kKeepX = -1;

static const RoomExit kRoomExits[] = {
	{kRoomFrontGarden,       kExitUp,         kRoomEntranceHall,       8, 8, kDirUp},
	{kRoomEntranceHall,      kExitUp,         kRoomFuseCupboard,      20, 5, kDirLeft},
	{kRoomEntranceHall,      kExitDown,       kRoomFrontGarden,        8, 0, kDirDown},
	{kRoomEntranceHall,      kExitLeft,       kRoomMainHall,          20, 7, kDirLeft},
	{kRoomFuseCupboard,      kExitRight,      kRoomEntranceHall,      18, 1, kDirDown},
	{kRoomMainHall,          kExitUp,         kRoomKitchen,           10, 8, kDirUp},
	{kRoomMainHall,          kExitRight,      kRoomEntranceHall,       0, 6, kDirRight},
	{kRoomMainHall,          kExitLeft,       kRoomLounge,            20, 4, kDirLeft},
	{kRoomMainHall,          kExitToLiftHall, kRoomLiftHall,          20, 7, kDirLeft},
	{kRoomLiftHall,          kExitUp,         kRoomLanding,           20, 1, kDirDown},
	{kRoomLiftHall,          kExitRight,      kRoomMainHall,           0, 1, kDirRight},
	{kRoomKitchen,           kExitUp,         kRoomConservatory,       6, 8, kDirUp},
	{kRoomKitchen,           kExitRight,      kRoomLarder,             0, 7, kDirRight},
	{kRoomKitchen,           kExitDown,       kRoomMainHall,          11, 1, kDirDown},
	{kRoomLarder,            kExitLeft,       kRoomKitchen,           20, 2, kDirLeft},
	{kRoomLounge,            kExitRight,      kRoomMainHall,           0, 6, kDirRight},
	{kRoomConservatory,      kExitRight,      kRoomBackGarden,         0, 5, kDirRight},
	{kRoomConservatory,      kExitDown,       kRoomKitchen,            7, 2, kDirDown},
	{kRoomBackGarden,        kExitUp,         kRoomShed,              20, 4, kDirLeft},
	{kRoomBackGarden,        kExitLeft,       kRoomConservatory,      19, 5, kDirLeft},
	{kRoomShed,              kExitRight,      kRoomBackGarden,         5, 0, kDirDown},
	{kRoomMaze,              kExitLeft,       kRoomCellar,            20, 4, kDirLeft},
	{kRoomCellar,            kExitRight,      kRoomMaze,               4, 4, kDirRight},
	{kRoomLanding,           kExitUp,         kRoomLiftHall,          20, 1, kDirDown},
	{kRoomLanding,           kExitDown,       kRoomGalleryWest,        1, 2, kDirDown},
	{kRoomGalleryWest,       kExitUp,         kRoomLanding,            3, 8, kDirUp},
	{kRoomGalleryWest,       kExitRight,      kRoomGalleryMiddle,      0, 7, kDirRight},
	{kRoomGalleryMiddle,     kExitUp,         kRoomBedroom,            8, 8, kDirUp},
	{kRoomGalleryMiddle,     kExitRight,      kRoomGalleryEast,        0, 7, kDirRight},
	{kRoomGalleryMiddle,     kExitLeft,       kRoomGalleryWest,       20, 7, kDirLeft},
	{kRoomGalleryEast,       kExitUp,         kRoomToilet,             0, 5, kDirRight},
	{kRoomGalleryEast,       kExitRight,      kRoomPlantHall,          0, 7, kDirRight},
	{kRoomGalleryEast,       kExitLeft,       kRoomGalleryMiddle,     20, 7, kDirLeft},
	{kRoomPlantHall,         kExitUp,         kRoomPanelledHall,  kKeepX, 8, kDirUp},
	{kRoomPlantHall,         kExitRight,      kRoomSpareBedroom,       0, 6, kDirRight},
	{kRoomPlantHall,         kExitLeft,       kRoomGalleryEast,       20, 7, kDirLeft},
	{kRoomPanelledHall,      kExitRight,      kRoomShower,             1, 8, kDirUp},
	{kRoomPanelledHall,      kExitDown,       kRoomPlantHall,     kKeepX, 0, kDirDown},
	{kRoomPanelledHall,      kExitLeft,       kRoomSecretRoom,        20, 3, kDirLeft},
	{kRoomBedroom,           kExitRight,      kRoomBedroomCupboard,    0, 5, kDirRight},
	{kRoomBedroom,           kExitDown,       kRoomGalleryMiddle,      0, 2, kDirDown},
	{kRoomBedroomCupboard,   kExitLeft,       kRoomBedroom,           20, 2, kDirLeft},
	{kRoomShower,            kExitDown,       kRoomPanelledHall,      20, 2, kDirLeft},
	{kRoomSpareBedroom,      kExitUp,         kRoomSwitchCupboard,    16, 8, kDirUp},
	{kRoomSpareBedroom,      kExitLeft,       kRoomPlantHall,         20, 7, kDirLeft},
	{kRoomToilet,            kExitLeft,       kRoomGalleryEast,        0, 2, kDirDown},
	{kRoomSwitchCupboard,    kExitDown,       kRoomSpareBedroom,      19, 2, kDirDown},
	{kRoomSecretRoom,        kExitRight,      kRoomPanelledHall,       0, 3, kDirRight}
};

bool Grandad1Game::takeExit(Direction direction) {
	if (_state.currentRoom == kRoomMaze) {
		const bool toCellar = direction == kDirLeft && _state.mazeX == 0 && _state.mazeY == 3;
		if (!toCellar)
			return crossMazeCell(direction);
	}

	for (uint i = 0; i < ARRAYSIZE(kRoomExits); ++i) {
		const RoomExit &door = kRoomExits[i];
		if (door.room != _state.currentRoom || door.trigger != _state.targetCode)
			continue;

		_state.currentRoom = door.destination;
		if (door.entryX != kKeepX)
			_state.cursorGridX = door.entryX;
		_state.cursorGridY = door.entryY;
		_state.wheelchairFrame = frameFor(door.facing, door.entryY);
		_state.roomTransitioned = true;
		return true;
	}
	return false;
}

bool Grandad1Game::crossMazeCell(Direction direction) {
	int nx = _state.mazeX;
	int ny = _state.mazeY;
	int entryX, entryY;

	switch (direction) {
	case kDirRight:
		++nx;
		entryX = 5;
		entryY = 4;
		break;
	case kDirLeft:
		--nx;
		entryX = 14;
		entryY = 4;
		break;
	case kDirUp:
		--ny;
		entryX = 10;
		entryY = 8;
		break;
	case kDirDown:
		++ny;
		entryX = 10;
		entryY = 2;
		break;
	default:
		return false;
	}

	if (!isMazeCell(nx, ny))
		return false;

	_state.mazeX = nx;
	_state.mazeY = ny;
	_state.cursorGridX = entryX;
	_state.cursorGridY = entryY;
	_state.wheelchairFrame = frameFor(direction, entryY);
	_state.roomTransitioned = true;
	return true;
}

void Grandad1Game::moveDiagonal(Direction horizontal, Direction vertical) {
	// Diagonals charge each accepted step but cannot trigger exits.
	moveStep(horizontal, false);
	moveStep(vertical, false);

	// Face horizontally at the depth edge or a blocked vertical step.
	const int nextY = _state.cursorGridY + (vertical == kDirUp ? -1 : 1);
	if (_state.hotspotAt(_state.cursorGridX, nextY) == 0)
		_state.wheelchairFrame = frameFor(horizontal, _state.cursorGridY);
}

void Grandad1Game::moveStep(Direction direction, bool allowTransition) {
	_state.roomTransitioned = false;
	_state.syncTargetCode();

	// Exits test the previous facing, except the second left door in the main hall.
	const int frame = _state.wheelchairFrame;
	const int target = _state.targetCode;
	int nx = _state.cursorGridX;
	int ny = _state.cursorGridY;
	bool facingExit = false;
	switch (direction) {
	case kDirRight:
		++nx;
		facingExit = target == kExitRight && frame > 18 && frame < 28;
		break;
	case kDirLeft:
		--nx;
		facingExit = (target == kExitLeft && frame > 27) ||
		             (target == kExitToLiftHall && _state.currentRoom == kRoomMainHall);
		break;
	case kDirUp:
		--ny;
		facingExit = target == kExitUp && frame > 9 && frame < 19;
		break;
	case kDirDown:
		++ny;
		facingExit = target == kExitDown && frame < 10;
		break;
	}

	// Only interior steps cost battery charge.
	if (allowTransition && facingExit && takeExit(direction))
		return;

	if (_state.hotspotAt(nx, ny)) {
		_state.cursorGridX = nx;
		_state.cursorGridY = ny;
		if (_state.wheelchairBatteryCharge > 0)
			--_state.wheelchairBatteryCharge;
		_state.syncTargetCode();
	}

	// A blocked step still turns the chair for the next press.
	_state.wheelchairFrame = frameFor(direction, _state.cursorGridY);
}

void Grandad1Game::move(Direction direction, int vertical) {
	const int oldRoom = _state.currentRoom;
	if (vertical)
		moveDiagonal(direction, vertical < 0 ? kDirUp : kDirDown);
	else
		moveStep(direction, true);

	_sceneDirty = true;
	if (_state.currentRoom != oldRoom) {
		presentLiftDeparture(oldRoom);
		if (!enterRoom())
			return;
	} else if (oldRoom == kRoomMaze && _state.roomTransitioned) {
		afterMazeMove();
	}
	checkBattery();
}

} // namespace Grandad1

} // namespace Stos
