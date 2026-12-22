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

#include "stos/grandad2/text.h"

#include "stos/shared/resources/compiled.h"

#include "common/util.h"

namespace Stos {

namespace Grandad2 {

// String offsets start at the length word and exclude the 28-byte header.
static const struct {
	TextId id;
	uint32 offset;
} kStrings[] = {
	// Actions and inventory
	{kTextNothingHappens, 0x65ab2},
	{kTextMoveCloser, 0x65ac4},
	{kTextNothingToGet, 0x65b0a},
	{kTextTitlePrompt, 0x65bd0},
	{kTextScore, 0x65df6},
	{kTextScoreLimit, 0x65dfe},

	// Room exits
	{kTextPursuit, 0x65e08},
	{kTextArrested, 0x65eb6},
	{kTextCaught, 0x65fea},
	{kTextStayInPark, 0x660ba},
	{kTextEvadeTourist, 0x66104},
	{kTextNoTicket, 0x6615e},
	{kTextCameraTheft, 0x66242},

	// Menu
	{kTextTalk, 0x6629e},
	{kTextGive, 0x662a4},
	{kTextLook, 0x662aa},
	{kTextUse, 0x662b0},
	{kTextGet, 0x662ca},
	{kTextInventory, 0x662d0},
	{kTextSave, 0x662dc},
	{kTextLoad, 0x662e8},
	{kTextEngine, 0x662f4},

	// Flower beds
	{kTextNiceDay, 0x66318},
	{kTextFlowers, 0x66330},
	{kTextDrain, 0x6637e},
	{kTextGentsSign, 0x663c6},
	{kTextWasteBin, 0x663f8},
	{kTextHedge, 0x66426},
	{kTextFindCoin, 0x66444},
	{kTextThrowMoney, 0x66482},
	{kTextPassTime, 0x664b4},
	{kTextFlowerPower, 0x664e4},
	{kTextStickDrain, 0x6650c},
	{kTextTrowelDrain, 0x66546},
	{kTextWaste, 0x66580},

	// Gents
	{kTextGents, 0x665c2},
	{kTextUrinal, 0x665e0},
	{kTextMachine, 0x66660},
	{kTextGraffitiSkins, 0x666c4},
	{kTextGraffitiHoliday, 0x6678e},
	{kTextGraffitiAmin, 0x66860},
	{kTextGraffitiTip, 0x66922},
	{kTextGraffitiGlands, 0x669b2},
	{kTextGraffitiHook, 0x66a60},
	{kTextGraffitiMonk, 0x66ac6},
	{kTextGraffitiPeople, 0x66b4c},
	{kTextQuentin, 0x66bea},
	{kTextYouReply, 0x66c34},
	{kTextAskSandwiches, 0x66c42},
	{kTextDismissQuentin, 0x66c60},
	{kTextAskCigarette, 0x66c6a},
	{kTextQuentinSandwiches, 0x66c80},
	{kTextBeaten, 0x66cd2},
	{kTextQuentinCigarette, 0x66d96},
	{kTextBrokenMachine, 0x66e1c},
	{kTextMachineTrowel, 0x66e3a},
	{kTextMachineStick, 0x66e92},
	{kTextMachineKey, 0x66ee4},
	{kTextQuentinMoney, 0x66f4c},
	{kTextQuentinTrowel, 0x66f80},
	{kTextQuentinMaggots, 0x66fa0},
	{kTextQuentinMug, 0x67016},
	{kTextQuentinBeer, 0x67044},
	{kTextQuentinCamera, 0x67056},
	{kTextQuentinPass, 0x67088},
	{kTextPagodaKey, 0x670d8},
	{kTextQuentinMagazine, 0x67142},
	{kTextQuentinPerfume, 0x6716a},
	{kTextNoThanks, 0x67188},

	// Park
	{kTextJakeIntroduction, 0x671b6},
	{kTextJakeReply, 0x6721a},
	{kTextJakeApology, 0x672c6},
	{kTextPrettyPark, 0x673c0},
	{kTextCat, 0x673de},
	{kTextCatMaggots, 0x6740c},
	{kTextUsedCondom, 0x67458},
	{kTextRhododendron, 0x67482},
	{kTextFindTrowel, 0x674b8},
	{kTextSkewerCat, 0x6750a},
	{kTextProdCat, 0x67542},
	{kTextFillMug, 0x67596},
	{kTextJakeMoney, 0x675be},
	{kTextRefuseTouch, 0x675d6},
	{kTextJakeMug, 0x67614},
	{kTextJakeBeer, 0x67640},
	{kTextJakeCamera, 0x6765c},
	{kTextHateIceCream, 0x67676},
	{kTextJakeMagazine, 0x6768c},
	{kTextJakeRefusal, 0x676e2},
	{kTextRefuseCarry, 0x676ee},
	{kTextCarry, 0x6772c},

	// Park entrance
	{kTextReaderIntroduction, 0x67796},
	{kTextAskPaper, 0x67820},
	{kTextAskMug, 0x67836},
	{kTextReaderNo, 0x67850},
	{kTextReaderPaper, 0x67882},
	{kTextReaderMug, 0x678ca},
	{kTextParkEntrance, 0x6798e},
	{kTextFindGum, 0x679a8},
	{kTextReaderIgnores, 0x679dc},
	{kTextTable, 0x67a0e},
	{kTextPrices, 0x67a3a},
	{kTextKioskIntroduction, 0x67ae4},
	{kTextYouSay, 0x67b38},
	{kTextOrderTea, 0x67b44},
	{kTextOrderPaper, 0x67b5e},
	{kTextSoldOut, 0x67bac},
	{kTextAssistantIgnorant, 0x67be4},
	{kTextThief, 0x67c4c},
	{kTextGumWet, 0x67c8a},
	{kTextKioskMoney, 0x67cde},
	{kTextKioskIceCream, 0x67cfc},
	{kTextNoChemicals, 0x67d16},
	{kTextKioskMug, 0x67dac},
	{kTextReaderMoney, 0x67e06},
	{kTextReaderReturnsMug, 0x67e36},
	{kTextReaderRefusal, 0x67e7c},
	{kTextReachGum, 0x67ec8},
	{kTextStickyStick, 0x67efa},
	{kTextDevelopFilm, 0x67f62},
	{kTextFilmPrice, 0x67ff8},
	{kTextKioskRefusal, 0x68040},

	// Pagoda
	{kTextTourist, 0x6806e},
	{kTextAskFondle, 0x6813a},
	{kTextAcceptPhoto, 0x68156},
	{kTextTouristSandwiches, 0x6816a},
	{kTextTouristPython, 0x681ba},
	{kTextAcceptCamera, 0x68224},
	{kTextPagoda, 0x68270},
	{kTextWaitingTourist, 0x6828c},
	{kTextPhoneClue, 0x682d0},
	{kTextTelephone, 0x68326},
	{kTextEmptyBushes, 0x683be},
	{kTextLockedDoor, 0x683dc},
	{kTextWrongDoorKey, 0x683f2},
	{kTextWrongLock, 0x6841e},
	{kTextTouristMoney, 0x68448},
	{kTextTouristBeer, 0x6847c},
	{kTextTouristOrb, 0x684a2},
	{kTextOrbDoor, 0x684d2},
	{kTextKeyDoesNotFit, 0x6851e},
	{kTextReturnCamera, 0x68534},
	{kTextStabbed, 0x6857a},
	{kTextPhoneCoin, 0x68626},
	{kTextPhoneKey, 0x6866c},
	{kTextUnlockDoor, 0x6868c},
	{kTextTouristRefusal, 0x686b2},

	// Fountain
	{kTextPoliceman, 0x686fc},
	{kTextComplimentUniform, 0x68762},
	{kTextPoliceAngry, 0x6883c},
	{kTextFramed, 0x688aa},
	{kTextPoliceDismiss, 0x689c2},
	{kTextPeaceful, 0x689f6},
	{kTextRustyTap, 0x68a16},
	{kTextFindTenPence, 0x68a32},
	{kTextStatue, 0x68ab6},
	{kTextFindCuffs, 0x68b2a},
	{kTextTap, 0x68b74},
	{kTextWishingWell, 0x68b9a},
	{kTextEmptyPond, 0x68bb6},
	{kTextStickWater, 0x68c06},
	{kTextCoinOutOfReach, 0x68c3c},
	{kTextNudgeCoin, 0x68c62},
	{kTextStickyCoin, 0x68c96},
	{kTextPoliceBribe, 0x68d0e},
	{kTextPoliceBeer, 0x68d40},
	{kTextPoliceCamera, 0x68d5e},
	{kTextMagazinePolice, 0x68dd4},
	{kTextPoliceRefusal, 0x68f2e},

	// Fishing pond
	{kTextFisherClue, 0x68f60},
	{kTextFisherman, 0x68fc8},
	{kTextAskCatch, 0x6902e},
	{kTextAskRod, 0x69046},
	{kTextPoorCatch, 0x6909e},
	{kTextFisherAngry, 0x690ec},
	{kTextKeepRod, 0x6916e},
	{kTextFishingSpot, 0x691b8},
	{kTextFindStick, 0x691d2},
	{kTextFisherMoney, 0x6922c},
	{kTextFisherBait, 0x69248},
	{kTextFisherPhotos, 0x6926e},
	{kTextFisherCold, 0x69286},
	{kTextFisherMagazine, 0x692a4},
	{kTextTradeMaggots, 0x692ba},
	{kTextFisherRefusal, 0x692f6},

	// Ticket office
	{kTextTicketMan, 0x69336},
	{kTextRipOff, 0x6939a},
	{kTextDemandTicket, 0x693ac},
	{kTextAgree, 0x6945c},
	{kTextRejectDemand, 0x69474},
	{kTextRejectPlea, 0x69490},
	{kTextFunlandEntrance, 0x694ac},
	{kTextPoster, 0x694c6},
	{kTextRailings, 0x6957a},
	{kTextFindSecateurs, 0x695a2},
	{kTextInsufficientFare, 0x695d6},
	{kTextTicketTea, 0x695ec},
	{kTextTicketCoffee, 0x69614},
	{kTextTicketGuard, 0x6963c},
	{kTextTicketPretty, 0x6968e},
	{kTextAcceptPass, 0x696b4},
	{kTextTicketRefusal, 0x696ce},

	// Clearing
	{kTextTramp, 0x69738},
	{kTextParcelReply, 0x69822},
	{kTextFoodReply, 0x6985e},
	{kTextCashReply, 0x698d6},
	{kTextQuiet, 0x69908},
	{kTextClearing, 0x69940},
	{kTextTrampMoney, 0x699ea},
	{kTextBeerOrb, 0x69a2e},
	{kTextPerfumeMagazine, 0x69b1e},
	{kTextTrampCamera, 0x69c74},
	{kTextUndercover, 0x69ca6},
	{kTextTrampRefusal, 0x69cd0},
	{kTextPruneBush, 0x69d0a},

	// Woods
	{kTextDarkWoods, 0x69d6e},
	{kTextCouple, 0x69d9a},
	{kTextFindLog, 0x69ea8},
	{kTextCoupleRefusal, 0x69efe},
	{kTextPhotographCouple, 0x69f3a},

	// Ice cream van
	{kTextIceCreamMan, 0x69faa},
	{kTextPriceReply, 0x6a0cc},
	{kTextDaughterQuest, 0x6a13e},
	{kTextFlavourReply, 0x6a21a},
	{kTextIceCreamVan, 0x6a23a},
	{kTextBehindVan, 0x6a278},
	{kTextDaughterMissing, 0x6a292},
	{kTextDaughterFound, 0x6a328},
	{kTextRefusesTalk, 0x6a3d0},
	{kTextIceCreamCost, 0x6a3ec},
	{kTextPhotosForIceCream, 0x6a40a},
	{kTextIceCreamRefusal, 0x6a4ee},

	// Roadworks
	{kTextCaretaker, 0x6a534},
	{kTextTimes, 0x6a666},
	{kTextSorryDude, 0x6a69a},
	{kTextChill, 0x6a6b6},
	{kTextRoadworks, 0x6a6f2},
	{kTextNiceDrain, 0x6a718},
	{kTextLadiesSign, 0x6a726},
	{kTextFindSmallKey, 0x6a740},
	{kTextMixerRunning, 0x6a7ae},
	{kTextMixerStopped, 0x6a816},
	{kTextEmptyShrubs, 0x6a82e},
	{kTextCouncil, 0x6a84a},
	{kTextWorking, 0x6a868},
	{kTextPagodaOrb, 0x6a882},
	{kTextNakedForm, 0x6a8a2},
	{kTextCaretakerRefusal, 0x6a8d4},
	{kTextMixerCogs, 0x6a90a},
	{kTextJamMixer, 0x6a960},

	// Ladies
	{kTextLadies, 0x6aa2c},
	{kTextFindPerfume, 0x6aa42},
	{kTextGraffitiMother, 0x6aa74},
	{kTextGraffitiSex, 0x6aad6},
	{kTextGraffitiWish, 0x6ab56},
	{kTextGraffitiMen, 0x6abfe},
	{kTextGraffitiRoses, 0x6ac56},

	// Staircase
	{kTextGoldPaint, 0x6acde},
	{kTextRedBlob, 0x6ad32},
	{kTextChineseWriting, 0x6adbc},
	{kTextLionStatue, 0x6ae0a},
	{kTextPainting, 0x6ae70},
	{kTextBanister, 0x6aec2},
	{kTextStaircase, 0x6aefe},
	{kTextPlaceOrb, 0x6af68},

	// Office
	{kTextOffice, 0x6afc4},
	{kTextPlasticPlant, 0x6aff4},
	{kTextCalendar, 0x6b010},
	{kTextFilingCabinet, 0x6b078},
	{kTextDesk, 0x6b098},
	{kTextDrawer, 0x6b0fa},
	{kTextOfficeClue, 0x6b136},
	{kTextFan, 0x6b174},
	{kTextFindPass, 0x6b1a8},
	{kTextPoke, 0x6b218},
	{kTextPickLock, 0x6b256},

	// Funland gate
	{kTextGuard, 0x6b29a},
	{kTextGuardUniform, 0x6b41e},
	{kTextGuardNo, 0x6b464},
	{kTextGuardThanks, 0x6b47a},
	{kTextOldStreet, 0x6b4b6},
	{kTextHouses, 0x6b51c},
	{kTextMuffins, 0x6b53c},
	{kTextToffee, 0x6b562},
	{kTextEntranceSign, 0x6b588},
	{kTextMedallionReward, 0x6b5f6},
	{kTextGuardCash, 0x6b6d0},
	{kTextGuardKey, 0x6b6fa},

	// Fairground
	{kTextLawn, 0x6b762},
	{kTextNothingInBushes, 0x6b7b2},
	{kTextCircusSign, 0x6b7cc},
	{kTextSideShow, 0x6b808},

	// Side show
	{kTextAnticlimax, 0x6b858},
	{kTextMiddleReply, 0x6b93c},
	{kTextBeardReply, 0x6b982},
	{kTextCareer, 0x6b9b4},
	{kTextSmell, 0x6ba56},
	{kTextCloakroomSign, 0x6ba82},
	{kTextAttraction, 0x6baba},
	{kTextSteakReward, 0x6bb06},
	{kTextLadyOffer, 0x6bbb8},
	{kTextLadyPumice, 0x6bbf4},
	{kTextLadyRefusal, 0x6bc92},

	// Cloakroom
	{kTextCloakroom, 0x6bcc6},
	{kTextFindBadge, 0x6bd32},
	{kTextDracula, 0x6bdaa},
	{kTextEmptyCoats, 0x6be00},
	{kTextPictureClue, 0x6be4c},
	{kTextPicture, 0x6beae},
	{kTextDoorLocked, 0x6bf04},
	{kTextLocker, 0x6bf1a},
	{kTextEmptyLocker, 0x6bf4e},
	{kTextCannotOpen, 0x6c004},

	// Circus
	{kTextRingmaster, 0x6c052},
	{kTextNoShowReply, 0x6c19a},
	{kTextNoddyReply, 0x6c26c},
	{kTextDangerReply, 0x6c32e},
	{kTextNoShow, 0x6c3e2},
	{kTextElephant, 0x6c426},
	{kTextReturnHat, 0x6c4fa},
	{kTextElephantSteak, 0x6c5c4},
	{kTextElephantSpider, 0x6c5de},
	{kTextPrickElephant, 0x6c5fa},
	{kTextShootElephant, 0x6c642},
	{kTextHitElephant, 0x6c6ce},
	{kTextElephantWood, 0x6c714},
	{kTextRingmasterRefusal, 0x6c750},

	// Menagerie
	{kTextBehindCircus, 0x6c7b6},
	{kTextSleepingLion, 0x6c7f2},
	{kTextOilBarrel, 0x6c80c},
	{kTextStepClue, 0x6c82a},
	{kTextCaravan, 0x6c878},
	{kTextCaravanLocked, 0x6c8ce},
	{kTextBear, 0x6c914},
	{kTextBearDoor, 0x6c95c},
	{kTextLion, 0x6c984},
	{kTextLionDoor, 0x6c9ee},
	{kTextFindRemote, 0x6ca24},
	{kTextOilLog, 0x6ca54},
	{kTextSoak, 0x6ca8e},
	{kTextBreakIn, 0x6cae6},
	{kTextShootBear, 0x6cb18},
	{kTextShootLion, 0x6cb98},
	{kTextPoisonLion, 0x6cc38},
	{kTextLionAttack, 0x6ccbe},
	{kTextOpenCage, 0x6cd4a},
	{kTextWasteSteak, 0x6cd8e},

	// Main street
	{kTextJenny, 0x6cdfa},
	{kTextJennyBand, 0x6cf2c},
	{kTextJennyMarch, 0x6cf66},
	{kTextJennyEntertainment, 0x6d008},
	{kTextMainStreet, 0x6d064},
	{kTextMemorabilia, 0x6d080},
	{kTextClosedSign, 0x6d0da},
	{kTextCompass, 0x6d140},
	{kTextGiftShop, 0x6d17c},
	{kTextScareJenny, 0x6d18a},
	{kTextMissingItem, 0x6d214},
	{kTextControlKey, 0x6d23e},
	{kTextJennyRefusal, 0x6d264},
	{kTextBashRolf, 0x6d280},
	{kTextForceEntry, 0x6d302},

	// Barbecue
	{kTextView, 0x6d34c},
	{kTextBush, 0x6d386},
	{kTextChairs, 0x6d394},
	{kTextCoals, 0x6d3ae},
	{kTextHotCoals, 0x6d418},
	{kTextLightFire, 0x6d470},
	{kTextDryLog, 0x6d510},
	{kTextNotHot, 0x6d5ac},
	{kTextCookSteak, 0x6d5ea},
	{kTextCooked, 0x6d654},
	{kTextCookSpider, 0x6d66c},

	// Gift shop
	{kTextAssistant, 0x6d6dc},
	{kTextAssistantSorry, 0x6d7ea},
	{kTextAssistantJob, 0x6d802},
	{kTextAssistantScale, 0x6d84c},
	{kTextShop, 0x6d874},
	{kTextShelves, 0x6d890},
	{kTextCases, 0x6d8b0},
	{kTextGifts, 0x6d8da},
	{kTextPlateOnTable, 0x6d968},
	{kTextTradeGun, 0x6d992},
	{kTextPreferGuns, 0x6da40},

	// Forest
	{kTextForest, 0x6dab0},
	{kTextFigureClue, 0x6db4e},
	{kTextTakeBlowpipe, 0x6dbb0},
	{kTextFigures, 0x6dc30},
	{kTextPlaque, 0x6dc58},
	{kTextSpider, 0x6dc8c},
	{kTextBrokenGlass, 0x6dcca},
	{kTextFreeSpider, 0x6dcf4},
	{kTextBreakGlass, 0x6dd58},
	{kTextStronger, 0x6dd92},

	// Caribbean
	{kTextCaribbean, 0x6ddf8},
	{kTextTakeKey, 0x6de68},
	{kTextSkeleton, 0x6dee6},
	{kTextChestClue, 0x6df2e},
	{kTextTreasureChest, 0x6df6a},
	{kTextWrongKey, 0x6dfb6},
	{kTextBreakLock, 0x6dfd6},
	{kTextWrongPick, 0x6e040},

	// Pirates
	{kTextPirates, 0x6e07e},
	{kTextGold, 0x6e14a},
	{kTextPirate, 0x6e166},
	{kTextPirateCrew, 0x6e18e},
	{kTextBarmaid, 0x6e1c2},
	{kTextPlateOnDisplay, 0x6e1e8},
	{kTextBarmaidAlone, 0x6e214},
	{kTextPiratesAlone, 0x6e22e},
	{kTextGluedGold, 0x6e248},

	// Tank
	{kTextPaintedRoom, 0x6e29e},
	{kTextTank, 0x6e2e4},
	{kTextSkull, 0x6e34a},
	{kTextDrainTank, 0x6e3ae},
	{kTextClang, 0x6e424},
	{kTextNoTankBolts, 0x6e42c},
	{kTextHatSkull, 0x6e458},
	{kTextDigHole, 0x6e4c4},

	// Boiler
	{kTextMachinery, 0x6e572},
	{kTextCabinet, 0x6e59e},
	{kTextCabinetOpen, 0x6e5be},
	{kTextBoiler, 0x6e5f6},
	{kTextOpenCabinet, 0x6e612},
	{kTextWrongCabinetKey, 0x6e66a},
	{kTextLockedShut, 0x6e680},
	{kTextWrongUnlockTool, 0x6e6a6},

	// Aztec
	{kTextAztec, 0x6e6e4},
	{kTextPatterns, 0x6e6fe},
	{kTextMisplacedSkull, 0x6e73a},
	{kTextSlot, 0x6e772},
	{kTextFenceClue, 0x6e7a0},
	{kTextFence, 0x6e7d0},
	{kTextSmartCard, 0x6e7da},
	{kTextDigMedallion, 0x6e81e},
	{kTextDigTiles, 0x6e91a},
	{kTextPassSlot, 0x6e94a},
	{kTextForceSlot, 0x6e97e},

	// Future
	{kTextFuture, 0x6e9ca},
	{kTextEmptyHedge, 0x6e9e4},

	// Spaceship
	{kTextSpaceship, 0x6ea1c},
	{kTextDanger, 0x6ea80},
	{kTextRayGun, 0x6eaea},
	{kTextControls, 0x6eb6c},
	{kTextCutWire, 0x6ebd6},
	{kTextPoisonDart, 0x6ec4c},
	{kTextNoBolts, 0x6eca4},
	{kTextHitSpaceship, 0x6ecc2},

	// Underwater
	{kTextUnderwater, 0x6ed22},
	{kTextRobot, 0x6ed40},
	{kTextFindSpanner, 0x6ed9c},
	{kTextRobotMoved, 0x6edc6},
	{kTextFindGoldKey, 0x6edec},
	{kTextClam, 0x6ee36},
	{kTextShark, 0x6ee5e},
	{kTextRemoteRobot, 0x6ee78},
	{kTextMoveRobot, 0x6eefa},
	{kTextRobotHigh, 0x6ef16},
	{kTextLeverClam, 0x6ef40},
	{kTextHitClam, 0x6ef82},
	{kTextSharkHigh, 0x6efaa},

	// Volcano
	{kTextVolcanic, 0x6efec},
	{kTextFindPumice, 0x6f008},

	// Prehistoric
	{kTextPrehistoric, 0x6f05a},
	{kTextDirtyDoor, 0x6f07a},
	{kTextCleanDoor, 0x6f186},
	{kTextCleanDoorway, 0x6f234},
	{kTextScrapeGrime, 0x6f2c8},
	{kTextNoLock, 0x6f32a},
	{kTextHitDoor, 0x6f362},

	// Control
	{kTextNoBadge, 0x6f400},
	{kTextOperator, 0x6f494},
	{kTextControlRoom, 0x6f586},
	{kTextComputerOff, 0x6f5b4},
	{kTextFiles, 0x6f5d2},
	{kTextUserPrompt, 0x6f65c},
	{kTextLoggedOn, 0x6f670},
	{kTextUnknownUser, 0x6f67c},
	{kTextCommandPrompt, 0x6f68e},
	{kTextTunnelOpen, 0x6f6a6},
	{kTextUnknownCommand, 0x6f6c6},
	{kTextWrongSize, 0x6f6de},
	{kTextDelicateComputer, 0x6f714},

	// Maintenance tunnel
	{kTextTunnel, 0x6f796},

	// Ark
	{kTextArk, 0x6f7dc},
	{kTextTreasureNote, 0x6f7f6},
	{kTextRevealSandwiches, 0x6f8c4},
	{kTextUnlockChest, 0x6f8f0},

	// Inventory and distance
	{kTextEmptyInventory, 0x6f922},
	{kTextPhotograph, 0x6f94a},
	{kTextLastExposure, 0x6f960},
	{kTextNoExposures, 0x6f9b8},
	{kTextRemoteIdle, 0x6f9de},
	{kTextGunIdle, 0x6fa16},
	{kTextRecoverDart, 0x6fa6c},
	{kTextHardGround, 0x6fb02},
	{kTextUseOn, 0x6fb70},

	// Recovery
	{kTextRewind, 0x6fd9c},
	{kTextMeetPolice, 0x6fe50},

	// Ending
	{kTextWon, 0x70088},
	{kTextFinalScore, 0x7019e}
};

// Each printed row has its own string record.
struct PrintRows {
	TextId id;
	uint32 offset;
	int count;
};

static const PrintRows kPrintRows[] = {
	{kTextAskPark, 0x67b76, 2},
	{kTextSmellPork, 0x6877a, 2},
	{kTextCatchCriminals, 0x687a8, 5},
	{kTextInsultFisherman, 0x6905e, 2},
	{kTextPleadPoverty, 0x693c8, 5},
	{kTextAskParcel, 0x69788, 2},
	{kTextAskFood, 0x697b2, 2},
	{kTextAskCash, 0x697da, 3},
	{kTextIceCreamPrice, 0x6a01a, 2},
	{kTextAskCredit, 0x6a054, 2},
	{kTextFlavours, 0x6a084, 3},
	{kTextHair, 0x6a59c, 2},
	{kTextAskCaretaker, 0x6a5da, 2},
	{kTextLazyCaretaker, 0x6a604, 3},
	{kTextJewellery, 0x6b37a, 2},
	{kTextGuardSandwiches, 0x6b3a8, 2},
	{kTextInsultFunland, 0x6b3d0, 3},
	{kTextMiddleFigure, 0x6b890, 2},
	{kTextFakeBeard, 0x6b8c6, 2},
	{kTextInhibitions, 0x6b8ee, 3},
	{kTextNextShow, 0x6c0e2, 2},
	{kTextAskElephant, 0x6c10c, 2},
	{kTextWar, 0x6c14a, 3},
	{kTextBand, 0x6ce78, 2},
	{kTextMarching, 0x6cea4, 2},
	{kTextEntertainment, 0x6ceda, 3},
	{kTextAskHelp, 0x6d73c, 2},
	{kTextShopWork, 0x6d762, 2},
	{kTextScale, 0x6d794, 3},
	{kTextSkullPlate, 0x6d8f6, 4},
	{kTextCompassPlate, 0x6e0d6, 4},
	{kTextComputerReady, 0x6f600, 3},
	{kTextUseCloser, 0x6fb26, 3},
	{kTextSandwiches, 0x70098, 6},
	{kTextCongratulations, 0x7014c, 3}
};

static_assert(ARRAYSIZE(kStrings) + ARRAYSIZE(kPrintRows) == kTextCount, "Incomplete Grandad 2 text catalogue");

bool GameText::load(const Common::Array<byte> &image) {
	uint32 pos = 0x65be4;
	for (int item = 1; item < kItemCount; ++item)
		if (!readStosString(image, pos, _items[item]))
			return false;

	if (pos != 0x65df6) // Score follows the last inventory record.
		return false;

	_messages.resize(kTextCount);
	for (uint i = 0; i < ARRAYSIZE(kStrings); ++i) {
		pos = kStrings[i].offset;
		if (!readStosString(image, pos, _messages[kStrings[i].id]))
			return false;
	}

	for (uint i = 0; i < ARRAYSIZE(kPrintRows); ++i) {
		const PrintRows &block = kPrintRows[i];
		const bool plate = block.id == kTextSkullPlate || block.id == kTextCompassPlate;
		Common::String &text = _messages[block.id];
		pos = block.offset;
		if (!readStosString(image, pos, text))
			return false;
		for (int line = 1; line < block.count; ++line) {
			Common::String row;
			if (!readStosString(image, pos, row))
				return false;
			// The illustrated plates place each row on a 30-column grid.
			if (plate) {
				while (text.size() < (uint)line * 30)
					text += ' ';
			} else {
				text += '\n';
			}
			text += row;
		}
	}
	return true;
}

Common::String GameText::score(int points) const {
	return Common::String::format("%s%d%s", _messages[kTextScore].c_str(), points, _messages[kTextScoreLimit].c_str());
}

} // namespace Grandad2

} // namespace Stos
