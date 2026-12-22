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

#ifndef STOS_GRANDAD1_TEXT_H
#define STOS_GRANDAD1_TEXT_H

#include "stos/grandad1/data.h"

#include "common/array.h"
#include "common/str.h"

namespace Stos {

namespace Grandad1 {

enum TextId {
	kTextNone,

	// General responses
	kTextDoorOpen,
	kTextNothingUnusual,
	kTextGetCloser,
	kTextBallBounces,
	kTextNothingHappens,
	kTextDoorLocked,
	kTextWrongDoorKey,
	kTextBehindDoor,
	kTextElectricShock,

	// Front garden
	kTextFrontGarden,
	kTextClimbingPlant,
	kTextRailings,
	kTextGardenFence,
	kTextShrub,
	kTextTrowelInShrub,
	kTextFlowerbeds,
	kTextChildAsksForBall,
	kTextChildOfferBall,
	kTextChildRefuseBall,
	kTextChildAskAboutVest,
	kTextDrainpipe,
	kTextDrainpipeNote,
	kTextNoWeeding,
	kTextChildTakesBall,
	kTextChildLeavesBall,
	kTextChildVestReply,

	// Entrance hall
	kTextEntranceHall,
	kTextGrandfatherClock,
	kTextHallPicture,
	kTextHallCurtains,
	kTextWallGap,
	kTextPlainWall,
	kTextDustyKeyFits,
	kTextShinyKeyFits,
	kTextProdClockWithWire,
	kTextProdClockWithTrowel,
	kTextHookShinyKey,

	// Electricity cupboard
	kTextElectricityCupboard,
	kTextPowerSwitch,
	kTextElectricityMeter,
	kTextFuseBoxTable,
	kTextBrokenFuse,
	kTextEmptySocket,
	kTextRemoveBrokenFuse,
	kTextInsertSpareFuse,
	kTextRemoveFuseFirst,

	// Main hall and lifts
	kTextSculptureHall,
	kTextSculpture,
	kTextBallInSculpture,
	kTextTarnishedKeyFits,
	kTextPickDoorLock,
	kTextWireTooShortForTube,
	kTextTrowelTooWide,
	kTextLiftHall,
	kTextAutomaticLift,
	kTextManualLift,
	kTextTap,
	kTextLiftShaft,
	kTextLiftCurtains,
	kTextBucketInBarrel,
	kTextWireInTap,
	kTextButterOnTap,
	kTextFillBucket,
	kTextTapDry,
	kTextLiftCreaks,
	kTextLiftLurches,
	kTextLiftDescends,

	// Kitchen and larder
	kTextKitchen,
	kTextOven,
	kTextKitchenSink,
	kTextKitchenWindow,
	kTextEmptyCupboard,
	kTextFridge,
	kTextWashingMachine,
	kTextSmallKeyFits,
	kTextCannotPickLock,
	kTextLargeKeyFits,
	kTextKitchenTapDry,
	kTextLarder,
	kTextClothesPile,
	kTextLarderShelf,
	kTextKeyBehindDoor,
	kTextHairpinBox,
	kTextWireOutOfReach,

	// Lounge
	kTextLounge,
	kTextBeadleBook,
	kTextTornBook,
	kTextRaynerBook,
	kTextRunnystoolBook,
	kTextShedSecurityBook,
	kTextSexBook,
	kTextCookeryBook,
	kTextDonovanBook,
	kTextSettee,
	kTextCoffeeTable,
	kTextTearBookCover,

	// Conservatory
	kTextConservatory,
	kTextPottedShrub,
	kTextBasketNote,
	kTextBasketClue,
	kTextHangingBaskets,

	// Back garden and shed
	kTextBackGarden,
	kTextPond,
	kTextEdenGnome,
	kTextAdamGnome,
	kTextEveGnome,
	kTextSilverBirch,
	kTextDaffodils,
	kTextDaffodilNote,
	kTextShedDoorOpen,
	kTextShedPadlock,
	kTextDigUpKey,
	kTextDigEmptyHole,
	kTextDigUpNote,
	kTextWrongPadlockKey,
	kTextUnlockShed,
	kTextGardenShed,
	kTextStraw,
	kTextDeckchair,
	kTextBroom,
	kTextRedBucket,
	kTextShedFire,

	// Lucy
	kTextLucyAsksForButter,
	kTextLucyRefuseButter,
	kTextLucyGiveButter,
	kTextLucyMakeOffer,
	kTextLucyGreeting,
	kTextLucyAskHowSheIs,
	kTextLucyAskAboutBoil,
	kTextLucyAskForWater,
	kTextLucyRebuffed,
	kTextLucyThanks,
	kTextLucyEnding,
	kTextLucyFine,
	kTextLucyDeclines,
	kTextLucyFillsBucket,
	kTextLucyAcceptsOffer,
	kTextLucyAsideFirst,
	kTextLucyAsideSecond,

	// Maze
	kTextTorchInBarrel,
	kTextKnifeInBarrel,
	kTextDrillInBarrel,
	kTextPliersInBarrel,
	kTextBatteryInBarrel,
	kTextLighterEmpty,
	kTextMazeDark,
	kTextEmptyBarrel,
	kTextMazeRoom,
	kTextLightLighter,
	kTextTurnOnTorch,
	kTextTorchAlreadyLit,

