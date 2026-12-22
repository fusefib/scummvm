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

// First match wins. Target zero and empty item lists are wildcards.
struct UseReply {
	RoomId room;
	byte target;
	ItemId items[5];
	TextId reply;
};

static const UseReply kUseReplies[] = {
	{kRoomGents, 13, {kItemPoundCoin, kItemTenPence}, kTextBrokenMachine},
	{kRoomGents, 13, {kItemTrowel}, kTextMachineTrowel},
	{kRoomGents, 13, {kItemLitterStick, kItemStickyStick}, kTextMachineStick},
	{kRoomGents, 13, {kItemPagodaKey, kItemSmallKey}, kTextMachineKey},
	{kRoomFlowerBeds, 6, {kItemPoundCoin, kItemTenPence}, kTextThrowMoney},
	{kRoomFlowerBeds, 9, {kItemTrowel}, kTextPassTime},
	{kRoomFlowerBeds, 9, {kItemLitterStick, kItemStickyStick}, kTextFlowerPower},
	{kRoomFlowerBeds, 4, {kItemLitterStick, kItemStickyStick}, kTextStickDrain},
	{kRoomFlowerBeds, 4, {kItemTrowel}, kTextTrowelDrain},
	{kRoomFlowerBeds, 6, {kItemNone}, kTextWaste},
	{kRoomPark, 8, {kItemLitterStick, kItemStickyStick}, kTextSkewerCat},
	{kRoomPark, 7, {kItemLitterStick, kItemStickyStick}, kTextSkewerCat},
	{kRoomPark, 4, {kItemTrowel}, kTextRefuseTouch},
	{kRoomPark, 4, {kItemMug}, kTextRefuseCarry},
	{kRoomPark, 4, {kItemLitterStick, kItemStickyStick}, kTextCarry},
	{kRoomParkEntrance, 8, {kItemTrowel, kItemMug}, kTextReachGum},
	{kRoomParkEntrance, 8, {kItemGum}, kTextGumWet},
	{kRoomPagoda, 53, {kItemTrowel}, kTextWrongDoorKey},
	{kRoomPagoda, 53, {kItemLitterStick, kItemStickyStick}, kTextWrongLock},
	{kRoomPagoda, 53, {kItemOrb}, kTextOrbDoor},
	{kRoomPagoda, 53, {kItemSmallKey}, kTextKeyDoesNotFit},
	{kRoomPagoda, 5, {kItemPoundCoin, kItemTenPence}, kTextPhoneCoin},
	{kRoomPagoda, 5, {kItemPagodaKey, kItemSmallKey}, kTextPhoneKey},
	{kRoomFountain, 4, {kItemNone}, kTextTap},
	{kRoomFountain, 5, {kItemPoundCoin, kItemTenPence}, kTextWishingWell},
	{kRoomFountain, 5, {kItemMug, kItemMaggots}, kTextEmptyPond},
	{kRoomFountain, 5, {kItemLitterStick, kItemStickyStick}, kTextStickWater},
	{kRoomFountain, 7, {kItemTrowel, kItemMug, kItemMaggots, kItemHandcuffs}, kTextCoinOutOfReach},
	{kRoomFountain, 7, {kItemLitterStick}, kTextNudgeCoin},
	{kRoomRoadworks, 4, {kItemTrowel, kItemOrb, kItemLitterStick, kItemStickyStick}, kTextMixerCogs},
	{kRoomOffice, 6, {kItemSmallKey}, kTextKeyDoesNotFit},
	{kRoomOffice, 4, {kItemTrowel, kItemStickyStick}, kTextPoke},
	{kRoomOffice, 8, {kItemTrowel, kItemStickyStick, kItemSecateurs}, kTextPickLock},
	{kRoomOffice, 6, {kItemTrowel, kItemStickyStick, kItemSecateurs}, kTextPickLock},
	{kRoomSideShow, 53, {kItemSilverKey, kItemSkeletonKey, kItemThinKey}, kTextKeyDoesNotFit},
	{kRoomCircus, 4, {kItemSteak, kItemCookedSteak}, kTextElephantSteak},
	{kRoomCircus, 4, {kItemSpider}, kTextElephantSpider},
	{kRoomCircus, 4, {kItemDart, kItemPoisonedDart}, kTextPrickElephant},
	{kRoomCircus, 4, {kItemBlowpipe}, kTextShootElephant},
	{kRoomCircus, 4, {kItemHammer}, kTextHitElephant},
	{kRoomCircus, 4, {kItemLog, kItemOilyLog}, kTextElephantWood},
	{kRoomMainStreet, 4, {kItemHammer}, kTextBashRolf},
	{kRoomMainStreet, 5, {kItemHammer, kItemSpanner, kItemBlowpipe}, kTextForceEntry},
	{kRoomBarbecue, 6, {kItemLog}, kTextDryLog},
	{kRoomBarbecue, 6, {kItemSteak}, kTextNotHot},
	{kRoomBarbecue, 7, {kItemCookedSteak}, kTextCooked},
	{kRoomBarbecue, 6, {kItemSpider}, kTextCookSpider},
	{kRoomBarbecue, 7, {kItemSpider}, kTextCookSpider},
	{kRoomForest, 5, {kItemHammer}, kTextBreakGlass},
	{kRoomForest, 5, {kItemSpanner, kItemPumice, kItemLog, kItemOilyLog, kItemTrowel}, kTextStronger},
	{kRoomForest, 6, {kItemSpanner, kItemPumice, kItemLog, kItemOilyLog, kItemTrowel}, kTextStronger},
	{kRoomCaribbean, 5, {kItemSilverKey, kItemSkeletonKey, kItemCloakroomKey, kItemThinKey}, kTextWrongKey},
	{kRoomCaribbean, 5, {kItemHammer}, kTextBreakLock},
	{kRoomCaribbean, 5, {kItemNone}, kTextWrongPick},
	{kRoomPirates, 4, {kItemNone}, kTextPlateOnDisplay},
	{kRoomPirates, 8, {kItemNone}, kTextBarmaidAlone},
	{kRoomPirates, 6, {kItemNone}, kTextPiratesAlone},
	{kRoomPirates, 7, {kItemNone}, kTextPiratesAlone},
	{kRoomPirates, 5, {kItemNone}, kTextGluedGold},
	{kRoomTank, 4, {kItemHammer}, kTextClang},
	{kRoomTank, 6, {kItemHammer}, kTextClang},
	{kRoomTank, 6, {kItemSpanner}, kTextNoTankBolts},
	{kRoomTank, 5, {kItemTopHat}, kTextHatSkull},
	{kRoomTank, 0, {kItemTrowel}, kTextDigHole},
	{kRoomBoiler, 4, {kItemSilverKey, kItemCloakroomKey, kItemThinKey}, kTextWrongCabinetKey},
	{kRoomBoiler, 4, {kItemSpanner}, kTextLockedShut},
	{kRoomBoiler, 4, {kItemNone}, kTextWrongUnlockTool},
	{kRoomAztec, 1, {kItemTrowel}, kTextDigHole},
	{kRoomAztec, 5, {kItemTrowel}, kTextDigTiles},
	{kRoomAztec, 7, {kItemFreePass}, kTextPassSlot},
	{kRoomAztec, 7, {kItemNone}, kTextForceSlot},
	{kRoomSpaceship, 0, {kItemSpanner}, kTextNoBolts},
	{kRoomSpaceship, 0, {kItemHammer}, kTextHitSpaceship},
	{kRoomUnderwater, 0, {kItemRemote}, kTextMoveRobot},
	{kRoomUnderwater, 4, {kItemTrowel, kItemStickyStick, kItemBlowpipe, kItemLog}, kTextRobotHigh},
	{kRoomUnderwater, 7, {kItemTrowel, kItemStickyStick, kItemSecateurs, kItemSpanner, kItemBlowpipe}, kTextLeverClam},
	{kRoomUnderwater, 7, {kItemHammer}, kTextHitClam},
	{kRoomUnderwater, 8, {kItemTrowel, kItemStickyStick, kItemBlowpipe, kItemLog}, kTextSharkHigh},
	{kRoomPrehistoric, 5, {kItemTrowel}, kTextScrapeGrime},
	{kRoomPrehistoric, 5, {kItemSilverKey, kItemSkeletonKey, kItemCloakroomKey, kItemThinKey}, kTextNoLock},
	{kRoomPrehistoric, 6, {kItemSilverKey, kItemSkeletonKey, kItemCloakroomKey, kItemThinKey}, kTextNoLock},
	{kRoomPrehistoric, 5, {kItemHammer}, kTextHitDoor},
	{kRoomPrehistoric, 6, {kItemHammer}, kTextHitDoor},
	{kRoomControl, 4, {kItemSpanner}, kTextWrongSize},
	{kRoomControl, 5, {kItemSpanner}, kTextWrongSize},
	{kRoomControl, 4, {kItemHammer}, kTextDelicateComputer},
	{kRoomControl, 5, {kItemHammer}, kTextDelicateComputer},
};

