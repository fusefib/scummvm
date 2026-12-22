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

#ifndef STOS_GRANDAD1_DATA_H
#define STOS_GRANDAD1_DATA_H

#include "stos/shared/grandad/input.h"

namespace Stos {

namespace Grandad1 {

using Grandad::Direction;
using Grandad::kDirDown;
using Grandad::kDirUp;
using Grandad::kDirLeft;
using Grandad::kDirRight;

enum Verb {
	kVerbLook = 0,
	kVerbGet = 1,
	kVerbUse = 2,
	kVerbInventory = 3,
	kVerbSaveGame = 4,
	kVerbLoadGame = 5
};

static const int kGridWidth = 21;
static const int kGridHeight = 9;
static const int kMazeWidth = 13;
static const int kMazeHeight = 10;

inline bool isGridCell(int x, int y) {
	return x >= 0 && x < kGridWidth && y >= 0 && y < kGridHeight;
}

inline bool isMazeCell(int x, int y) {
	return x >= 0 && x < kMazeWidth && y >= 0 && y < kMazeHeight;
}

// Room and item numbers are part of the save format.
enum RoomId {
	kRoomFrontGarden = 0,
	kRoomEntranceHall = 1,
	kRoomFuseCupboard = 2,
	kRoomMainHall = 3,
	kRoomLiftHall = 4,
	kRoomKitchen = 5,
	kRoomLarder = 6,
	kRoomLounge = 7,
	kRoomConservatory = 8,
	kRoomBackGarden = 9,
	kRoomShed = 10,
	kRoomMaze = 11,
	kRoomCellar = 12,
	kRoomLanding = 13,
	kRoomGalleryWest = 14,
	kRoomGalleryMiddle = 15,
	kRoomGalleryEast = 16,
	kRoomPlantHall = 17,
	kRoomPanelledHall = 18,
	kRoomBedroom = 19,
	kRoomBedroomCupboard = 20,
	kRoomShower = 21,
	kRoomSpareBedroom = 22,
	kRoomToilet = 23,
	kRoomSwitchCupboard = 24,
	kRoomSecretRoom = 25,
	kRoomCount
};

enum TreasureHotspot {
	kBeadleBook = 3,
	kTornCover = 15,
	kMiddleBasket = 4,
	kBasketNote = 5,
	kDrainpipe = 9,
	kDrainpipeNote = 10,
	kDaffodils = 7,
	kDaffodilNote = 10,
	kPainting = 2,
	kPaintingNote = 3,
	kRubberPlant = 2
};

enum ItemId {
	kItemNone = 0,
	kItemDustyKey = 1,
	kItemShinyKey = 2,
	kItemTennisBall = 3,
	kItemTrowel = 4,
	kItemTwistedWire = 5,
	kItemSpareFuse = 6,
	kItemBrokenFuse = 7,
	kItemPliers = 8,
	kItemTarnishedKey = 9,
	kItemBucket = 10,
	kItemFullBucket = 11,
	kItemButter = 12,
	kItemUnderpants = 13,
	kItemSmallKey = 14,
	kItemRustyKey = 15,
	kItemHairpin = 16,
	kItemLargeKey = 17,
	kItemLighter = 18,
	kItemDirtyKey = 19,
	kItemTorch = 20,
	kItemHandDrill = 21,
	kItemKnife = 22,
	kItemOldKey = 23,
	kItemCrustyTissue = 24,
	kItemMagazines = 25,
	kItemGreyKey = 26,
	kItemGlasses = 27,
	kItemBlackKey = 28,
	kItemSoap = 29,
	kItemFluffyTowel = 30,
	kItemScrewdriver = 31,
	kItemYellowKey = 32,
	kItemDullKey = 33,
	kItemBattery = 34,
	kItemStickyTape = 35,
	kItemWhiteKey = 36,
	kItemPlugSpanner = 37,
	kItemHoleyVest = 38,
	kItemGoldKey = 39,
	kItemCount
};

inline int spriteScreenX(int x, int y) {
	return 90 - y * 10 + x * (y + 4);
}

inline int spriteScreenY(int y) {
	return y * 3 + 76;
}

enum ExitCode {
	kExitUp = 60,
	kExitRight = 61,
	kExitDown = 62,
	kExitLeft = 63,
	kExitToLiftHall = 64
};

extern const byte kRoomHotspots[kRoomCount][kGridHeight][kGridWidth];

} // namespace Grandad1

} // namespace Stos

#endif // STOS_GRANDAD1_DATA_H
