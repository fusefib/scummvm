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

#include "stos/grandad2/state.h"

#include "common/algorithm.h"
#include "common/serializer.h"
#include "common/util.h"

namespace Stos {

namespace Grandad2 {

State::State() {
	reset();
}

void State::reset() {
	memset(this, 0, sizeof(*this));
	currentRoom = kRoomFlowerBeds;
	cursorGridX = 3;
	cursorGridY = 6;
	wheelchairFrame = 25;
	cameraExposures = 20;
}

bool State::isValid() const {
	if (currentRoom < 0 || currentRoom >= kRoomCount ||
	    cursorGridX < 0 || cursorGridX >= kGridWidth || cursorGridY < 0 || cursorGridY >= kGridHeight ||
	    wheelchairFrame < 1 || wheelchairFrame > 36 ||
	    targetCode < 0 || targetCode > 255 || selectedItem < 0 || selectedItem >= kItemCount)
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
	if (actionSlot < 0 || actionSlot >= kActionCount || choiceIndex < 0 || choiceIndex >= Grandad::Inventory::kSlots ||
	    cameraExposures < 0 || cameraExposures > 20 || engineOn < 0 || engineOn > 1)
		return false;
	return true;
}

void State::syncState(Common::Serializer &s) {
	// Grids retain the on-disk [room][x][y] byte order.
	s.syncBytes(&currentHotspotGrid[0][0], sizeof(currentHotspotGrid));
	s.syncBytes(currentRoomItems, sizeof(currentRoomItems));
	s.syncBytes(inventory.slots, sizeof(inventory.slots));
	s.syncBytes(roomInitialized, sizeof(roomInitialized));
	s.syncBytes(&roomHotspotGrid[0][0][0], sizeof(roomHotspotGrid));
	s.syncBytes(&roomItems[0][0], sizeof(roomItems));
	s.syncAsSint32LE(currentRoom);
	s.syncAsSint32LE(cursorGridX);
	s.syncAsSint32LE(cursorGridY);
	s.syncAsSint32LE(wheelchairFrame);
	s.syncAsSint32LE(targetCode);
	s.syncAsSint32LE(actionSlot);
	s.syncAsSint32LE(selectedItem);
	s.syncAsSint32LE(choiceIndex);
	s.syncAsSint32LE(score);
	s.syncAsSint32LE(cameraExposures);
	s.syncAsSint32LE(engineOn);
}

void State::copyPersistentRoomToCurrent() {
	if (currentRoom < 0 || currentRoom >= kRoomCount)
		return;
	memcpy(currentHotspotGrid, roomHotspotGrid[currentRoom], sizeof(currentHotspotGrid));
	memcpy(currentRoomItems, roomItems[currentRoom], sizeof(currentRoomItems));
}

byte State::hotspotAt(int x, int y) const {
	if (x < 0 || x >= kGridWidth || y < 0 || y >= kGridHeight)
		return 0;
	return currentHotspotGrid[x][y];
}

void State::syncTargetCode() {
	targetCode = hotspotAt(cursorGridX, cursorGridY);
}

void State::replaceHotspotCode(byte oldCode, byte newCode) {
	if (currentRoom < 0 || currentRoom >= kRoomCount)
		return;
	for (int x = 0; x < kGridWidth; ++x) {
		for (int y = 0; y < kGridHeight; ++y) {
			if (roomHotspotGrid[currentRoom][x][y] == oldCode)
				roomHotspotGrid[currentRoom][x][y] = newCode;
			if (currentHotspotGrid[x][y] == oldCode)
				currentHotspotGrid[x][y] = newCode;
		}
	}
	syncTargetCode();
}

void State::fillRoomRect(int room, int x1, int y1, int x2, int y2, byte value) {
	if (room < 0 || room >= kRoomCount)
		return;
	if (x1 > x2)
		SWAP(x1, x2);
	if (y1 > y2)
		SWAP(y1, y2);

	for (int x = MAX(x1, 0); x <= x2 && x < kGridWidth; ++x) {
		for (int y = MAX(y1, 0); y <= y2 && y < kGridHeight; ++y) {
			roomHotspotGrid[room][x][y] = value;
			if (currentRoom == room)
				currentHotspotGrid[x][y] = value;
		}
	}
	if (currentRoom == room)
		syncTargetCode();
}

int State::sortedRoomItems(byte *items) const {
	if (!items || currentRoom < 0 || currentRoom >= kRoomCount)
		return 0;
	int count = 0;
	for (int i = 0; i < kRoomItemSlots; ++i) {
		const byte item = roomItems[currentRoom][i];
		if (item)
			items[count++] = item;
	}
	Common::sort(items, items + count);
	return count;
}

bool State::hasRoomItem(byte item) const {
	return item && memchr(roomItems[currentRoom], item, kRoomItemSlots);
}

void State::addRoomItem(byte item) {
	if (!item || hasRoomItem(item))
		return;

	byte *items = roomItems[currentRoom];
	for (int i = 0; i < kRoomItemSlots; ++i) {
		if (!items[i]) {
			items[i] = item;
			break;
		}
	}
	memcpy(currentRoomItems, items, sizeof(currentRoomItems));
}

void State::removeRoomItem(byte item) {
	if (!hasRoomItem(item))
		return;

	byte *items = roomItems[currentRoom];
	for (int i = 0; i < kRoomItemSlots; ++i) {
		if (items[i] == item)
			items[i] = 0;
	}
	memcpy(currentRoomItems, items, sizeof(currentRoomItems));
}

} // namespace Grandad2

} // namespace Stos
