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

#include "stos/grandad1/state.h"

#include "common/algorithm.h"
#include "common/serializer.h"
#include "common/util.h"

namespace Stos {

namespace Grandad1 {

State::State() {
	reset();
}

void State::reset() {
	memset(this, 0, sizeof(*this));

	currentRoom = kRoomEntranceHall;
	cursorGridX = 4;
	cursorGridY = 6;
	wheelchairFrame = 25;
	verbIndex = 0;
	mazeX = 0;
	mazeY = 3;
	wheelchairBatteryCharge = 2800;
}

void State::powerLift() {
	for (int x = 17; x <= 20; ++x)
		roomHotspotGrid[kRoomLiftHall][x][2] = 1;
	roomHotspotGrid[kRoomLiftHall][20][1] = kExitUp;
}

void State::copyPersistentRoomToCurrent() {
	if (currentRoom < 0 || currentRoom >= kRoomCount)
		return;
	memcpy(currentHotspotGrid, roomHotspotGrid[currentRoom], sizeof(currentHotspotGrid));
}

byte State::hotspotAt(int x, int y) const {
	if (!isGridCell(x, y))
		return 0;
	return currentHotspotGrid[x][y];
}

void State::syncTargetCode() {
	targetCode = hotspotAt(cursorGridX, cursorGridY);
}

void State::setPersistentHotspot(int room, int x, int y, byte code) {
	if (room < 0 || room >= kRoomCount || !isGridCell(x, y))
		return;
	roomHotspotGrid[room][x][y] = code;
	if (room == currentRoom)
		currentHotspotGrid[x][y] = code;
	if (room == currentRoom && x == cursorGridX && y == cursorGridY)
		targetCode = code;
}

void State::replaceHotspotCode(byte oldCode, byte newCode) {
	if (currentRoom < 0 || currentRoom >= kRoomCount)
		return;

	replacementFrom = oldCode;
	replacementTo = newCode;
	for (int x = 0; x < kGridWidth; ++x) {
		for (int y = 0; y < kGridHeight; ++y) {
			if (currentHotspotGrid[x][y] == oldCode)
				currentHotspotGrid[x][y] = newCode;
			if (roomHotspotGrid[currentRoom][x][y] == oldCode)
				roomHotspotGrid[currentRoom][x][y] = newCode;
		}
	}
	syncTargetCode();
}

bool State::hasRoomItem(byte item) const {
	const RoomItems &items = roomItems[currentRoom];
	return item && Common::find(items, ARRAYEND(items), item) != ARRAYEND(items);
}

void State::addRoomItem(byte item) {
	if (!item || hasRoomItem(item))
		return;

	RoomItems &items = roomItems[currentRoom];
	byte *slot = Common::find(items, ARRAYEND(items), kItemNone);
	if (slot != ARRAYEND(items))
		*slot = item;
}

void State::removeRoomItem(byte item) {
	RoomItems &items = roomItems[currentRoom];
	byte *slot = Common::find(items, ARRAYEND(items), item);
	if (slot != ARRAYEND(items))
		*slot = kItemNone;
}

bool State::isValid() const {
	if (currentRoom < 0 || currentRoom >= kRoomCount ||
	    !isGridCell(cursorGridX, cursorGridY) ||
	    wheelchairFrame < 1 || wheelchairFrame > 36 ||
	    targetCode < 0 || targetCode > 255 || retainLucyPicture > 1 ||
	    selectedItem < 0 || selectedItem >= kItemCount)
		return false;
	for (uint i = 0; i < ARRAYSIZE(inventory.slots); ++i)
		if (inventory.slots[i] >= kItemCount)
			return false;
	for (uint i = 0; i < ARRAYSIZE(currentRoomItems); ++i)
		if (currentRoomItems[i] >= kItemCount)
			return false;
	for (uint room = 0; room < kRoomCount; ++room) {
		if (roomInitialized[room] > 1)
			return false;
		for (uint i = 0; i < ARRAYSIZE(roomItems[room]); ++i)
			if (roomItems[room][i] >= kItemCount)
				return false;
	}
	if (verbIndex < 0 || verbIndex > kVerbLoadGame ||
	    selectionIndex < 0 || selectionIndex >= ARRAYSIZE(inventory.slots) ||
	    !isMazeCell(mazeX, mazeY) ||
	    darkRoomLightOn < 0 || darkRoomLightOn > 1 || litMazeVisits < 0 ||
	    litMazeVisits > 0x7ffffffe || lucyFavourUnlocked < 0 || lucyFavourUnlocked > 1)
		return false;
	return true;
}

void State::syncState(Common::Serializer &s) {
	s.syncBytes(&currentHotspotGrid[0][0], sizeof(currentHotspotGrid));
	s.syncBytes(currentRoomItems, sizeof(currentRoomItems));
	s.syncBytes(inventory.slots, sizeof(inventory.slots));
	s.syncBytes(roomInitialized, sizeof(roomInitialized));
	s.syncBytes(&roomHotspotGrid[0][0][0], sizeof(roomHotspotGrid));
	s.syncBytes(&roomItems[0][0], sizeof(roomItems));
	s.syncBytes(&darkMazeCells[0][0], sizeof(darkMazeCells));

	s.syncAsSint32LE(currentRoom);
	s.syncAsSint32LE(cursorGridX);
	s.syncAsSint32LE(cursorGridY);
	s.syncAsSint32LE(wheelchairFrame);
	// The four-byte target slot also stores the last remap and Lucy's picture flag.
	s.syncAsByte(targetCode);
	s.syncAsByte(replacementFrom);
	s.syncAsByte(replacementTo);
	s.syncAsByte(retainLucyPicture);
	s.syncAsSint32LE(verbIndex);
	s.syncAsSint32LE(selectedItem);
	s.syncAsSint32LE(selectionIndex);
	s.syncAsSint32LE(bucketFillCount);
	s.syncAsSint32LE(lucyFavourUnlocked);
	s.syncAsSint32LE(darkRoomLightOn);
	s.syncAsSint32LE(litMazeVisits);
	s.syncAsSint32LE(mazeX);
	s.syncAsSint32LE(mazeY);
	s.syncAsSint32LE(score);
	s.syncAsSint32LE(wheelchairBatteryCharge);

	byte complete = gameComplete ? 1 : 0;
	byte transitioned = roomTransitioned ? 1 : 0;
	s.syncAsByte(complete);
	s.syncAsByte(transitioned);
	if (s.isLoading()) {
		gameComplete = (complete != 0);
		roomTransitioned = (transitioned != 0);
	}
}

} // namespace Grandad1

} // namespace Stos
