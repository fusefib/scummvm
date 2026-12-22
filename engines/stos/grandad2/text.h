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

#ifndef STOS_GRANDAD2_TEXT_H
#define STOS_GRANDAD2_TEXT_H

#include "stos/grandad2/data.h"

#include "common/array.h"
#include "common/str.h"

namespace Stos {

namespace Grandad2 {

enum TextId {
	// Actions and inventory
	kTextNothingHappens,
	kTextMoveCloser,
	kTextNothingToGet,
	kTextScore,
	kTextScoreLimit,

	// Room exits
	kTextPursuit,
	kTextArrested,
	kTextCaught,
	kTextStayInPark,
	kTextEvadeTourist,
	kTextNoTicket,
	kTextCameraTheft,

	// Menu
	kTextTalk,
	kTextGive,
	kTextLook,
	kTextUse,
	kTextGet,
	kTextInventory,
	kTextSave,
	kTextLoad,
	kTextEngine,

	// Flower beds
	kTextNiceDay,
	kTextFlowers,
	kTextDrain,
	kTextGentsSign,
	kTextWasteBin,
	kTextHedge,
	kTextFindCoin,
	kTextThrowMoney,
	kTextPassTime,
	kTextFlowerPower,
	kTextStickDrain,
	kTextTrowelDrain,
	kTextWaste,

	// Gents
	kTextGents,
	kTextUrinal,
	kTextMachine,
	kTextGraffitiSkins,
	kTextGraffitiHoliday,
	kTextGraffitiAmin,
	kTextGraffitiTip,
	kTextGraffitiGlands,
	kTextGraffitiHook,
	kTextGraffitiMonk,
	kTextGraffitiPeople,
	kTextQuentin,
	kTextYouReply,
	kTextAskSandwiches,
	kTextDismissQuentin,
	kTextAskCigarette,
	kTextQuentinSandwiches,
	kTextBeaten,
	kTextQuentinCigarette,
	kTextBrokenMachine,
	kTextMachineTrowel,
	kTextMachineStick,
	kTextMachineKey,
	kTextQuentinMoney,
	kTextQuentinTrowel,
	kTextQuentinMaggots,
	kTextQuentinMug,
	kTextQuentinBeer,
	kTextQuentinCamera,
	kTextQuentinPass,
	kTextPagodaKey,
	kTextQuentinMagazine,
	kTextQuentinPerfume,
	kTextNoThanks,

	// Park
	kTextJakeIntroduction,
	kTextJakeReply,
	kTextJakeApology,
	kTextPrettyPark,
	kTextCat,
	kTextCatMaggots,
	kTextUsedCondom,
	kTextRhododendron,
	kTextFindTrowel,
	kTextSkewerCat,
	kTextProdCat,
	kTextFillMug,
	kTextJakeMoney,
	kTextRefuseTouch,
	kTextJakeMug,
	kTextJakeBeer,
	kTextJakeCamera,
	kTextHateIceCream,
	kTextJakeMagazine,
	kTextJakeRefusal,
	kTextRefuseCarry,
	kTextCarry,

	// Park entrance
	kTextReaderIntroduction,
	kTextAskPaper,
	kTextAskMug,
	kTextReaderNo,
	kTextReaderPaper,
	kTextReaderMug,
	kTextParkEntrance,
	kTextFindGum,
	kTextReaderIgnores,
	kTextTable,
	kTextPrices,
	kTextKioskIntroduction,
	kTextYouSay,
	kTextOrderTea,
	kTextOrderPaper,
	kTextAskPark,
	kTextSoldOut,
	kTextAssistantIgnorant,
	kTextThief,
	kTextGumWet,
	kTextKioskMoney,
	kTextKioskIceCream,
	kTextNoChemicals,
	kTextKioskMug,
	kTextReaderMoney,
	kTextReaderReturnsMug,
	kTextReaderRefusal,
	kTextReachGum,
	kTextStickyStick,
	kTextDevelopFilm,
	kTextFilmPrice,
	kTextKioskRefusal,

