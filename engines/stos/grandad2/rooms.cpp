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

#include "stos/grandad2/game.h"

#include "common/util.h"

namespace Stos {

namespace Grandad2 {

using Grandad::Direction;
using Grandad::kDirDown;
using Grandad::kDirLeft;
using Grandad::kDirRight;
using Grandad::kDirUp;

struct Exit {
	RoomId room;
	Direction direction;
	RoomId destination;
	Direction facing;
	int8 entryX, entryY;
	byte firstRow, lastRow;
};

// Along a continuous path the chair keeps both its row and its current frame.
static const int kKeepY = -1;

static const Exit kExits[] = {
	{kRoomGents,             kDirLeft,  kRoomFlowerBeds,        kDirLeft,  14,      0, 0, 8},
	{kRoomFlowerBeds,        kDirLeft,  kRoomPark,              kDirLeft,  20, kKeepY, 0, 8},
	{kRoomFlowerBeds,        kDirRight, kRoomGents,             kDirRight,  0,      5, 0, 1},
	{kRoomFlowerBeds,        kDirRight, kRoomRoadworks,         kDirRight,  0, kKeepY, 2, 8},
	{kRoomPark,              kDirLeft,  kRoomParkEntrance,      kDirUp,     6,      8, 0, 8},
	{kRoomPark,              kDirRight, kRoomFlowerBeds,        kDirRight,  0, kKeepY, 0, 8},
	{kRoomParkEntrance,      kDirUp,    kRoomPagoda,            kDirUp,     8,      8, 0, 8},
	{kRoomParkEntrance,      kDirDown,  kRoomPark,              kDirRight,  5,      0, 0, 8},
	{kRoomPagoda,            kDirLeft,  kRoomStaircase,         kDirLeft,  20, kKeepY, 0, 8},
	{kRoomPagoda,            kDirRight, kRoomFountain,          kDirRight,  0, kKeepY, 0, 8},
	{kRoomPagoda,            kDirDown,  kRoomParkEntrance,      kDirDown,   4,      0, 0, 8},
	{kRoomFountain,          kDirLeft,  kRoomPagoda,            kDirLeft,  20, kKeepY, 0, 8},
	{kRoomFountain,          kDirRight, kRoomFishingPond,       kDirRight,  0, kKeepY, 0, 8},
	{kRoomFishingPond,       kDirLeft,  kRoomFountain,          kDirLeft,  20, kKeepY, 0, 8},
	{kRoomFishingPond,       kDirRight, kRoomTicketOffice,      kDirRight,  0, kKeepY, 0, 8},
	{kRoomTicketOffice,      kDirLeft,  kRoomFishingPond,       kDirLeft,  20, kKeepY, 0, 8},
	{kRoomTicketOffice,      kDirUp,    kRoomFunlandGate,       kDirUp,     8,      8, 0, 8},
	{kRoomTicketOffice,      kDirDown,  kRoomClearing,          kDirDown,   9,      0, 0, 8},
	{kRoomClearing,          kDirLeft,  kRoomWoods,             kDirLeft,  20, kKeepY, 0, 8},
	{kRoomClearing,          kDirUp,    kRoomTicketOffice,      kDirUp,     9,      8, 0, 8},
	{kRoomClearing,          kDirDown,  kRoomIceCreamVan,       kDirDown,   9,      0, 0, 8},
	{kRoomWoods,             kDirRight, kRoomClearing,          kDirRight,  0,      7, 0, 8},
	{kRoomIceCreamVan,       kDirLeft,  kRoomRoadworks,         kDirLeft,  20, kKeepY, 0, 8},
	{kRoomIceCreamVan,       kDirUp,    kRoomClearing,          kDirUp,    12,      8, 0, 8},
	{kRoomRoadworks,         kDirLeft,  kRoomLadies,            kDirLeft,  20,      5, 0, 1},
	{kRoomRoadworks,         kDirLeft,  kRoomFlowerBeds,        kDirLeft,  20, kKeepY, 2, 8},
	{kRoomRoadworks,         kDirRight, kRoomIceCreamVan,       kDirRight,  0, kKeepY, 0, 8},
	{kRoomLadies,            kDirRight, kRoomRoadworks,         kDirRight,  7,      0, 0, 8},
	{kRoomStaircase,         kDirLeft,  kRoomOffice,            kDirLeft,  17,      7, 0, 8},
	{kRoomStaircase,         kDirRight, kRoomPagoda,            kDirRight,  0, kKeepY, 0, 8},
	{kRoomOffice,            kDirRight, kRoomStaircase,         kDirRight,  0,      3, 0, 8},
	{kRoomFunlandGate,       kDirRight, kRoomFairground,        kDirRight,  0,      8, 0, 8},
	{kRoomFunlandGate,       kDirDown,  kRoomTicketOffice,      kDirDown,  12,      0, 0, 8},
	{kRoomFairground,        kDirLeft,  kRoomCircus,            kDirLeft,  20,      8, 0, 1},
	{kRoomFairground,        kDirLeft,  kRoomFunlandGate,       kDirLeft,  17,      1, 2, 8},
	{kRoomFairground,        kDirRight, kRoomMainStreet,        kDirRight,  0,      8, 0, 1},
	{kRoomFairground,        kDirRight, kRoomSideShow,          kDirRight,  4,      1, 2, 8},
	{kRoomSideShow,          kDirLeft,  kRoomFairground,        kDirLeft,  16,      6, 0, 3},
	{kRoomSideShow,          kDirLeft,  kRoomCloakroom,         kDirLeft,  17,      7, 4, 8},
	{kRoomCloakroom,         kDirRight, kRoomSideShow,          kDirRight,  4,      8, 0, 8},
	{kRoomCircus,            kDirRight, kRoomFairground,        kDirRight,  0,      0, 0, 8},
	{kRoomCircus,            kDirUp,    kRoomMenagerie,         kDirUp,    12,      8, 0, 8},
	{kRoomMenagerie,         kDirDown,  kRoomCircus,            kDirDown,  10,      0, 0, 8},
	{kRoomMainStreet,        kDirLeft,  kRoomFairground,        kDirLeft,  20,      0, 0, 8},
	{kRoomMainStreet,        kDirRight, kRoomGiftShop,          kDirRight,  1,      2, 0, 8},
	{kRoomMainStreet,        kDirUp,    kRoomBarbecue,          kDirUp,    12,      8, 0, 8},
	{kRoomBarbecue,          kDirLeft,  kRoomForest,            kDirLeft,  20,      2, 0, 3},
	{kRoomBarbecue,          kDirLeft,  kRoomForest,            kDirLeft,  20,      7, 4, 8},
	{kRoomBarbecue,          kDirRight, kRoomVolcano,           kDirRight,  0,      7, 0, 8},
	{kRoomBarbecue,          kDirDown,  kRoomMainStreet,        kDirDown,  10,      0, 0, 8},
	{kRoomGiftShop,          kDirLeft,  kRoomMainStreet,        kDirLeft,  20,      3, 0, 8},
	{kRoomForest,            kDirRight, kRoomBarbecue,          kDirRight,  0,      1, 0, 3},
	{kRoomForest,            kDirRight, kRoomBarbecue,          kDirRight,  0,      7, 4, 8},
	{kRoomForest,            kDirUp,    kRoomCaribbean,         kDirUp,    12,      8, 0, 8},
	{kRoomCaribbean,         kDirLeft,  kRoomPirates,           kDirLeft,  20,      6, 0, 8},
	{kRoomCaribbean,         kDirRight, kRoomAztec,             kDirRight,  0,      8, 0, 8},
	{kRoomCaribbean,         kDirUp,    kRoomTank,              kDirUp,    12,      8, 0, 8},
	{kRoomCaribbean,         kDirDown,  kRoomForest,            kDirDown,   2,      0, 0, 8},
	{kRoomPirates,           kDirRight, kRoomCaribbean,         kDirRight,  0,      2, 0, 8},
	{kRoomTank,              kDirLeft,  kRoomBoiler,            kDirLeft,  20,      6, 0, 8},
	{kRoomTank,              kDirDown,  kRoomCaribbean,         kDirDown,  14,      0, 0, 8},
	{kRoomBoiler,            kDirRight, kRoomTank,              kDirRight,  4,      3, 0, 8},
	{kRoomAztec,             kDirLeft,  kRoomCaribbean,         kDirLeft,  20,      2, 0, 8},
	{kRoomAztec,             kDirRight, kRoomFuture,            kDirRight,  0,      8, 0, 8},
	{kRoomAztec,             kDirUp,    kRoomControl,           kDirUp,    10,      8, 0, 8},
	{kRoomFuture,            kDirLeft,  kRoomAztec,             kDirLeft,  20,      8, 0, 8},
	{kRoomFuture,            kDirRight, kRoomUnderwater,        kDirRight,  0,      7, 0, 8},
	{kRoomFuture,            kDirUp,    kRoomSpaceship,         kDirUp,    12,      8, 0, 8},
	{kRoomFuture,            kDirDown,  kRoomVolcano,           kDirDown,   8,      0, 0, 8},
	{kRoomSpaceship,         kDirDown,  kRoomFuture,            kDirDown,   3,      2, 0, 8},
	{kRoomUnderwater,        kDirLeft,  kRoomFuture,            kDirLeft,  20,      7, 0, 8},
	{kRoomVolcano,           kDirLeft,  kRoomBarbecue,          kDirLeft,  20,      5, 0, 8},
	{kRoomVolcano,           kDirRight, kRoomPrehistoric,       kDirRight,  0,      7, 0, 8},
	{kRoomVolcano,           kDirUp,    kRoomFuture,            kDirUp,    10,      8, 0, 8},
	{kRoomPrehistoric,       kDirLeft,  kRoomVolcano,           kDirLeft,  19,      6, 0, 8},
	{kRoomPrehistoric,       kDirRight, kRoomMaintenanceTunnel, kDirRight, 10,      8, 0, 8},
	{kRoomControl,           kDirDown,  kRoomAztec,             kDirDown,  10,      2, 0, 8},
	{kRoomMaintenanceTunnel, kDirLeft,  kRoomArk,               kDirLeft,   7,      7, 0, 4},
	{kRoomMaintenanceTunnel, kDirLeft,  kRoomPrehistoric,       kDirLeft,  20,      6, 5, 8},
	{kRoomArk,               kDirRight, kRoomMaintenanceTunnel, kDirRight,  0,      1, 0, 8}
};

bool Grandad2Game::enterRoom(RoomId room, int x, int y, Direction facing) {
	_state.currentRoom = room;
	_state.cursorGridX = x;
	if (y != kKeepY) {
		_state.cursorGridY = y;
		_state.wheelchairFrame = Grandad::frameFor(facing, y);
	}
	return enterCurrentRoom();
}

bool Grandad2Game::enterCurrentRoom(bool newGame) {
	if (!loadRoomAssets(_state.currentRoom)) {
		_fatalMode = true;
		_message = newGame ? "The first Grandad 2 room could not be loaded." : "A Grandad 2 room resource is missing.";
		return false;
	}

	_state.initializeRoom();
	startRoomPresentation();
	return true;
}

void Grandad2Game::dispatchExit(Direction direction) {
	_sceneDirty = true;
	const int room = _state.currentRoom;
	if (direction == kDirLeft && room == kRoomParkEntrance)
		return say(kTextStayInPark);
	if (direction == kDirUp && room == kRoomTicketOffice && !_state.inventory.contains(kItemFreePass))
		return say(kTextNoTicket);

	const bool chase = _state.roomHotspotGrid[kRoomPagoda][0][7] == 3;
	if (chase && touristEncounter(direction))
		return;

	const int row = _state.cursorGridY;
	for (uint i = 0; i < ARRAYSIZE(kExits); ++i) {
		const Exit &route = kExits[i];
		if (route.room != room || route.direction != direction || row < route.firstRow || row > route.lastRow)
			continue;

		if (!enterRoom(route.destination, route.entryX, route.entryY, route.facing) || !chase)
			return;
		if (room == kRoomPagoda && direction == kDirDown)
			say(kTextCameraTheft);
		else if (room == kRoomParkEntrance || room == kRoomPark || room == kRoomFlowerBeds)
			say(kTextPursuit);
		return;
	}
}

bool Grandad2Game::touristEncounter(Direction direction) {
	const int room = _state.currentRoom;
	// Only the top row shakes off the tourist, though both rows lead to the Ladies.
	if (room == kRoomRoadworks && direction == kDirLeft && _state.cursorGridY == 0) {
		_state.score += 10;
		_state.fillRoomRect(kRoomPagoda, 0, 7, 4, 8, 1);
		if (enterRoom(kRoomLadies, 20, 5, kDirLeft))
			say(kTextEvadeTourist);
		return true;
	}
	if (room == kRoomPark && direction == kDirDown) {
		if (enterRoom(kRoomPark, 5, 0, kDirRight))
			say(kTextPursuit);
		return true;
	}

	if (direction == kDirRight && room == kRoomPagoda)
		loseCamera(kTextArrested);
	else if (direction == kDirRight && room == kRoomRoadworks)
		loseCamera(kTextCaught);
	else if ((direction == kDirLeft && (room == kRoomGents || room == kRoomFlowerBeds ||
	                                  room == kRoomPark || room == kRoomRoadworks)) ||
	         (direction == kDirUp && room == kRoomParkEntrance))
		loseCamera(kTextMeetPolice);
	else
		return false;

	return true;
}

} // namespace Grandad2

} // namespace Stos
