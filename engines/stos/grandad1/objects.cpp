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
#include "stos/grandad1/maze_data.h"

#include "common/util.h"

namespace Stos {

namespace Grandad1 {

struct RoomObject {
	byte room, target, item;
	TextId text;
};

static const RoomObject kObjects[] = {
	{kRoomFrontGarden,  1, kItemNone, kTextFrontGarden},
	{kRoomFrontGarden,  2, kItemTwistedWire, kTextClimbingPlant},
	{kRoomFrontGarden,  3, kItemNone, kTextRailings},
	{kRoomFrontGarden,  4, kItemNone, kTextGardenFence},
	{kRoomFrontGarden,  5, kItemNone, kTextShrub},
	{kRoomFrontGarden,  6, kItemTrowel, kTextTrowelInShrub},
	{kRoomFrontGarden,  7, kItemNone, kTextFlowerbeds},
	{kRoomFrontGarden, kDrainpipeNote, kItemNone, kTextDrainpipeNote},
	{kRoomFrontGarden, kExitUp, kItemNone, kTextDoorOpen},

	{kRoomEntranceHall,  1, kItemNone, kTextEntranceHall},
	{kRoomEntranceHall,  2, kItemNone, kTextGrandfatherClock},
	{kRoomEntranceHall,  3, kItemDustyKey, kTextHallPicture},
	{kRoomEntranceHall,  4, kItemNone, kTextHallCurtains},
	{kRoomEntranceHall,  5, kItemNone, kTextWallGap},
	{kRoomEntranceHall,  6, kItemNone, kTextPlainWall},
	{kRoomEntranceHall, 50, kItemNone, kTextDoorLocked},
	{kRoomEntranceHall, 53, kItemNone, kTextDoorLocked},
	{kRoomEntranceHall, kExitUp, kItemNone, kTextDoorOpen},
	{kRoomEntranceHall, kExitDown, kItemNone, kTextDoorOpen},
	{kRoomEntranceHall, kExitLeft, kItemNone, kTextDoorOpen},

	{kRoomFuseCupboard,  1, kItemNone, kTextElectricityCupboard},
	{kRoomFuseCupboard,  2, kItemNone, kTextPowerSwitch},
	{kRoomFuseCupboard,  3, kItemNone, kTextElectricityMeter},
	{kRoomFuseCupboard,  4, kItemNone, kTextBehindDoor},
	{kRoomFuseCupboard,  5, kItemSpareFuse, kTextFuseBoxTable},
	{kRoomFuseCupboard,  6, kItemBrokenFuse, kTextBrokenFuse},
	{kRoomFuseCupboard,  7, kItemNone, kTextEmptySocket},
	{kRoomFuseCupboard, kExitRight, kItemNone, kTextDoorOpen},

	{kRoomMainHall,  1, kItemNone, kTextSculptureHall},
	{kRoomMainHall,  2, kItemNone, kTextSculpture},
	{kRoomMainHall,  4, kItemNone, kTextBehindDoor},
	{kRoomMainHall, 50, kItemNone, kTextDoorLocked},
	{kRoomMainHall, 53, kItemNone, kTextDoorLocked},
	{kRoomMainHall, kExitUp, kItemNone, kTextDoorOpen},
	{kRoomMainHall, kExitRight, kItemNone, kTextDoorOpen},
	{kRoomMainHall, kExitLeft, kItemNone, kTextDoorOpen},
	{kRoomMainHall, kExitToLiftHall, kItemNone, kTextSculptureHall},

	{kRoomLiftHall,  1, kItemNone, kTextLiftHall},
	{kRoomLiftHall,  2, kItemNone, kTextManualLift},
	{kRoomLiftHall,  3, kItemNone, kTextTap},
	{kRoomLiftHall,  4, kItemNone, kTextLiftShaft},
	{kRoomLiftHall,  5, kItemSmallKey, kTextLiftCurtains},
	{kRoomLiftHall, 50, kItemNone, kTextAutomaticLift},
	{kRoomLiftHall, kExitRight, kItemNone, kTextLiftHall},

	{kRoomKitchen,  1, kItemNone, kTextKitchen},
	{kRoomKitchen,  2, kItemNone, kTextOven},
	{kRoomKitchen,  3, kItemButter, kTextFridge},
	{kRoomKitchen,  4, kItemNone, kTextKitchenSink},
	{kRoomKitchen,  5, kItemUnderpants, kTextWashingMachine},
	{kRoomKitchen,  6, kItemNone, kTextEmptyCupboard},
	{kRoomKitchen,  7, kItemNone, kTextKitchenWindow},
	{kRoomKitchen, 50, kItemNone, kTextDoorLocked},
	{kRoomKitchen, 51, kItemNone, kTextDoorLocked},
	{kRoomKitchen, kExitUp, kItemNone, kTextDoorOpen},
	{kRoomKitchen, kExitRight, kItemNone, kTextDoorOpen},
	{kRoomKitchen, kExitDown, kItemNone, kTextDoorOpen},

	{kRoomLarder,  1, kItemNone, kTextLarder},
	{kRoomLarder,  2, kItemNone, kTextClothesPile},
	{kRoomLarder,  3, kItemNone, kTextLarderShelf},
	{kRoomLarder,  4, kItemRustyKey, kTextKeyBehindDoor},
	{kRoomLarder,  5, kItemHairpin, kTextHairpinBox},
	{kRoomLarder, kExitUp, kItemNone, kTextDoorOpen},
	{kRoomLarder, kExitRight, kItemNone, kTextDoorOpen},
	{kRoomLarder, kExitLeft, kItemNone, kTextLarder},

	{kRoomLounge,  1, kItemNone, kTextLounge},
	{kRoomLounge,  2, kItemLargeKey, kTextSettee},
	{kRoomLounge, kBeadleBook, kItemNone, kTextBeadleBook},
	{kRoomLounge,  4, kItemNone, kTextRaynerBook},
	{kRoomLounge,  5, kItemNone, kTextRunnystoolBook},
	{kRoomLounge,  6, kItemNone, kTextShedSecurityBook},
	{kRoomLounge,  7, kItemNone, kTextSexBook},
	{kRoomLounge,  8, kItemNone, kTextCookeryBook},
	{kRoomLounge,  9, kItemLighter, kTextCoffeeTable},
	{kRoomLounge, 10, kItemNone, kTextDonovanBook},
	{kRoomLounge, kTornCover, kItemNone, kTextTornBook},
	{kRoomLounge, kExitRight, kItemNone, kTextDoorOpen},

	{kRoomConservatory,  1, kItemNone, kTextConservatory},
	{kRoomConservatory,  2, kItemNone, kTextHangingBaskets},
	{kRoomConservatory,  3, kItemNone, kTextPottedShrub},
	{kRoomConservatory, kBasketNote, kItemNone, kTextBasketNote},
	{kRoomConservatory, kExitDown, kItemNone, kTextConservatory},

	{kRoomBackGarden,  2, kItemNone, kTextPond},
	{kRoomBackGarden,  3, kItemNone, kTextEdenGnome},
	{kRoomBackGarden,  4, kItemNone, kTextAdamGnome},
	{kRoomBackGarden,  5, kItemNone, kTextEveGnome},
	{kRoomBackGarden,  6, kItemNone, kTextSilverBirch},
	{kRoomBackGarden, kDaffodils, kItemNone, kTextDaffodils},
	{kRoomBackGarden,  8, kItemNone, kTextBackGarden},
	{kRoomBackGarden,  9, kItemNone, kTextBackGarden},
	{kRoomBackGarden, kDaffodilNote, kItemNone, kTextDaffodilNote},
	{kRoomBackGarden, 50, kItemNone, kTextShedPadlock},
	{kRoomBackGarden, kExitUp, kItemNone, kTextShedDoorOpen},
	{kRoomBackGarden, kExitDown, kItemNone, kTextBackGarden},

	{kRoomShed,  1, kItemNone, kTextGardenShed},
	{kRoomShed,  2, kItemBucket, kTextRedBucket},
	{kRoomShed,  3, kItemNone, kTextStraw},
	{kRoomShed,  4, kItemNone, kTextDeckchair},
	{kRoomShed,  5, kItemNone, kTextBroom},
	{kRoomShed, kExitRight, kItemNone, kTextGardenShed},

	{kRoomCellar,  1, kItemNone, kTextCellar},
	{kRoomCellar,  3, kItemNone, kTextCounterweight},
	{kRoomCellar,  4, kItemNone, kTextSecurityLock},
	{kRoomCellar,  8, kItemNone, kTextCellar},
	{kRoomCellar,  9, kItemNone, kTextCellarLift},
	{kRoomCellar, 51, kItemNone, kTextGrate},
	{kRoomCellar, kExitRight, kItemNone, kTextCellar},

	{kRoomLanding,  1, kItemNone, kTextLanding},
	{kRoomLanding,  2, kItemNone, kTextOperaHousePoster},
	{kRoomLanding,  3, kItemNone, kTextNormaRolsenPoster},
	{kRoomLanding,  4, kItemNone, kTextAlpsPoster},
	{kRoomLanding,  5, kItemOldKey, kTextLooseFloorboard},
	{kRoomLanding,  6, kItemNone, kTextLandingWindow},
	{kRoomLanding, kExitUp, kItemNone, kTextLanding},
	{kRoomLanding, kExitDown, kItemNone, kTextDoorOpen},

	{kRoomGalleryWest,  1, kItemNone, kTextMainHall},
	{kRoomGalleryWest, kPaintingNote, kItemNone, kTextPaintingSecondNote},
	{kRoomGalleryWest, kExitUp, kItemNone, kTextMainHall},
	{kRoomGalleryWest, kExitRight, kItemNone, kTextMainHall},

	{kRoomGalleryMiddle,  1, kItemNone, kTextMainHall},
	{kRoomGalleryMiddle,  2, kItemNone, kTextShagsPainting},
	{kRoomGalleryMiddle, 50, kItemNone, kTextDoorLocked},
	{kRoomGalleryMiddle, kExitUp, kItemNone, kTextMainHall},
	{kRoomGalleryMiddle, kExitRight, kItemNone, kTextMainHall},
	{kRoomGalleryMiddle, kExitLeft, kItemNone, kTextMainHall},

	{kRoomGalleryEast,  2, kItemNone, kTextWobblyBitsPainting},
	{kRoomGalleryEast, 50, kItemNone, kTextVoiceBehindDoor},

	{kRoomPlantHall,  1, kItemNone, kTextMainHall},
	{kRoomPlantHall, 41, kItemNone, kTextKeyInKeyhole},
	{kRoomPlantHall, 51, kItemNone, kTextKeyInKeyhole},
	{kRoomPlantHall, kExitUp, kItemNone, kTextMainHall},
	{kRoomPlantHall, kExitRight, kItemNone, kTextDoorOpen},
	{kRoomPlantHall, kExitLeft, kItemNone, kTextMainHall},

	{kRoomPanelledHall,  1, kItemNone, kTextPanelledHall},
	{kRoomPanelledHall,  2, kItemNone, kTextPanelHole},
	{kRoomPanelledHall,  3, kItemNone, kTextHallWindow},
	{kRoomPanelledHall,  4, kItemNone, kTextSoapyPanelHole},
	{kRoomPanelledHall, 51, kItemNone, kTextDoorLocked},
	{kRoomPanelledHall, 53, kItemNone, kTextPanelledHall},
	{kRoomPanelledHall, kExitRight, kItemNone, kTextPanelledHall},
	{kRoomPanelledHall, kExitDown, kItemNone, kTextPanelledHall},
	{kRoomPanelledHall, kExitLeft, kItemNone, kTextPanelledHall},

	{kRoomBedroom,  1, kItemNone, kTextBedroom},
	{kRoomBedroom,  2, kItemCrustyTissue, kTextBedroomBin},
	{kRoomBedroom,  3, kItemNone, kTextBedroomDrawers},
	{kRoomBedroom,  4, kItemNone, kTextBedroomWindow},
	{kRoomBedroom,  5, kItemMagazines, kTextMagazinesUnderBed},
	{kRoomBedroom,  6, kItemNone, kTextMadeBed},
	{kRoomBedroom,  7, kItemNone, kTextWardrobe},
	{kRoomBedroom, 51, kItemNone, kTextBedroomDoorClue},
	{kRoomBedroom, kExitRight, kItemNone, kTextBedroom},
	{kRoomBedroom, kExitDown, kItemNone, kTextBedroom},

	{kRoomBedroomCupboard,  1, kItemNone, kTextBedroomCupboard},
	{kRoomBedroomCupboard,  2, kItemGlasses, kTextDressingGown},
	{kRoomBedroomCupboard,  3, kItemNone, kTextHeavyChestLocked},
	{kRoomBedroomCupboard,  4, kItemNone, kTextHeavyChestUnlocked},
	{kRoomBedroomCupboard,  5, kItemNone, kTextHeavyChestOpen},
	{kRoomBedroomCupboard,  6, kItemNone, kTextMice},
	{kRoomBedroomCupboard,  7, kItemNone, kTextHeavyChestEmpty},
	{kRoomBedroomCupboard, kExitLeft, kItemNone, kTextCupboardDoorClue},

	{kRoomShower,  1, kItemNone, kTextShowerRoom},
	{kRoomShower,  2, kItemSoap, kTextShowerSink},
	{kRoomShower,  3, kItemNone, kTextShower},
	{kRoomShower,  4, kItemScrewdriver, kTextPlugHole},
	{kRoomShower,  5, kItemFluffyTowel, kTextTowel},
	{kRoomShower, kExitDown, kItemNone, kTextDoorOpen},

	{kRoomSpareBedroom,  1, kItemNone, kTextSpareBedroom},
	{kRoomSpareBedroom,  2, kItemNone, kTextHighBox},
	{kRoomSpareBedroom,  3, kItemDullKey, kTextBoxWithKey},
	{kRoomSpareBedroom,  4, kItemNone, kTextRope},
	{kRoomSpareBedroom,  5, kItemNone, kTextSunlight},
	{kRoomSpareBedroom,  6, kItemNone, kTextSnowPainting},
	{kRoomSpareBedroom,  8, kItemNone, kTextRope},
	{kRoomSpareBedroom, 50, kItemNone, kTextDoorLocked},
	{kRoomSpareBedroom, kExitUp, kItemNone, kTextDoorOpen},
	{kRoomSpareBedroom, kExitLeft, kItemNone, kTextDoorOpen},

	{kRoomToilet,  1, kItemNone, kTextToiletRoom},
	{kRoomToilet,  2, kItemStickyTape, kTextWasteBasket},
	{kRoomToilet,  3, kItemNone, kTextToiletSink},
	{kRoomToilet,  4, kItemNone, kTextToilet},
	{kRoomToilet, kExitLeft, kItemNone, kTextToiletRoom},

	{kRoomSwitchCupboard,  1, kItemNone, kTextClothesCupboard},
	{kRoomSwitchCupboard,  2, kItemNone, kTextMustyShirt},
	{kRoomSwitchCupboard,  3, kItemNone, kTextOldShirt},
	{kRoomSwitchCupboard,  4, kItemNone, kTextAnotherShirt},
	{kRoomSwitchCupboard,  5, kItemPlugSpanner, kTextOveralls},
	{kRoomSwitchCupboard,  6, kItemNone, kTextHawaiianShirt},
	{kRoomSwitchCupboard,  7, kItemNone, kTextSpringSwitch},
	{kRoomSwitchCupboard,  8, kItemNone, kTextTapedSwitch},
	{kRoomSwitchCupboard, kExitDown, kItemNone, kTextDoorOpen},

	{kRoomSecretRoom,  1, kItemNone, kTextSecretRoom},
	{kRoomSecretRoom,  2, kItemNone, kTextVestChestLocked},
	{kRoomSecretRoom,  3, kItemNone, kTextTreasureHuntNote},
	{kRoomSecretRoom,  4, kItemHoleyVest, kTextVestInChest},
	{kRoomSecretRoom, kExitRight, kItemNone, kTextDoorOpen},
};

static const RoomObject *findObject(int room, int target) {
	for (uint i = 0; i < ARRAYSIZE(kObjects); ++i) {
		const RoomObject &object = kObjects[i];
		if (object.room == room && object.target == target)
			return &object;
	}
	return nullptr;
}

void Grandad1Game::look() {
	const int target = _state.targetCode;
	switch (_state.currentRoom) {
	case kRoomFrontGarden:
		if (target == 8)
			return conversation(kChoiceChild);
		if (target == kDrainpipe)
			return lookAtDrainpipe();
		break;
	case kRoomConservatory:
		if (target == kMiddleBasket)
			return lookAtBasket();
		break;
	case kRoomBackGarden:
		if (target == 20)
			return conversation(kChoiceLucyButter);
		if (target == 30)
			return conversation(kChoiceLucyFavour);
		break;
	case kRoomMaze:
		return lookInMaze();
	case kRoomCellar:
		if (target == 2) {
			_panel = kSecurityCode;
			_textEntryBuffer.clear();
			return say(kTextSecurityPrompt);
		}
		break;
	case kRoomGalleryWest:
		if (target == kPainting)
			return lookAtPainting();
		break;
	case kRoomGalleryEast:
		// The noise check reads this specific cell, even after the nurse leaves.
		if (target == 1 || target == kExitUp || target == kExitRight || target == kExitLeft)
			return say(_state.roomHotspotGrid[kRoomToilet][20][8] == 0 ?
			           kTextMainHallNoise : kTextMainHall);
		break;
	case kRoomPlantHall:
		if (target == kRubberPlant)
			return lookAtPlant();
		break;
	case kRoomToilet:
		if (target == 6)
			return conversation(kChoiceNurseApology);
		if (target == 7)
			return conversation(kChoiceNurseLeaving);
		break;
	default:
		break;
	}

	const RoomObject *object = findObject(_state.currentRoom, target);
	if (!object)
		return say(kTextNothingUnusual);

	_state.addRoomItem(object->item);
	say(object->text);
}

void Grandad1Game::takeItem(byte item) {
	_state.removeRoomItem(item);
	_state.inventory.add(item);
	_state.selectedItem = kItemNone;
	if (item == kItemHoleyVest) {
		_state.score += 50;
		_state.gameComplete = _state.inventory.contains(kItemHoleyVest);
	} else {
		_state.score += 5;
	}
	_music.playTune(_musicBank, 1);
}

void Grandad1Game::get() {
	const int room = _state.currentRoom;
	const int target = _state.targetCode;
	const int item = _state.selectedItem;
	if (!_state.hasRoomItem(item))
		return say(kTextGetCloser);

	if (room == kRoomMaze && target == 4) {
		// Once discovered, the contents can be taken in the dark.
		const Barrel *barrel = findBarrel(_state.mazeX, _state.mazeY);
		if (barrel && item == barrel->item)
			return takeItem(item);
	}

	if (room == kRoomBedroomCupboard && target == 5 && item == kItemBlackKey) {
		_state.replaceHotspotCode(5, 7);
		return takeItem(item);
	}

	// Grandad can reach the spanner from the adjacent shirt too.
	if (room == kRoomSwitchCupboard && (target == 4 || target == 5) && item == kItemPlugSpanner) {
		_state.replaceHotspotCode(5, 4);
		return takeItem(item);
	}

	const RoomObject *object = findObject(room, target);
	if (!object || object->item != item)
		return say(kTextGetCloser);
	if (item == kItemBrokenFuse)
		return electricShock();

	_state.replaceHotspotCode(target, item == kItemMagazines ? 6 : 1);
	takeItem(item);
}

} // namespace Grandad1

} // namespace Stos