static TextId useReply(int room, int target, int item) {
	for (uint i = 0; i < ARRAYSIZE(kUseReplies); ++i) {
		const UseReply &entry = kUseReplies[i];
		if (entry.room != room || (entry.target && entry.target != target))
			continue;
		if (entry.items[0] == kItemNone)
			return entry.reply;
		for (uint j = 0; j < ARRAYSIZE(entry.items) && entry.items[j]; ++j) {
			if (entry.items[j] == item)
				return entry.reply;
		}
	}
	return kTextNothingHappens;
}

void Grandad2Game::takePhoto() {
	if (!_state.cameraExposures && !isPersonTarget(_state.targetCode))
		return say(kTextNoExposures);

	// The last exposure is reserved for the couple.
	if (_state.currentRoom == kRoomWoods) {
		_state.cameraExposures = 0;
		_state.score += 10;
		_samples.play(kG2SfxCamera);
		return say(kTextPhotographCouple);
	}
	if (_state.cameraExposures == 1)
		return say(kTextLastExposure);

	--_state.cameraExposures;
	_samples.play(kG2SfxCamera);
	say(kTextPhotograph);
}

void Grandad2Game::useOrGive() {
	const int item = _state.selectedItem;
	const int room = _state.currentRoom;
	const int target = _state.targetCode;

	if (item == kItemCamera) {
		// Standing beside the couple offers them the camera instead.
		if (room == kRoomWoods && target == 2)
			return give();
		if (room == kRoomWoods || !isPersonTarget(target))
			return takePhoto();
	}

	const bool underwaterRemote = item == kItemRemote && room == kRoomUnderwater;
	if (underwaterRemote && _state.roomHotspotGrid[kRoomUnderwater][14][4] == 4) {
		say(kTextRemoteRobot);
		_state.replaceHotspotCode(4, 5);
		_state.score += 10;
		return;
	}

	if (target == 1) {
		if (item == kItemRemote && room != kRoomUnderwater)
			return say(kTextRemoteIdle);
		if (item == kItemRayGun && room != kRoomGiftShop)
			return say(kTextGunIdle);
		if (item == kItemDart || item == kItemPoisonedDart || item == kItemBlowpipe)
			return say(kTextRecoverDart);
		if (item == kItemTrowel && room != kRoomTank && room != kRoomAztec)
			return say(kTextHardGround);
	}

	// Distance depends on the persistent grid, which may differ from the visible target.
	if (item != kItemNone && item != kItemTrowel && !underwaterRemote &&
	    _state.roomHotspotGrid[room][_state.cursorGridX][_state.cursorGridY] == 1) {
		say(kTextUseCloser, kExplicitRowsMessage);
		_message += _text.itemName(item);
		_message += _text[kTextUseOn];
		return;
	}

	if (isPersonTarget(target))
		give();
	else
		use();
}