	// Cellar
	kTextCellar,
	kTextGrate,
	kTextSecurityLock,
	kTextCellarLift,
	kTextCounterweight,
	kTextLookThroughGrate,
	kTextBurnSacks,
	kTextDrillSacks,
	kTextBucketInCellarBarrel,
	kTextLiftArrival,
	kTextSecurityPrompt,
	kTextCutSack,
	kTextDrillBarrel,
	kTextCorrectCode,
	kTextIncorrectCode,

	// Landing and gallery
	kTextLanding,
	kTextOperaHousePoster,
	kTextNormaRolsenPoster,
	kTextAlpsPoster,
	kTextLandingWindow,
	kTextLooseFloorboard,
	kTextPaintingSecondNote,
	kTextShagsPainting,
	kTextOldKeyFits,
	kTextWrongLockKey,
	kTextWobblyBitsPainting,
	kTextVoiceBehindDoor,
	kTextDullKeyFits,
	kTextPaintingNote,
	kTextPainting,
	kTextMainHallNoise,
	kTextMainHall,

	// Plant and panelled halls
	kTextKeyInKeyhole,
	kTextKeyholeBlocked,
	kTextSlideMagazine,
	kTextRecoverYellowKey,
	kTextYellowKeyFits,
	kTextWireInKeyhole,
	kTextPliersInKeyhole,
	kTextKnifeInKeyhole,
	kTextDrillInKeyhole,
	kTextPanelledHall,
	kTextPanelHole,
	kTextSoapyPanelHole,
	kTextHallWindow,
	kTextBlackKeyFits,
	kTextWrongPanelTool,
	kTextSpannerStuck,
	kTextSoapInHole,
	kTextGoldKeyUnderPlant,
	kTextRubberPlant,
	kTextLoseKeyThroughDoor,
	kTextPanelClicks,
	kTextPanelOpens,

	// Bedroom and cupboard
	kTextBedroom,
	kTextBedroomBin,
	kTextBedroomDoorClue,
	kTextMagazinesUnderBed,
	kTextBedroomDrawers,
	kTextBedroomWindow,
	kTextMadeBed,
	kTextWardrobe,
	kTextPhotoKey,
	kTextGreyKeyFits,
	kTextBedroomCupboard,
	kTextCupboardDoorClue,
	kTextDressingGown,
	kTextHeavyChestLocked,
	kTextHeavyChestUnlocked,
	kTextHeavyChestOpen,
	kTextHeavyChestEmpty,
	kTextMice,
	kTextUnlockHeavyChest,
	kTextTorchInMousehole,
	kTextPropChest,

	// Shower and spare bedroom
	kTextShowerRoom,
	kTextShowerSink,
	kTextShower,
	kTextPlugHole,
	kTextTowel,
	kTextShowerTapDry,
	kTextSpareBedroom,
	kTextRope,
	kTextBoxWithKey,
	kTextSunlight,
	kTextSnowPainting,
	kTextHighBox,
	kTextGlassesInShade,
	kTextBluntKnife,
	kTextSoapOnRope,
	kTextWhiteKeyFits,
	kTextBurnRope,

	// Toilet and nurse
	kTextToiletRoom,
	kTextWasteBasket,
	kTextToiletSink,
	kTextToiletTapDry,
	kTextToilet,
	kTextNurseComplaint,
	kTextNurseInsult,
	kTextNurseApologize,
	kTextNurseAskAboutVest,
	kTextNurseLeaving,
	kTextNurseDismiss,
	kTextNurseMakeOffer,
	kTextNurseAskAgain,
	kTextNurseEnding,
	kTextNurseAcceptsApology,
	kTextNurseGoodbye,
	kTextNurseDeclines,
	kTextNurseVestClue,
	kTextNurseAsideFirst,
	kTextNurseAsideSecond,
	kTextNurseAsideThird,
	kTextYouSay,

	// Switch cupboard and secret room
	kTextClothesCupboard,
	kTextMustyShirt,
	kTextOldShirt,
	kTextAnotherShirt,
	kTextHawaiianShirt,
	kTextSpringSwitch,
	kTextTapedSwitch,
	kTextOveralls,
	kTextTapeSwitch,
	kTextSecretRoom,
	kTextVestChestLocked,
	kTextTreasureHuntNote,
	kTextVestInChest,
	kTextUnlockVestChest,

	// Inventory and battery
	kTextWearGlasses,
	kTextWearUnderpants,
	kTextReadMagazines,
	kTextUseTissue,
	kTextUseLighter,
	kTextUseCloserPrefix,
	kTextUseCloserSuffix,
	kTextReplaceBattery,
	kTextAutomaticBattery,
	kTextBatteryFlat,
	kTextNothingToGetFirst,
	kTextNothingToGetSecond,
	kTextEmptyInventory,

	// Narrative and interface
	kTextPlot,
	kTextEnding,
	kTextScorePrefix,
	kTextScoreSuffix,
	kTextEndingHeading,
	kTextPlotHeading,
	kTextThanksForPlaying,
	kTextYouReply,

	kTextCount
};

class GameText {
public:
	bool load(const Common::Array<byte> &image);

	const Common::String &get(TextId id) const { return _messages[id]; }
	const Common::String &itemName(int item) const { return _itemNames[item]; }
	const Common::String &verbName(int verb) const { return _verbNames[verb]; }

private:
	Common::Array<Common::String> _messages;
	Common::String _itemNames[kItemCount];
	Common::String _verbNames[kVerbLoadGame + 1];
};

} // namespace Grandad1

} // namespace Stos

#endif // STOS_GRANDAD1_TEXT_H
