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

#ifndef STOS_GRANDAD2_DATA_H
#define STOS_GRANDAD2_DATA_H

#include "common/scummsys.h"

namespace Stos {

namespace Grandad2 {

enum ActionSlot {
	kLookOrTalk,
	kGet,
	kUseOrGive,
	kInventorySlot,
	kSave,
	kLoad,
	kEngine,
	kActionCount
};

// These indices are also used in save data and the original room grids.
enum RoomId {
	kRoomGents = 0,
	kRoomFlowerBeds = 1,
	kRoomPark = 2,
	kRoomParkEntrance = 3,
	kRoomPagoda = 4,
	kRoomFountain = 5,
	kRoomFishingPond = 6,
	kRoomTicketOffice = 7,
	kRoomClearing = 8,
	kRoomWoods = 9,
	kRoomIceCreamVan = 10,
	kRoomRoadworks = 11,
	kRoomLadies = 12,
	kRoomStaircase = 13,
	kRoomOffice = 14,
	kRoomFunlandGate = 15,
	kRoomFairground = 16,
	kRoomSideShow = 17,
	kRoomCloakroom = 18,
	kRoomCircus = 19,
	kRoomMenagerie = 20,
	kRoomMainStreet = 21,
	kRoomBarbecue = 22,
	kRoomGiftShop = 23,
	kRoomForest = 24,
	kRoomCaribbean = 25,
	kRoomPirates = 26,
	kRoomTank = 27,
	kRoomBoiler = 28,
	kRoomAztec = 29,
	kRoomFuture = 30,
	kRoomSpaceship = 31,
	kRoomUnderwater = 32,
	kRoomVolcano = 33,
	kRoomPrehistoric = 34,
	kRoomControl = 35,
	kRoomMaintenanceTunnel = 36,
	kRoomArk = 37,
	kRoomCount
};

enum ItemId {
	kItemNone = 0,
	kItemPoundCoin = 1,
	kItemTrowel = 2,
	kItemMug = 3,
	kItemBeer = 4,
	kItemOrb = 5,
	kItemLitterStick = 6,
	kItemStickyStick = 7,
	kItemTenPence = 8,
	kItemCamera = 9,
	kItemPhotos = 10,
	kItemIceCream = 11,
	kItemPagodaKey = 12,
	kItemMaggots = 13,
	kItemSmallKey = 14,
	kItemFreePass = 15,
	kItemMagazine = 16,
	kItemPerfume = 17,
	kItemHandcuffs = 18,
	kItemSecateurs = 19,
	kItemRemote = 20,
	kItemSilverKey = 21,
	kItemRayGun = 22,
	kItemSmartCard = 23,
	kItemSpanner = 24,
	kItemSkeletonKey = 25,
	kItemMedallion = 26,
	kItemTopHat = 27,
	kItemStaffBadge = 28,
	kItemSteak = 29,
	kItemCloakroomKey = 30,
	kItemCookedSteak = 31,
	kItemPumice = 32,
	kItemThinKey = 33,
	kItemSpider = 34,
	kItemDart = 35,
	kItemPoisonedDart = 36,
	kItemBlowpipe = 37,
	kItemHammer = 38,
	kItemSandwiches = 39,
	kItemLog = 40,
	kItemOilyLog = 41,
	kItemGoldPlate = 42,
	kItemGum = 43,
	kItemGoldKey = 44,
	kItemCount
};

} // namespace Grandad2

} // namespace Stos

#endif // STOS_GRANDAD2_DATA_H
