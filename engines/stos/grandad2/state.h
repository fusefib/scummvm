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

#ifndef STOS_GRANDAD2_STATE_H
#define STOS_GRANDAD2_STATE_H

#include "stos/shared/grandad/inventory.h"
#include "stos/grandad2/data.h"

namespace Common {

class Serializer;

} // namespace Common

namespace Stos {

namespace Grandad2 {

struct State {
	static const int kRoomCount = Grandad2::kRoomCount;
	static const int kGridWidth = 21;
	static const int kGridHeight = 9;
	static const int kRoomItemSlots = 6;

	byte currentHotspotGrid[kGridWidth][kGridHeight];
	byte currentRoomItems[kRoomItemSlots];
	Grandad::Inventory inventory;
	byte roomInitialized[kRoomCount];
	byte roomHotspotGrid[kRoomCount][kGridWidth][kGridHeight];
	byte roomItems[kRoomCount][kRoomItemSlots];

	int32 currentRoom;
	int32 cursorGridX;
	int32 cursorGridY;
	int32 wheelchairFrame;
	int32 targetCode;
	int32 actionSlot;
	int32 selectedItem;
	int32 choiceIndex;
	int32 score;
	int32 cameraExposures;
	int32 engineOn;

	State();
	void reset();
	void initializeRoom();
	void syncState(Common::Serializer &s);
	bool isValid() const;
	void copyPersistentRoomToCurrent();
	void syncTargetCode();
	byte hotspotAt(int x, int y) const;
	void replaceHotspotCode(byte oldCode, byte newCode);
	void fillRoomRect(int room, int x1, int y1, int x2, int y2, byte value);
	// Write the sorted discoveries into a kRoomItemSlots buffer.
	int sortedRoomItems(byte *items) const;
	bool hasRoomItem(byte item) const;
	void addRoomItem(byte item);
	void removeRoomItem(byte item);
};

} // namespace Grandad2

} // namespace Stos

#endif // STOS_GRANDAD2_STATE_H
