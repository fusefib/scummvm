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

#include "common/util.h"

namespace Stos {

namespace Grandad1 {

struct UseReply {
	RoomId room;
	ItemId item;
	byte target;
	TextId text;
};

static const UseReply kUseReplies[] = {
	{kRoomEntranceHall, kItemDustyKey, 53, kTextWrongDoorKey},
	{kRoomEntranceHall, kItemShinyKey, 50, kTextWrongDoorKey},
	{kRoomEntranceHall, kItemTarnishedKey, 50, kTextWrongDoorKey},
	{kRoomEntranceHall, kItemTwistedWire, 2, kTextProdClockWithWire},
	{kRoomEntranceHall, kItemTrowel, 2, kTextProdClockWithTrowel},
	{kRoomMainHall, kItemDustyKey, 53, kTextWrongDoorKey},
	{kRoomMainHall, kItemTarnishedKey, 53, kTextWrongDoorKey},
	{kRoomMainHall, kItemSmallKey, 53, kTextWrongDoorKey},
	{kRoomMainHall, kItemRustyKey, 53, kTextWrongDoorKey},
	{kRoomMainHall, kItemDustyKey, 50, kTextWrongDoorKey},
	{kRoomMainHall, kItemSmallKey, 50, kTextWrongDoorKey},
	{kRoomMainHall, kItemTwistedWire, 2, kTextWireTooShortForTube},
	{kRoomMainHall, kItemTrowel, 2, kTextTrowelTooWide},
	{kRoomLiftHall, kItemTwistedWire, 3, kTextWireInTap},
	{kRoomLiftHall, kItemButter, 3, kTextButterOnTap},
	{kRoomKitchen, kItemHairpin, 50, kTextCannotPickLock},
	{kRoomKitchen, kItemRustyKey, 50, kTextWrongDoorKey},
	{kRoomKitchen, kItemSmallKey, 50, kTextWrongDoorKey},
	{kRoomKitchen, kItemBucket, 4, kTextKitchenTapDry},
	{kRoomLarder, kItemTwistedWire, 3, kTextWireOutOfReach},
	{kRoomBackGarden, kItemTrowel, 9, kTextDigEmptyHole},
	{kRoomBackGarden, kItemRustyKey, 50, kTextWrongPadlockKey},
	{kRoomCellar, kItemLighter, 51, kTextLookThroughGrate},
	{kRoomCellar, kItemLighter, 3, kTextBurnSacks},
	{kRoomCellar, kItemHandDrill, 3, kTextDrillSacks},
	{kRoomCellar, kItemBucket, 9, kTextBucketInCellarBarrel},
	{kRoomGalleryMiddle, kItemRustyKey, 50, kTextWrongLockKey},
	{kRoomGalleryEast, kItemRustyKey, 50, kTextWrongLockKey},
	{kRoomGalleryEast, kItemOldKey, 50, kTextWrongLockKey},
	{kRoomGalleryEast, kItemGreyKey, 50, kTextWrongLockKey},
	{kRoomGalleryEast, kItemBlackKey, 50, kTextWrongLockKey},
	{kRoomPlantHall, kItemRustyKey, 51, kTextKeyholeBlocked},
	{kRoomPlantHall, kItemOldKey, 51, kTextKeyholeBlocked},
	{kRoomPlantHall, kItemGreyKey, 51, kTextKeyholeBlocked},
	{kRoomPlantHall, kItemBlackKey, 51, kTextKeyholeBlocked},
	{kRoomPlantHall, kItemTwistedWire, 51, kTextWireInKeyhole},
	{kRoomPlantHall, kItemTwistedWire, 41, kTextWireInKeyhole},
	{kRoomPlantHall, kItemPliers, 51, kTextPliersInKeyhole},
	{kRoomPlantHall, kItemPliers, 41, kTextPliersInKeyhole},
	{kRoomPlantHall, kItemKnife, 51, kTextKnifeInKeyhole},
	{kRoomPlantHall, kItemKnife, 41, kTextKnifeInKeyhole},
	{kRoomPlantHall, kItemHandDrill, 51, kTextDrillInKeyhole},
	{kRoomPlantHall, kItemHandDrill, 41, kTextDrillInKeyhole},
	{kRoomPanelledHall, kItemRustyKey, 51, kTextWrongLockKey},
	{kRoomPanelledHall, kItemOldKey, 51, kTextWrongLockKey},
	{kRoomPanelledHall, kItemGreyKey, 51, kTextWrongLockKey},
	{kRoomPanelledHall, kItemTwistedWire, 2, kTextWrongPanelTool},
	{kRoomPanelledHall, kItemTrowel, 2, kTextWrongPanelTool},
	{kRoomPanelledHall, kItemPliers, 2, kTextWrongPanelTool},
	{kRoomPanelledHall, kItemHandDrill, 2, kTextWrongPanelTool},
	{kRoomPanelledHall, kItemKnife, 2, kTextWrongPanelTool},
	{kRoomPanelledHall, kItemScrewdriver, 2, kTextWrongPanelTool},
	{kRoomPanelledHall, kItemPlugSpanner, 2, kTextSpannerStuck},
	{kRoomBedroomCupboard, kItemTorch, 6, kTextTorchInMousehole},
	{kRoomShower, kItemBucket, 2, kTextShowerTapDry},
	{kRoomSpareBedroom, kItemGlasses, 4, kTextGlassesInShade},
	{kRoomSpareBedroom, kItemKnife, 4, kTextBluntKnife},
	{kRoomSpareBedroom, kItemKnife, 8, kTextBluntKnife},
	{kRoomSpareBedroom, kItemDullKey, 50, kTextWrongLockKey},
	{kRoomToilet, kItemBucket, 3, kTextToiletTapDry},
};

static TextId itemReply(int room, int item, int target) {
	if (item == kItemTrowel && room == kRoomFrontGarden)
		return kTextNoWeeding;
	if (item == kItemTennisBall && (room == kRoomFrontGarden || room == kRoomEntranceHall || room == kRoomLiftHall))
		return kTextBallBounces;

	for (uint i = 0; i < ARRAYSIZE(kUseReplies); ++i) {
		const UseReply &reply = kUseReplies[i];
		if (room == reply.room && item == reply.item && target == reply.target)
			return reply.text;
	}
	return kTextNone;
}

struct Lock {
	RoomId room;
	ItemId key;
	byte locked;
	byte open;
	byte points;
	TextId text;
};

static const Lock kLocks[] = {
	{kRoomEntranceHall, kItemDustyKey, 50, kExitUp, 2, kTextDustyKeyFits},
	{kRoomEntranceHall, kItemShinyKey, 53, kExitLeft, 2, kTextShinyKeyFits},
	{kRoomMainHall, kItemTarnishedKey, 50, kExitUp, 2, kTextTarnishedKeyFits},
	{kRoomMainHall, kItemHairpin, 53, kExitLeft, 5, kTextPickDoorLock},
	{kRoomKitchen, kItemSmallKey, 51, kExitRight, 2, kTextSmallKeyFits},
	{kRoomKitchen, kItemLargeKey, 50, kExitUp, 2, kTextLargeKeyFits},
	{kRoomBackGarden, kItemDirtyKey, 50, kExitUp, 2, kTextUnlockShed},
	{kRoomGalleryMiddle, kItemOldKey, 50, kExitUp, 2, kTextOldKeyFits},
	{kRoomGalleryEast, kItemDullKey, 50, kExitUp, 2, kTextDullKeyFits},
	{kRoomPlantHall, kItemYellowKey, 41, kExitRight, 2, kTextYellowKeyFits},
	{kRoomPanelledHall, kItemBlackKey, 51, kExitRight, 2, kTextBlackKeyFits},
	{kRoomBedroom, kItemGreyKey, 51, kExitRight, 2, kTextGreyKeyFits},
	{kRoomSpareBedroom, kItemWhiteKey, 50, kExitUp, 2, kTextWhiteKeyFits},
	{kRoomSecretRoom, kItemGoldKey, 2, 4, 10, kTextUnlockVestChest},
};

bool Grandad1Game::useCarriedItem() {
	const int item = _state.selectedItem;
	if (item <= kItemNone || item >= kItemCount)
		return false;

	// These actions take precedence even over the live fuse.
	const byte target = _state.roomHotspotGrid[_state.currentRoom][_state.cursorGridX][_state.cursorGridY];
	if (item == kItemGlasses && target == 1) {
		say(kTextWearGlasses);
	} else if (item == kItemUnderpants) {
		say(kTextWearUnderpants);
	} else if (item == kItemMagazines && target == 1) {
		say(kTextReadMagazines);
	} else if (item == kItemCrustyTissue) {
		say(kTextUseTissue);
	} else if (item == kItemLighter && _state.currentRoom < kRoomShed) {
		say(kTextUseLighter);
	} else if (item == kItemBattery) {
		_state.inventory.remove(kItemBattery);
		_state.wheelchairBatteryCharge = 3100;
		say(kTextReplaceBattery);
	} else if (target == 1) {
		_message = _text.get(kTextUseCloserPrefix) + _text.itemName(item) + _text.get(kTextUseCloserSuffix);
	} else {
		return false;
	}
	return true;
}

void Grandad1Game::consumeItem() {
	_state.inventory.remove(_state.selectedItem);
	_state.selectedItem = kItemNone;
}

void Grandad1Game::findKey(ItemId key, TextId text) {
	_state.inventory.add(key);
	_state.score += 5;
	_music.playTune(_musicBank, 1);
	say(text);
}

void Grandad1Game::useFuseBox() {
	if (_state.targetCode == 6) {
		if (_state.selectedItem == kItemSpareFuse)
			return say(kTextRemoveFuseFirst);
		// Unsuitable tools skip the shock animation.
		if (_state.selectedItem != kItemPliers)
			return electricShock(false);

		_state.replaceHotspotCode(6, 7);
		_state.score += 5;
		return say(kTextRemoveBrokenFuse);
	}

	if (_state.targetCode != 7 || _state.selectedItem != kItemSpareFuse)
		return say(kTextNothingHappens);

	consumeItem();
	_state.replaceHotspotCode(7, 1);
	_state.powerLift();
	_state.score += 5;
	return say(kTextInsertSpareFuse);
}

void Grandad1Game::useManualLift() {
	const int item = _state.selectedItem;
	const int target = _state.targetCode;
	const int bucketfuls = _state.bucketFillCount;
	if (item == kItemBucket && target == 3) {
		// Lucy supplies the third bucketful.
		if (bucketfuls >= 2)
			return say(kTextTapDry);

		consumeItem();
		_state.inventory.add(kItemFullBucket);
		++_state.bucketFillCount;
		_state.score += 5;
		_music.playTune(_musicBank, 1);
		return say(kTextFillBucket);
	}

	if (item == kItemBucket && target == 2) {
		_state.score -= 10;
		return say(kTextBucketInBarrel);
	}
	if (item != kItemFullBucket || target != 2 || bucketfuls < 1 || bucketfuls > 3)
		return say(kTextNothingHappens);

	// Show the departure with the old score and the full bucket.
	if (bucketfuls == 3)
		renderGameScene();

	consumeItem();
	_state.inventory.add(kItemBucket);
	_state.score += 5;
	if (bucketfuls == 3)
		rideManualLift(kTextLiftDescends, kRoomCellar, 3, 4, 5);
	else
		say(bucketfuls == 1 ? kTextLiftCreaks : kTextLiftLurches);
}

void Grandad1Game::useCellarLift() {
	if (_state.selectedItem == kItemKnife && _state.targetCode == 3) {
		_state.replaceHotspotCode(8, 9);
		_state.replaceHotspotCode(3, 1);
		_state.score += 5;
		return say(kTextCutSack);
	}
	if (_state.selectedItem == kItemHandDrill && _state.targetCode == 9) {
		renderGameScene();
		_state.score += 5;
		return rideManualLift(kTextDrillBarrel, kRoomLiftHall, 3, 2, 3);
	}
	return say(kTextNothingHappens);
}

void Grandad1Game::useKeyhole() {
	if (_state.targetCode == 51) {
		if (_state.selectedItem == kItemScrewdriver)
			return say(kTextLoseKeyThroughDoor);
		if (_state.selectedItem == kItemMagazines) {
			_state.replaceHotspotCode(51, 41);
			_state.score += 5;
			return say(kTextSlideMagazine);
		}
	} else if (_state.targetCode == 41 && _state.selectedItem == kItemScrewdriver) {
		return findKey(kItemYellowKey, kTextRecoverYellowKey);
	}
	return say(kTextNothingHappens);
}

void Grandad1Game::useSwitch() {
	if (_state.targetCode != 7)
		return say(kTextNothingHappens);

	const int item = _state.selectedItem;
	if (item == kItemStickyTape) {
		consumeItem();
		_state.replaceHotspotCode(7, 8);
		_state.score += 10;
		_music.playTune(_musicBank, 1);
		return say(kTextTapeSwitch);
	}
	if (item == kItemTrowel || item == kItemPliers || item == kItemHandDrill ||
	    item == kItemKnife || item == kItemScrewdriver)
		return electricShock();

	say(kTextNothingHappens);
}

void Grandad1Game::usePanel() {
	if (_state.selectedItem == kItemSoap && _state.targetCode == 2) {
		consumeItem();
		_state.replaceHotspotCode(2, 4);
		_state.score += 10;
		_music.playTune(_musicBank, 1);
		return say(kTextSoapInHole);
	}

	if (_state.selectedItem != kItemPlugSpanner || _state.targetCode != 4)
		return say(kTextNothingHappens);

	const byte switchState = _state.roomHotspotGrid[kRoomSwitchCupboard][20][8];
	if (switchState == 7)
		return say(kTextPanelClicks);
	if (switchState != 8)
		return say(kTextNothingHappens);

	consumeItem();
	_state.replaceHotspotCode(53, kExitLeft);
	_state.score += 16;
	_music.playTune(_musicBank, 2);
	return say(kTextPanelOpens);
}

void Grandad1Game::useHeavyChest() {
	if (_state.selectedItem == kItemRustyKey && _state.targetCode == 3) {
		consumeItem();
		_state.replaceHotspotCode(3, 4);
		_state.score += 5;
		return say(kTextUnlockHeavyChest);
	}
	if (_state.selectedItem == kItemTwistedWire && _state.targetCode == 4) {
		// Propping up the lid makes the key available to GET.
		consumeItem();
		_state.replaceHotspotCode(4, 5);
		_state.addRoomItem(kItemBlackKey);
		_state.score += 5;
		_music.playTune(_musicBank, 2);
		return say(kTextPropChest);
	}
	return say(kTextNothingHappens);
}

void Grandad1Game::useRope() {
	if (_state.targetCode != 4 && _state.targetCode != 8)
		return say(kTextNothingHappens);
	if (_state.selectedItem == kItemSoap) {
		_state.score -= 2;
		return say(kTextSoapOnRope);
	}
	if (_state.selectedItem != kItemGlasses || _state.targetCode != 8)
		return say(kTextNothingHappens);

	// The falling box changes the floor as well as both parts of the rope.
	_state.setPersistentHotspot(kRoomSpareBedroom, 0, 4, 0);
	_state.replaceHotspotCode(2, 3);
	_state.replaceHotspotCode(4, 1);
	_state.replaceHotspotCode(8, 1);
	for (int x = 3; x <= 7; ++x)
		_state.setPersistentHotspot(kRoomSpareBedroom, x, 4, 1);
	_state.score += 5;
	return say(kTextBurnRope);
}

void Grandad1Game::use() {
	if (useCarriedItem())
		return;

	const int room = _state.currentRoom;
	const int item = _state.selectedItem;
	const int target = _state.targetCode;
	for (uint i = 0; i < ARRAYSIZE(kLocks); ++i) {
		const Lock &lock = kLocks[i];
		if (room != lock.room || item != lock.key || target != lock.locked)
			continue;

		consumeItem();
		_state.replaceHotspotCode(lock.locked, lock.open);
		_state.score += lock.points;
		_music.playTune(_musicBank, 2);
		return say(lock.text);
	}

	const TextId reply = itemReply(room, item, target);
	if (reply != kTextNone)
		return say(reply);

	const bool canCut = item == kItemKnife || item == kItemPliers;
	switch (room) {
	case kRoomEntranceHall:
		if (item == kItemTwistedWire && target == 5) {
			// The wire is still needed to prop up the bedroom chest.
			_state.setPersistentHotspot(kRoomEntranceHall, 0, 8, 1);
			return findKey(kItemShinyKey, kTextHookShinyKey);
		}
		break;
	case kRoomFuseCupboard:
		return useFuseBox();
	case kRoomMainHall:
		if (item == kItemTennisBall && target == 2) {
			consumeItem();
			_state.replaceHotspotCode(2, 1);
			return findKey(kItemTarnishedKey, kTextBallInSculpture);
		}
		break;
	case kRoomLiftHall:
		return useManualLift();
	case kRoomLounge:
		if (target == kBeadleBook && canCut)
			return tearBookCover();
		break;
	case kRoomBackGarden:
		if (item == kItemTrowel && target == kDaffodils)
			return digUpNote();
		if (item == kItemTrowel && target == 8) {
			_state.replaceHotspotCode(8, 1);
			return findKey(kItemDirtyKey, kTextDigUpKey);
		}
		break;
	case kRoomShed:
		if (item == kItemLighter && target == 3) {
			_fatalMode = true;
			_music.playPsgPreset();
			return say(kTextShedFire);
		}
		break;
	case kRoomMaze:
		return useInMaze();
	case kRoomCellar:
		return useCellarLift();
	case kRoomPlantHall:
		return useKeyhole();
	case kRoomPanelledHall:
		return usePanel();
	case kRoomBedroom:
		if (target == 3 && canCut) {
			_state.replaceHotspotCode(3, 1);
			return findKey(kItemGreyKey, kTextPhotoKey);
		}
		break;
	case kRoomBedroomCupboard:
		return useHeavyChest();
	case kRoomSpareBedroom:
		return useRope();
	case kRoomSwitchCupboard:
		return useSwitch();
	default:
		break;
	}
	return say(kTextNothingHappens);
}

} // namespace Grandad1

} // namespace Stos