	// Pagoda
	kTextTourist,
	kTextAskFondle,
	kTextAcceptPhoto,
	kTextTouristSandwiches,
	kTextTouristPython,
	kTextAcceptCamera,
	kTextPagoda,
	kTextWaitingTourist,
	kTextPhoneClue,
	kTextTelephone,
	kTextEmptyBushes,
	kTextLockedDoor,
	kTextWrongDoorKey,
	kTextWrongLock,
	kTextTouristMoney,
	kTextTouristBeer,
	kTextTouristOrb,
	kTextOrbDoor,
	kTextKeyDoesNotFit,
	kTextReturnCamera,
	kTextStabbed,
	kTextPhoneCoin,
	kTextPhoneKey,
	kTextUnlockDoor,
	kTextTouristRefusal,

	// Fountain
	kTextPoliceman,
	kTextComplimentUniform,
	kTextSmellPork,
	kTextCatchCriminals,
	kTextPoliceAngry,
	kTextFramed,
	kTextPoliceDismiss,
	kTextPeaceful,
	kTextRustyTap,
	kTextFindTenPence,
	kTextStatue,
	kTextFindCuffs,
	kTextTap,
	kTextWishingWell,
	kTextEmptyPond,
	kTextStickWater,
	kTextCoinOutOfReach,
	kTextNudgeCoin,
	kTextStickyCoin,
	kTextPoliceBribe,
	kTextPoliceBeer,
	kTextPoliceCamera,
	kTextMagazinePolice,
	kTextPoliceRefusal,

	// Fishing pond
	kTextFisherClue,
	kTextFisherman,
	kTextAskCatch,
	kTextAskRod,
	kTextInsultFisherman,
	kTextPoorCatch,
	kTextFisherAngry,
	kTextKeepRod,
	kTextFishingSpot,
	kTextFindStick,
	kTextFisherMoney,
	kTextFisherBait,
	kTextFisherPhotos,
	kTextFisherCold,
	kTextFisherMagazine,
	kTextTradeMaggots,
	kTextFisherRefusal,

	// Ticket office
	kTextTicketMan,
	kTextRipOff,
	kTextDemandTicket,
	kTextPleadPoverty,
	kTextAgree,
	kTextRejectDemand,
	kTextRejectPlea,
	kTextFunlandEntrance,
	kTextPoster,
	kTextRailings,
	kTextFindSecateurs,
	kTextInsufficientFare,
	kTextTicketTea,
	kTextTicketCoffee,
	kTextTicketGuard,
	kTextTicketPretty,
	kTextAcceptPass,
	kTextTicketRefusal,

	// Clearing
	kTextTramp,
	kTextAskParcel,
	kTextAskFood,
	kTextAskCash,
	kTextParcelReply,
	kTextFoodReply,
	kTextCashReply,
	kTextQuiet,
	kTextClearing,
	kTextTrampMoney,
	kTextBeerOrb,
	kTextPerfumeMagazine,
	kTextTrampCamera,
	kTextUndercover,
	kTextTrampRefusal,
	kTextPruneBush,

	// Woods
	kTextDarkWoods,
	kTextCouple,
	kTextFindLog,
	kTextCoupleRefusal,
	kTextPhotographCouple,

	// Ice cream van
	kTextIceCreamMan,
	kTextIceCreamPrice,
	kTextAskCredit,
	kTextFlavours,
	kTextPriceReply,
	kTextDaughterQuest,
	kTextFlavourReply,
	kTextIceCreamVan,
	kTextBehindVan,
	kTextDaughterMissing,
	kTextDaughterFound,
	kTextRefusesTalk,
	kTextIceCreamCost,
	kTextPhotosForIceCream,
	kTextIceCreamRefusal,

	// Roadworks
	kTextCaretaker,
	kTextHair,
	kTextAskCaretaker,
	kTextLazyCaretaker,
	kTextTimes,
	kTextSorryDude,
	kTextChill,
	kTextRoadworks,
	kTextNiceDrain,
	kTextLadiesSign,
	kTextFindSmallKey,
	kTextMixerRunning,
	kTextMixerStopped,
	kTextEmptyShrubs,
	kTextCouncil,
	kTextWorking,
	kTextPagodaOrb,
	kTextNakedForm,
	kTextCaretakerRefusal,
	kTextMixerCogs,
	kTextJamMixer,

