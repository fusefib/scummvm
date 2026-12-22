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

#include "stos/presenter.h"

namespace Stos {

namespace Grandad1 {

static void refreshLucy(State &state) {
	// Leave Lucy's cells alone when neither conversation is available.
	byte code;
	if (state.bucketFillCount == 2 && state.lucyFavourUnlocked == 1)
		code = 30;
	else if (state.inventory.contains(kItemButter))
		code = 20;
	else
		return;
	for (int y = 5; y <= 7; ++y)
		state.setPersistentHotspot(kRoomBackGarden, 20, y, code);
}

static void initializeRoomGrid(State &state, int room) {
	if (state.roomInitialized[room])
		return;

	// Repairing the fuse can power the lift before the first visit.
	const bool powered = room == kRoomLiftHall && state.roomHotspotGrid[room][20][1] == kExitUp;
	state.roomInitialized[room] = 1;
	for (int y = 0; y < kGridHeight; ++y)
		for (int x = 0; x < kGridWidth; ++x)
			state.roomHotspotGrid[room][x][y] = kRoomHotspots[room][y][x];

	if (powered)
		state.powerLift();
}

void Grandad1Game::initializeRoom() {
	const int room = _state.currentRoom;
	if (room == kRoomMaze) {
		enterMaze();
		return;
	}

	initializeRoomGrid(_state, room);
	if (room == kRoomBackGarden) {
		_state.retainLucyPicture = 0;
		refreshLucy(_state);
	}
	_state.copyPersistentRoomToCurrent();
	_state.syncTargetCode();

	// The lift returns upstairs only after the arrival message is dismissed.
	if (room == kRoomCellar && _state.cursorGridX == 3) {
		_liftArrival = true;
		say(kTextLiftArrival);
	}
}

bool Grandad1Game::enterRoom(bool newGame) {
	if (!loadRoomAssets(_state.currentRoom)) {
		if (newGame) {
			_room = StosPackedPicture();
			_roomMask = StosPackedPicture();
		}
		_fatalMode = true;
		_message = newGame ? "The first Grandad room could not be loaded." : "A Grandad room resource is missing.";
		return false;
	}

	initializeRoom();
	return true;
}

void Grandad1Game::presentLiftDeparture(int fromRoom) {
	if (!((fromRoom == kRoomLiftHall && _state.currentRoom == kRoomLanding) ||
	      (fromRoom == kRoomLanding && _state.currentRoom == kRoomLiftHall)))
		return;
	beginRoomFrame();
	if (fromRoom == kRoomLanding) {
		_ui.bar(192, 46, 227, 113, 14);
		_ui.bar(209, 46, 209, 113, 13);
		drawMaskPatch(70, 10, 150, 170, 40, 10);
	}
	_presenter->submit(_screen.rawSurface());
	_presenter->flush();
}

void Grandad1Game::rideManualLift(TextId text, int room, int x, int y, int frame) {
	// Show the departure above the old lift, without an extra acknowledgement.
	say(text);
	drawGameUi();
	_presenter->submit(_screen.rawSurface());
	_presenter->flush();
	_message.clear();
	_state.currentRoom = room;
	_state.cursorGridX = x;
	_state.cursorGridY = y;
	_state.wheelchairFrame = frame;
	_state.roomTransitioned = true;
	enterRoom();
}

} // namespace Grandad1

} // namespace Stos