void Grandad2Game::collectGum() {
	_state.replaceHotspotCode(8, 1);
	_state.inventory.remove(kItemLitterStick);
	_state.inventory.add(kItemStickyStick);
	_state.selectedItem = kItemNone;
	_state.removeRoomItem(kItemGum);
	_state.score += 10;
	_samples.play(kG2SfxPloing);
	say(kTextStickyStick);
}

void Grandad2Game::unlockDoor() {
	_state.replaceHotspotCode(53, 63);
	_state.inventory.remove(_state.selectedItem);
	_state.score += 10;
	_samples.play(kG2SfxSqueakDoor);
	say(kTextUnlockDoor);
}

void Grandad2Game::shootLion() {
	const int item = _state.selectedItem;
	if (!_state.inventory.contains(kItemPoisonedDart))
		return say(item == kItemPoisonedDart ? kTextNothingHappens : kTextShootLion);
	if (item == kItemDart || !_state.inventory.contains(kItemBlowpipe))
		return say(kTextNothingHappens);

	say(kTextPoisonLion);
	_state.inventory.remove(kItemPoisonedDart);
	_state.inventory.remove(kItemBlowpipe);
	_state.replaceHotspotCode(12, 13);
	_state.score += 10;
}

void Grandad2Game::openLionCage() {
	const byte lion = _state.roomHotspotGrid[kRoomMenagerie][17][8];
	if (lion == 12) {
		captureSceneBackdrop();
		return rewindTo(kTextLionAttack, kRoomMenagerie, 10, 6, Grandad::kDirRight);
	}
	if (lion != 13)
		return say(kTextNothingHappens);

	say(kTextOpenCage);
	_state.inventory.remove(kItemSilverKey);
	_state.fillRoomRect(kRoomMenagerie, 13, 8, 13, 8, 9);
	_state.fillRoomRect(kRoomMenagerie, 14, 8, 14, 8, 13);
	_state.score += 10;
}

