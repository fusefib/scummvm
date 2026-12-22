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
#include "stos/grandad2/audio_ids.h"

#include "common/util.h"

namespace Stos {

namespace Grandad2 {

// Zero ends the list because inaccessible cells have no target.
struct Description {
	RoomId room;
	byte targets[5];
	TextId text;
};

static const Description kDescriptions[] = {
	{kRoomGents, {1, 63}, kTextGents},
	{kRoomGents, {4}, kTextGraffitiSkins},
	{kRoomGents, {5}, kTextGraffitiHoliday},
	{kRoomGents, {6}, kTextGraffitiAmin},
	{kRoomGents, {7}, kTextGraffitiTip},
	{kRoomGents, {8}, kTextGraffitiGlands},
	{kRoomGents, {9}, kTextGraffitiHook},
	{kRoomGents, {10}, kTextGraffitiMonk},
	{kRoomGents, {11}, kTextGraffitiPeople},
	{kRoomGents, {12}, kTextUrinal},
	{kRoomGents, {13}, kTextMachine},
	{kRoomFlowerBeds, {1, 61, 63}, kTextNiceDay},
	{kRoomFlowerBeds, {9}, kTextFlowers},
	{kRoomFlowerBeds, {4}, kTextDrain},
	{kRoomFlowerBeds, {5}, kTextGentsSign},
	{kRoomFlowerBeds, {6}, kTextWasteBin},
	{kRoomFlowerBeds, {7}, kTextHedge},
	{kRoomPark, {1, 61, 63}, kTextPrettyPark},
	{kRoomPark, {8}, kTextCat},
	{kRoomPark, {7}, kTextCatMaggots},
	{kRoomPark, {4}, kTextUsedCondom},
	{kRoomPark, {5}, kTextRhododendron},
	{kRoomParkEntrance, {1, 60, 62, 63}, kTextParkEntrance},
	{kRoomParkEntrance, {4}, kTextTable},
	{kRoomParkEntrance, {5}, kTextPrices},
	{kRoomPagoda, {1, 61, 62, 63}, kTextPagoda},
	{kRoomPagoda, {5}, kTextTelephone},
	{kRoomPagoda, {4}, kTextEmptyBushes},
	{kRoomPagoda, {53}, kTextLockedDoor},
	{kRoomFountain, {1, 61, 63}, kTextPeaceful},
	{kRoomFountain, {4}, kTextRustyTap},
	{kRoomFountain, {7}, kTextFindTenPence},
	{kRoomFountain, {6}, kTextEmptyBushes},
	{kRoomFountain, {5}, kTextStatue},
	{kRoomFishingPond, {1, 61, 63}, kTextFishingSpot},
	{kRoomFishingPond, {4}, kTextEmptyBushes},
	{kRoomTicketOffice, {1, 60, 62, 63}, kTextFunlandEntrance},
	{kRoomTicketOffice, {4}, kTextPoster},
	{kRoomTicketOffice, {6}, kTextEmptyBushes},
	{kRoomTicketOffice, {5}, kTextRailings},
	{kRoomClearing, {1, 60, 62, 63}, kTextQuiet},
	{kRoomClearing, {6}, kTextEmptyBushes},
	{kRoomClearing, {53}, kTextClearing},
	{kRoomWoods, {1, 61}, kTextDarkWoods},
	{kRoomIceCreamVan, {1, 60, 63}, kTextIceCreamVan},
	{kRoomIceCreamVan, {6}, kTextEmptyBushes},
	{kRoomIceCreamVan, {7}, kTextBehindVan},
	{kRoomRoadworks, {1, 61, 63}, kTextRoadworks},
	{kRoomRoadworks, {7}, kTextNiceDrain},
	{kRoomRoadworks, {8}, kTextLadiesSign},
	{kRoomRoadworks, {4}, kTextMixerRunning},
	{kRoomRoadworks, {5}, kTextMixerStopped},
	{kRoomRoadworks, {9}, kTextEmptyShrubs},
	{kRoomLadies, {1, 61}, kTextLadies},
	{kRoomLadies, {5}, kTextGraffitiMother},
	{kRoomLadies, {6}, kTextGraffitiSex},
	{kRoomLadies, {7}, kTextGraffitiWish},
	{kRoomLadies, {8}, kTextGraffitiMen},
	{kRoomLadies, {9}, kTextGraffitiRoses},
	{kRoomStaircase, {1, 61, 53, 63}, kTextGoldPaint},
	{kRoomStaircase, {5}, kTextRedBlob},
	{kRoomStaircase, {6}, kTextChineseWriting},
	{kRoomStaircase, {7}, kTextLionStatue},
	{kRoomStaircase, {8}, kTextPainting},
	{kRoomStaircase, {4}, kTextBanister},
	{kRoomStaircase, {9, 10}, kTextStaircase},
	{kRoomOffice, {1, 61}, kTextOffice},
	{kRoomOffice, {4}, kTextPlasticPlant},
	{kRoomOffice, {5}, kTextCalendar},
	{kRoomOffice, {6}, kTextFilingCabinet},
	{kRoomOffice, {7}, kTextDesk},
	{kRoomOffice, {8}, kTextDrawer},
	{kRoomOffice, {9}, kTextFan},
	{kRoomFunlandGate, {1, 61, 62}, kTextOldStreet},
	{kRoomFunlandGate, {4}, kTextHouses},
	{kRoomFunlandGate, {5}, kTextMuffins},
	{kRoomFunlandGate, {6}, kTextToffee},
	{kRoomFunlandGate, {7}, kTextEntranceSign},
	{kRoomFairground, {1, 61, 63}, kTextLawn},
	{kRoomFairground, {4}, kTextNothingInBushes},
	{kRoomFairground, {5}, kTextCircusSign},
	{kRoomFairground, {7}, kTextSideShow},
	{kRoomSideShow, {1, 63}, kTextSmell},
	{kRoomSideShow, {53}, kTextCloakroomSign},
	{kRoomSideShow, {3}, kTextAttraction},
	{kRoomCloakroom, {1, 61}, kTextCloakroom},
	{kRoomCloakroom, {5}, kTextDracula},
	{kRoomCloakroom, {6}, kTextEmptyCoats},
	{kRoomCloakroom, {7}, kTextPicture},
	{kRoomCloakroom, {8}, kTextDoorLocked},
	{kRoomCloakroom, {9}, kTextLocker},
	{kRoomCloakroom, {10}, kTextEmptyLocker},
	{kRoomCircus, {1, 60, 61}, kTextNoShow},
	{kRoomCircus, {4}, kTextElephant},
	{kRoomMenagerie, {1, 62}, kTextBehindCircus},
	{kRoomMenagerie, {13}, kTextSleepingLion},
	{kRoomMenagerie, {4}, kTextOilBarrel},
	{kRoomMenagerie, {5}, kTextCaravan},
	{kRoomMenagerie, {6}, kTextCaravanLocked},
	{kRoomMenagerie, {7}, kTextBear},
	{kRoomMenagerie, {8}, kTextBearDoor},
	{kRoomMenagerie, {9}, kTextLion},
	{kRoomMenagerie, {10}, kTextLionDoor},
	{kRoomMainStreet, {1, 60, 61, 63}, kTextMainStreet},
	{kRoomMainStreet, {4}, kTextMemorabilia},
	{kRoomMainStreet, {5}, kTextClosedSign},
	{kRoomMainStreet, {6}, kTextCompass},
	{kRoomMainStreet, {7}, kTextGiftShop},
	{kRoomBarbecue, {1, 61, 62, 63}, kTextView},
	{kRoomBarbecue, {4}, kTextBush},
	{kRoomBarbecue, {5}, kTextChairs},
	{kRoomBarbecue, {6}, kTextCoals},
	{kRoomBarbecue, {7}, kTextHotCoals},
	{kRoomGiftShop, {1, 63}, kTextShop},
	{kRoomGiftShop, {4}, kTextShelves},
	{kRoomGiftShop, {5}, kTextCases},
	{kRoomGiftShop, {6}, kTextGifts},
	{kRoomForest, {1, 60, 61}, kTextForest},
	{kRoomForest, {7}, kTextFigures},
	{kRoomForest, {5}, kTextPlaque},
	{kRoomForest, {6}, kTextSpider},
	{kRoomForest, {9}, kTextBrokenGlass},
	{kRoomCaribbean, {1, 60, 61, 62, 63}, kTextCaribbean},
	{kRoomCaribbean, {6}, kTextSkeleton},
	{kRoomCaribbean, {5}, kTextTreasureChest},
	{kRoomPirates, {1, 61}, kTextPirates},
	{kRoomPirates, {5}, kTextGold},
	{kRoomPirates, {6}, kTextPirate},
	{kRoomPirates, {7}, kTextPirateCrew},
	{kRoomPirates, {8}, kTextBarmaid},
	{kRoomTank, {1, 62, 63}, kTextPaintedRoom},
	{kRoomTank, {4, 6}, kTextTank},
	{kRoomTank, {5}, kTextSkull},
	{kRoomBoiler, {1, 61}, kTextMachinery},
	{kRoomBoiler, {4}, kTextCabinet},
	{kRoomBoiler, {5}, kTextCabinetOpen},
	{kRoomBoiler, {6}, kTextBoiler},
	{kRoomAztec, {1, 5, 61, 63, 9}, kTextAztec},
	{kRoomAztec, {8, 50, 60}, kTextPatterns},
	{kRoomAztec, {6}, kTextMisplacedSkull},
	{kRoomAztec, {7}, kTextSlot},
	{kRoomAztec, {4, 14}, kTextFence},
	{kRoomFuture, {1, 60, 61, 62, 63}, kTextFuture},
	{kRoomFuture, {4}, kTextEmptyHedge},
	{kRoomSpaceship, {1, 62}, kTextSpaceship},
	{kRoomSpaceship, {4}, kTextDanger},
	{kRoomSpaceship, {5}, kTextRayGun},
	{kRoomSpaceship, {6}, kTextControls},
	{kRoomUnderwater, {1, 63}, kTextUnderwater},
	{kRoomUnderwater, {4}, kTextRobot},
	{kRoomUnderwater, {6}, kTextRobotMoved},
	{kRoomUnderwater, {7}, kTextClam},
	{kRoomUnderwater, {8}, kTextShark},
	{kRoomVolcano, {1, 60, 61, 63}, kTextVolcanic},
	{kRoomPrehistoric, {1, 61, 63}, kTextPrehistoric},
	{kRoomPrehistoric, {5}, kTextDirtyDoor},
	{kRoomPrehistoric, {6}, kTextCleanDoor},
	{kRoomControl, {1, 62}, kTextControlRoom},
	{kRoomControl, {5}, kTextComputerOff},
	{kRoomControl, {6}, kTextFiles},
	{kRoomMaintenanceTunnel, {1, 63}, kTextTunnel},
	{kRoomArk, {1, 61}, kTextArk},
};

struct RoomObject {
	RoomId room;
	ItemId item;
	TextId description;
	byte target;
	byte afterPickup;
};

static const RoomObject kObjects[] = {
	{kRoomFlowerBeds,   kItemPoundCoin,   kTextFindCoin,          8,  7},
	{kRoomPark,         kItemTrowel,      kTextFindTrowel,        6,  1},
	{kRoomParkEntrance, kItemGum,         kTextFindGum,           8,  0},
	{kRoomFountain,     kItemHandcuffs,   kTextFindCuffs,         8,  1},
	{kRoomFishingPond,  kItemLitterStick, kTextFindStick,         5,  1},
	{kRoomTicketOffice, kItemSecateurs,   kTextFindSecateurs,     7,  6},
	{kRoomWoods,        kItemLog,         kTextFindLog,           4,  1},
	{kRoomLadies,       kItemPerfume,     kTextFindPerfume,       4,  1},
	{kRoomGiftShop,     kItemGoldPlate,   kTextSkullPlate,        7,  0},
	{kRoomCloakroom,    kItemStaffBadge,  kTextFindBadge,         4,  6},
	{kRoomMenagerie,    kItemRemote,      kTextFindRemote,       11, 13},
	{kRoomPirates,      kItemGoldPlate,   kTextCompassPlate,      4,  0},
	{kRoomUnderwater,   kItemSpanner,     kTextFindSpanner,       5,  6},
	{kRoomVolcano,      kItemPumice,      kTextFindPumice,        4,  1},
	{kRoomArk,          kItemSandwiches,  kTextRevealSandwiches,  6,  1}
};

static const RoomObject *findObject(int room, int target = -1) {
	for (uint i = 0; i < ARRAYSIZE(kObjects); ++i) {
		const RoomObject &object = kObjects[i];
		if (object.room == room && (target < 0 || object.target == target))
			return &object;
	}
	return nullptr;
}

void Grandad2Game::lookOrTalk() {
	// The fisherman gives a clue in place of his usual conversation.
	if (treasureTrail())
		return;
	if (isPersonTarget(_state.targetCode))
		talk();
	else
		look();
}

void Grandad2Game::look() {
	const int room = _state.currentRoom;
	const int target = _state.targetCode;
	if (room == kRoomControl && target == 4)
		return beginTextEntry(kUserCode);

	if (room == kRoomRoadworks && target == 6) {
		_state.replaceHotspotCode(6, 1);
		_state.inventory.add(kItemSmallKey);
		_state.score += 5;
		_samples.play(kG2SfxPloing);
		return say(kTextFindSmallKey);
	}
	if (room == kRoomForest && target == 4) {
		say(kTextTakeBlowpipe);
		_state.inventory.add(kItemDart);
		_state.inventory.add(kItemBlowpipe);
		_state.replaceHotspotCode(4, 7);
		_state.score += 5;
		return;
	}
	if (room == kRoomCaribbean && target == 4) {
		say(kTextTakeKey);
		_state.inventory.add(kItemSkeletonKey);
		_state.replaceHotspotCode(4, 6);
		_state.score += 5;
		_samples.play(kG2SfxPloing);
		return;
	}

	const RoomObject *object = findObject(room, target);
	if (object) {
		_state.addRoomItem(object->item);
		return say(object->description, object->item == kItemGoldPlate ? kPlateClueMessage : kFixedRowsMessage);
	}

	for (uint i = 0; i < ARRAYSIZE(kDescriptions); ++i) {
		const Description &entry = kDescriptions[i];
		if (entry.room != room)
			continue;
		for (uint j = 0; j < ARRAYSIZE(entry.targets) && entry.targets[j]; ++j) {
			if (entry.targets[j] == target)
				return say(entry.text);
		}
	}
	say(kTextNothingHappens);
}

bool Grandad2Game::usesGetSelector() const {
	return findObject(_state.currentRoom) != nullptr;
}

void Grandad2Game::takeItem(byte replacement, int points) {
	const int item = _state.selectedItem;
	_state.replaceHotspotCode(_state.targetCode, replacement);
	_state.inventory.add(item);
	_state.removeRoomItem(item);
	_state.selectedItem = kItemNone;
	_state.score += points;
	_samples.play(kG2SfxPloing);
}

void Grandad2Game::get() {
	const int room = _state.currentRoom;
	const int item = _state.selectedItem;
	const int target = _state.targetCode;
	if (!usesGetSelector() || !_state.hasRoomItem(item))
		return say(kTextNothingToGet);

	// The mug is revealed by talking to the reader, not by LOOK.
	if (room == kRoomParkEntrance && item == kItemMug && target == 2) {
		if (_animation.phase >= 10)
			return say(kTextThief);
		return takeItem(3);
	}

	const RoomObject *object = findObject(room, target);
	if (!object || object->item != item)
		return say(kTextMoveCloser);
	if (item == kItemGum)
		return say(kTextGumWet);
	if (item == kItemGoldPlate)
		return say(room == kRoomGiftShop ? kTextPlateOnTable : kTextPlateOnDisplay);
	if (item == kItemSandwiches)
		return takeSandwiches(object->afterPickup);
	takeItem(object->afterPickup);
}

} // namespace Grandad2

} // namespace Stos
