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

#ifndef STOS_GRANDAD1_STATE_H
#define STOS_GRANDAD1_STATE_H

#include "common/algorithm.h"
#include "stos/grandad1/data.h"

namespace Common {

class Serializer;

} // namespace Common

namespace Stos {

namespace Grandad1 {

struct Inventory {
	enum { kSlots = 21 };
	byte slots[kSlots];

	bool contains(byte item) const {
		return item && Common::find(slots, slots + kSlots, item) != slots + kSlots;
	}

	void sort() {
		Common::sort(slots, slots + kSlots);
	}

	void add(byte item) {
		if (!item || contains(item))
			return;
		slots[0] = item;
		sort();
	}

	void remove(byte item) {
		byte *slot = Common::find(slots, slots + kSlots, item);
		if (slot == slots + kSlots)
			return;
		*slot = 0;
		sort();
	}
};

struct State {
	typedef byte RoomItems[6];

	byte currentHotspotGrid[kGridWidth][kGridHeight];
	RoomItems currentRoomItems;
	Inventory inventory;
	byte roomInitialized[kRoomCount];
	byte roomHotspotGrid[kRoomCount][kGridWidth][kGridHeight];
	RoomItems roomItems[kRoomCount];
	byte darkMazeCells[kMazeWidth][kMazeHeight];

	int32 currentRoom;
	int32 cursorGridX;
	int32 cursorGridY;
	int32 wheelchairFrame;
	int32 targetCode;
	byte replacementFrom;
	byte replacementTo;
	byte retainLucyPicture;
	int32 verbIndex;
	int32 selectedItem;
	int32 selectionIndex;

	int32 bucketFillCount;
	int32 lucyFavourUnlocked;
	int32 darkRoomLightOn;
	int32 litMazeVisits;
	int32 mazeX;
	int32 mazeY;
	int32 score;
	int32 wheelchairBatteryCharge;

	bool gameComplete;
	bool roomTransitioned;

	State();
	void reset();
	void syncState(Common::Serializer &s);
	bool isValid() const;

	void powerLift();
	bool secretPassageOpen() const { return roomHotspotGrid[kRoomPanelledHall][0][2] == kExitLeft; }
	void copyPersistentRoomToCurrent();
	void syncTargetCode();
	byte hotspotAt(int x, int y) const;
	void setPersistentHotspot(int room, int x, int y, byte code);
	void replaceHotspotCode(byte oldCode, byte newCode);

	bool hasRoomItem(byte item) const;
	void addRoomItem(byte item);
	void removeRoomItem(byte item);
};

} // namespace Grandad1

} // namespace Stos

#endif // STOS_GRANDAD1_STATE_H