void Grandad2Game::useAtCages() {
	const int item = _state.selectedItem;
	const int target = _state.targetCode;
	if (target == 4) {
		if (item != kItemLog)
			return say(kTextSoak);
		say(kTextOilLog);
		_state.inventory.remove(kItemLog);
		_state.inventory.add(kItemOilyLog);
		_state.score += 10;
		return;
	}

	if (target == 10 && item == kItemSilverKey)
		return openLionCage();
	const bool key = item == kItemSilverKey || item == kItemSkeletonKey || item == kItemCloakroomKey || item == kItemThinKey;
	if (key && (target == 5 || target == 6 || target == 8 || target == 10))
		return say(kTextKeyDoesNotFit);
	if ((item == kItemSpanner || item == kItemHammer) && (target == 5 || target == 6))
		return say(kTextBreakIn);

	if (item == kItemDart || item == kItemPoisonedDart || item == kItemBlowpipe) {
		if (target == 7 || target == 8)
			return say(kTextShootBear);
		if (target == 9 || target == 10)
			return shootLion();
	}
	if ((item == kItemSteak || item == kItemCookedSteak) && target >= 7 && target <= 10)
		return say(kTextWasteSteak);
	say(kTextNothingHappens);
}

void Grandad2Game::drainTank() {
	say(kTextDrainTank);
	_state.replaceHotspotCode(4, 63);
	_state.score += 10;

	// Step away from the newly opened exit without changing depth or facing.
	_state.cursorGridX = 7;
	_state.syncTargetCode();
	_samples.play(kG2SfxG2);
}

void Grandad2Game::openCabinet() {
	say(kTextOpenCabinet);
	_state.replaceHotspotCode(4, 5);
	_state.inventory.remove(kItemSkeletonKey);
	_state.inventory.add(kItemSmartCard);
	_state.inventory.add(kItemHammer);
	_state.score += 5;
	_samples.play(kG2SfxSqueakDoor);
}