	// Ladies
	kTextLadies,
	kTextFindPerfume,
	kTextGraffitiMother,
	kTextGraffitiSex,
	kTextGraffitiWish,
	kTextGraffitiMen,
	kTextGraffitiRoses,

	// Staircase
	kTextGoldPaint,
	kTextRedBlob,
	kTextChineseWriting,
	kTextLionStatue,
	kTextPainting,
	kTextBanister,
	kTextStaircase,
	kTextPlaceOrb,

	// Office
	kTextOffice,
	kTextPlasticPlant,
	kTextCalendar,
	kTextFilingCabinet,
	kTextDesk,
	kTextDrawer,
	kTextOfficeClue,
	kTextFan,
	kTextFindPass,
	kTextPoke,
	kTextPickLock,

	// Funland gate
	kTextGuard,
	kTextJewellery,
	kTextGuardSandwiches,
	kTextInsultFunland,
	kTextGuardUniform,
	kTextGuardNo,
	kTextGuardThanks,
	kTextOldStreet,
	kTextHouses,
	kTextMuffins,
	kTextToffee,
	kTextEntranceSign,
	kTextMedallionReward,
	kTextGuardCash,
	kTextGuardKey,

	// Fairground
	kTextLawn,
	kTextNothingInBushes,
	kTextCircusSign,
	kTextSideShow,

	// Side show
	kTextAnticlimax,
	kTextMiddleFigure,
	kTextFakeBeard,
	kTextInhibitions,
	kTextMiddleReply,
	kTextBeardReply,
	kTextCareer,
	kTextSmell,
	kTextCloakroomSign,
	kTextAttraction,
	kTextSteakReward,
	kTextLadyOffer,
	kTextLadyPumice,
	kTextLadyRefusal,

	// Cloakroom
	kTextCloakroom,
	kTextFindBadge,
	kTextDracula,
	kTextEmptyCoats,
	kTextPictureClue,
	kTextPicture,
	kTextDoorLocked,
	kTextLocker,
	kTextEmptyLocker,
	kTextCannotOpen,

	// Circus
	kTextRingmaster,
	kTextNextShow,
	kTextAskElephant,
	kTextWar,
	kTextNoShowReply,
	kTextNoddyReply,
	kTextDangerReply,
	kTextNoShow,
	kTextElephant,
	kTextReturnHat,
	kTextElephantSteak,
	kTextElephantSpider,
	kTextPrickElephant,
	kTextShootElephant,
	kTextHitElephant,
	kTextElephantWood,
	kTextRingmasterRefusal,

	// Menagerie
	kTextBehindCircus,
	kTextSleepingLion,
	kTextOilBarrel,
	kTextStepClue,
	kTextCaravan,
	kTextCaravanLocked,
	kTextBear,
	kTextBearDoor,
	kTextLion,
	kTextLionDoor,
	kTextFindRemote,
	kTextOilLog,
	kTextSoak,
	kTextBreakIn,
	kTextShootBear,
	kTextShootLion,
	kTextPoisonLion,
	kTextLionAttack,
	kTextOpenCage,
	kTextWasteSteak,

	// Main street
	kTextJenny,
	kTextBand,
	kTextMarching,
	kTextEntertainment,
	kTextJennyBand,
	kTextJennyMarch,
	kTextJennyEntertainment,
	kTextMainStreet,
	kTextMemorabilia,
	kTextClosedSign,
	kTextCompass,
	kTextGiftShop,
	kTextScareJenny,
	kTextMissingItem,
	kTextControlKey,
	kTextJennyRefusal,
	kTextBashRolf,
	kTextForceEntry,

	// Barbecue
	kTextView,
	kTextBush,
	kTextChairs,
	kTextCoals,
	kTextHotCoals,
	kTextLightFire,
	kTextDryLog,
	kTextNotHot,
	kTextCookSteak,
	kTextCooked,
	kTextCookSpider,

	// Gift shop
	kTextAssistant,
	kTextAskHelp,
	kTextShopWork,
	kTextScale,
	kTextAssistantSorry,
	kTextAssistantJob,
	kTextAssistantScale,
	kTextShop,
	kTextShelves,
	kTextCases,
	kTextGifts,
	kTextSkullPlate,
	kTextPlateOnTable,
	kTextTradeGun,
	kTextPreferGuns,