void Grandad2Game::use() {
	const int room = _state.currentRoom;
	const int item = _state.selectedItem;
	const int target = _state.targetCode;

	if (usingItem(kRoomPark, kItemTrowel, 8)) {
		say(kTextProdCat);
		_state.replaceHotspotCode(8, 7);
		_state.score += 5;
		return;
	}
	if (usingItem(kRoomPark, kItemMug, 7)) {
		say(kTextFillMug);
		_state.replaceHotspotCode(7, 1);
		_state.inventory.remove(kItemMug);
		_state.inventory.add(kItemMaggots);
		_state.score += 5;
		_samples.play(kG2SfxPloing);
		return;
	}

	if (usingItem(kRoomParkEntrance, kItemLitterStick, 8) && _state.inventory.contains(kItemLitterStick))
		return collectGum();
	if (usingItem(kRoomPagoda, kItemPagodaKey, 53))
		return unlockDoor();

	if (usingItem(kRoomFountain, kItemStickyStick, 7)) {
		_state.replaceHotspotCode(7, 5);
		_state.inventory.add(kItemTenPence);
		_state.score += 10;
		_samples.play(kG2SfxPloing);
		return say(kTextStickyCoin);
	}

	if (usingItem(kRoomClearing, kItemSecateurs, 53)) {
		_state.replaceHotspotCode(53, 63);
		_state.score += 10;
		return say(kTextPruneBush);
	}

	if (usingItem(kRoomRoadworks, kItemHandcuffs, 4)) {
		_state.replaceHotspotCode(4, 5);
		_state.replaceHotspotCode(2, 6);
		_state.inventory.remove(kItemHandcuffs);
		_state.score += 10;
		_samples.play(kG2SfxPloing);
		return say(kTextJamMixer);
	}

	if (usingItem(kRoomStaircase, kItemOrb, 9)) {
		_state.replaceHotspotCode(9, 10);
		_state.replaceHotspotCode(53, 63);
		_state.inventory.remove(kItemOrb);
		_state.score += 10;
		_samples.play(kG2SfxSqueakDoor);
		return say(kTextPlaceOrb);
	}

	if (usingItem(kRoomOffice, kItemSmallKey, 8)) {
		_state.inventory.remove(kItemSmallKey);
		_state.inventory.add(kItemFreePass);
		_state.replaceHotspotCode(8, 7);
		_state.score += 10;
		_samples.play(kG2SfxPloing);
		return say(kTextFindPass);
	}

	if (usingItem(kRoomSideShow, kItemCloakroomKey, 53))
		return unlockDoor();

	if (usingItem(kRoomCloakroom, kItemThinKey, 9)) {
		say(kTextUnlockDoor);
		_state.replaceHotspotCode(9, 10);
		_state.inventory.remove(kItemThinKey);
		_state.score += 10;
		return;
	}
	if (room == kRoomCloakroom && (target == 8 || target == 9)) {
		const bool key = item == kItemSilverKey || item == kItemSkeletonKey;
		return say(key ? kTextKeyDoesNotFit : kTextCannotOpen);
	}

	if (room == kRoomMenagerie)
		return useAtCages();

	if (usingItem(kRoomBarbecue, kItemOilyLog, 6)) {
		_state.inventory.remove(kItemOilyLog);
		_state.replaceHotspotCode(6, 7);
		_state.score += 10;
		return say(kTextLightFire);
	}
	if (usingItem(kRoomBarbecue, kItemSteak, 7)) {
		_state.inventory.remove(kItemSteak);
		_state.inventory.add(kItemCookedSteak);
		_state.score += 10;
		return say(kTextCookSteak);
	}

	if (usingItem(kRoomForest, kItemHammer, 6)) {
		say(kTextFreeSpider);
		_state.inventory.add(kItemSpider);
		_state.replaceHotspotCode(6, 9);
		_state.score += 10;
		_samples.play(kG2SfxSmashGlass);
		return;
	}

	if (usingItem(kRoomTank, kItemSpanner, 4))
		return drainTank();
	if (usingItem(kRoomBoiler, kItemSkeletonKey, 4))
		return openCabinet();

	if (usingItem(kRoomAztec, kItemSmartCard, 7)) {
		say(kTextSmartCard);
		_state.replaceHotspotCode(50, 60);
		_state.inventory.remove(kItemSmartCard);
		_state.score += 10;
		_samples.play(kG2SfxSqueakDoor);
		return;
	}
	// The trowel works even if neither plate has been examined.
	if (usingItem(kRoomAztec, kItemTrowel, 9)) {
		say(kTextDigMedallion);
		_state.inventory.add(kItemMedallion);
		_state.replaceHotspotCode(9, 1);
		_state.score += 20;
		return;
	}

	if (usingItem(kRoomSpaceship, kItemSecateurs, 5)) {
		say(kTextCutWire);
		_state.replaceHotspotCode(5, 6);
		_state.inventory.add(kItemRayGun);
		_state.score += 10;
		_samples.play(kG2SfxPloing);
		return;
	}
	if (usingItem(kRoomSpaceship, kItemDart, 4)) {
		say(kTextPoisonDart);
		_state.inventory.remove(kItemDart);
		_state.inventory.add(kItemPoisonedDart);
		_state.score += 10;
		return;
	}

	if (usingItem(kRoomPrehistoric, kItemPumice, 5)) {
		_state.replaceHotspotCode(5, 6);
		_state.score += 10;
		return say(kTextCleanDoorway);
	}

	if (usingItem(kRoomArk, kItemGoldKey, 5))
		return openTreasureChest();

	say(useReply(room, target, item));
}

} // namespace Grandad2

} // namespace Stos