	// Forest
	kTextForest,
	kTextFigureClue,
	kTextTakeBlowpipe,
	kTextFigures,
	kTextPlaque,
	kTextSpider,
	kTextBrokenGlass,
	kTextFreeSpider,
	kTextBreakGlass,
	kTextStronger,

	// Caribbean
	kTextCaribbean,
	kTextTakeKey,
	kTextSkeleton,
	kTextChestClue,
	kTextTreasureChest,
	kTextWrongKey,
	kTextBreakLock,
	kTextWrongPick,

	// Pirates
	kTextPirates,
	kTextCompassPlate,
	kTextGold,
	kTextPirate,
	kTextPirateCrew,
	kTextBarmaid,
	kTextPlateOnDisplay,
	kTextBarmaidAlone,
	kTextPiratesAlone,
	kTextGluedGold,

	// Tank
	kTextPaintedRoom,
	kTextTank,
	kTextSkull,
	kTextDrainTank,
	kTextClang,
	kTextNoTankBolts,
	kTextHatSkull,
	kTextDigHole,

	// Boiler
	kTextMachinery,
	kTextCabinet,
	kTextCabinetOpen,
	kTextBoiler,
	kTextOpenCabinet,
	kTextWrongCabinetKey,
	kTextLockedShut,
	kTextWrongUnlockTool,

	// Aztec
	kTextAztec,
	kTextPatterns,
	kTextMisplacedSkull,
	kTextSlot,
	kTextFenceClue,
	kTextFence,
	kTextSmartCard,
	kTextDigMedallion,
	kTextDigTiles,
	kTextPassSlot,
	kTextForceSlot,

	// Future
	kTextFuture,
	kTextEmptyHedge,

	// Spaceship
	kTextSpaceship,
	kTextDanger,
	kTextRayGun,
	kTextControls,
	kTextCutWire,
	kTextPoisonDart,
	kTextNoBolts,
	kTextHitSpaceship,

	// Underwater
	kTextUnderwater,
	kTextRobot,
	kTextFindSpanner,
	kTextRobotMoved,
	kTextFindGoldKey,
	kTextClam,
	kTextShark,
	kTextRemoteRobot,
	kTextMoveRobot,
	kTextRobotHigh,
	kTextLeverClam,
	kTextHitClam,
	kTextSharkHigh,

	// Volcano
	kTextVolcanic,
	kTextFindPumice,

	// Prehistoric
	kTextPrehistoric,
	kTextDirtyDoor,
	kTextCleanDoor,
	kTextCleanDoorway,
	kTextScrapeGrime,
	kTextNoLock,
	kTextHitDoor,

	// Control
	kTextNoBadge,
	kTextOperator,
	kTextControlRoom,
	kTextComputerOff,
	kTextFiles,
	kTextComputerReady,
	kTextUserPrompt,
	kTextLoggedOn,
	kTextUnknownUser,
	kTextCommandPrompt,
	kTextTunnelOpen,
	kTextUnknownCommand,
	kTextWrongSize,
	kTextDelicateComputer,

	// Maintenance tunnel
	kTextTunnel,

	// Ark
	kTextArk,
	kTextTreasureNote,
	kTextRevealSandwiches,
	kTextUnlockChest,

	// Inventory and distance
	kTextEmptyInventory,
	kTextPhotograph,
	kTextLastExposure,
	kTextNoExposures,
	kTextRemoteIdle,
	kTextGunIdle,
	kTextRecoverDart,
	kTextHardGround,
	kTextUseCloser,
	kTextUseOn,

	// Recovery
	kTextRewind,
	kTextMeetPolice,

	// Ending
	kTextWon,
	kTextSandwiches,
	kTextCongratulations,
	kTextFinalScore,

	kTextTitlePrompt,
	kTextCount
};

class GameText {
public:
	bool load(const Common::Array<byte> &image);
	const Common::String &operator[](TextId id) const { return _messages[id]; }
	const Common::String &itemName(int item) const { return _items[item]; }
	Common::String score(int points) const;

private:
	Common::String _items[kItemCount];
	Common::Array<Common::String> _messages;
};

} // namespace Grandad2

} // namespace Stos

#endif // STOS_GRANDAD2_TEXT_H
