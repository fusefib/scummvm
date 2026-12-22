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

#include "stos/grandad1/text.h"

#include "common/endian.h"
#include "common/util.h"

namespace Stos {

namespace Grandad1 {

// Offsets include the TOS header of the unpacked GRANDAD.PRG.
// SAY splits one record into 30-column rows. PRINT and CENTRE use one
// record per line, with separate fragments around variable values.
static const byte kSay = 0;

struct ProgramText {
	TextId id;
	uint32 offset;
	byte printLines;
};

static const ProgramText kProgramText[] = {
	{kTextDoorOpen, 0x45bf0, kSay},
	{kTextGetCloser, 0x45c04, kSay},
	{kTextBallBounces, 0x45dbe, kSay},
	{kTextNothingHappens, 0x45dd6, kSay},
	{kTextDoorLocked, 0x45bda, kSay},
	{kTextWrongDoorKey, 0x45c76, kSay},
	{kTextBehindDoor, 0x464a6, kSay},
	{kTextElectricShock, 0x465fc, 3},

	{kTextFrontGarden, 0x45e00, kSay},
	{kTextClimbingPlant, 0x46080, kSay},
	{kTextRailings, 0x45e1c, kSay},
	{kTextGardenFence, 0x45e6a, kSay},
	{kTextShrub, 0x45eb4, kSay},
	{kTextTrowelInShrub, 0x46024, kSay},
	{kTextFlowerbeds, 0x45ee4, kSay},
	{kTextChildAsksForBall, 0x46118, kSay},
	{kTextChildOfferBall, 0x461ac, 2},
	{kTextChildRefuseBall, 0x461d4, 1},
	{kTextChildAskAboutVest, 0x461e2, 2},
	{kTextDrainpipe, 0x45f32, kSay},
	{kTextDrainpipeNote, 0x45f48, kSay},
	{kTextNoWeeding, 0x46376, kSay},
	{kTextChildTakesBall, 0x46210, kSay},
	{kTextChildLeavesBall, 0x46260, kSay},
	{kTextChildVestReply, 0x462ce, kSay},

	{kTextEntranceHall, 0x459b6, kSay},
	{kTextGrandfatherClock, 0x459d2, kSay},
	{kTextHallPicture, 0x45b68, kSay},
	{kTextHallCurtains, 0x45a16, kSay},
	{kTextWallGap, 0x45a72, kSay},
	{kTextPlainWall, 0x45b30, kSay},
	{kTextDustyKeyFits, 0x45c4a, kSay},
	{kTextShinyKeyFits, 0x45cb6, kSay},
	{kTextProdClockWithWire, 0x45d30, kSay},
	{kTextProdClockWithTrowel, 0x45d7a, kSay},
	{kTextHookShinyKey, 0x45ce2, kSay},

	{kTextElectricityCupboard, 0x46402, kSay},
	{kTextPowerSwitch, 0x46440, kSay},
	{kTextElectricityMeter, 0x46492, kSay},
	{kTextFuseBoxTable, 0x464d0, kSay},
	{kTextBrokenFuse, 0x46542, kSay},
	{kTextEmptySocket, 0x465c8, kSay},
	{kTextRemoveBrokenFuse, 0x4668e, kSay},
	{kTextInsertSpareFuse, 0x466e6, kSay},
	{kTextRemoveFuseFirst, 0x46718, kSay},

	{kTextSculptureHall, 0x46774, kSay},
	{kTextSculpture, 0x467ca, kSay},
	{kTextBallInSculpture, 0x46922, kSay},
	{kTextTarnishedKeyFits, 0x46a0e, kSay},
	{kTextPickDoorLock, 0x46b14, kSay},
	{kTextWireTooShortForTube, 0x46a7a, kSay},
	{kTextTrowelTooWide, 0x46ac4, kSay},
	{kTextLiftHall, 0x46bbe, kSay},
	{kTextAutomaticLift, 0x46c74, kSay},
	{kTextManualLift, 0x46cce, kSay},
	{kTextTap, 0x46d26, kSay},
	{kTextLiftShaft, 0x46d4a, kSay},
	{kTextLiftCurtains, 0x46e06, kSay},
	{kTextBucketInBarrel, 0x4709e, kSay},
	{kTextWireInTap, 0x47120, kSay},
	{kTextButterOnTap, 0x47146, kSay},
	{kTextFillBucket, 0x46e9e, kSay},
	{kTextTapDry, 0x46ed4, kSay},
	{kTextLiftCreaks, 0x46f1c, kSay},
	{kTextLiftLurches, 0x46f70, kSay},
	{kTextLiftDescends, 0x46ff8, kSay},

	{kTextKitchen, 0x47198, kSay},
	{kTextOven, 0x471ae, kSay},
	{kTextKitchenSink, 0x471dc, kSay},
	{kTextKitchenWindow, 0x471f8, kSay},
	{kTextEmptyCupboard, 0x47236, kSay},
	{kTextFridge, 0x4724e, kSay},
	{kTextWashingMachine, 0x4727e, kSay},
	{kTextSmallKeyFits, 0x47338, kSay},
	{kTextCannotPickLock, 0x47364, kSay},
	{kTextLargeKeyFits, 0x473b4, kSay},
	{kTextKitchenTapDry, 0x473e0, kSay},
	{kTextLarder, 0x47434, kSay},
	{kTextClothesPile, 0x4745e, kSay},
	{kTextLarderShelf, 0x474b6, kSay},
	{kTextKeyBehindDoor, 0x47520, kSay},
	{kTextHairpinBox, 0x47558, kSay},
	{kTextWireOutOfReach, 0x475da, kSay},

	{kTextLounge, 0x4762a, kSay},
	{kTextBeadleBook, 0x47640, kSay},
	{kTextTornBook, 0x476a6, kSay},
	{kTextRaynerBook, 0x4774e, kSay},
	{kTextRunnystoolBook, 0x477b4, kSay},
	{kTextShedSecurityBook, 0x47820, kSay},
	{kTextSexBook, 0x478f4, kSay},
	{kTextCookeryBook, 0x4798c, kSay},
	{kTextDonovanBook, 0x479f8, kSay},
	{kTextSettee, 0x47aa4, kSay},
	{kTextCoffeeTable, 0x47af4, kSay},
	{kTextTearBookCover, 0x47b78, kSay},

	{kTextConservatory, 0x47c4a, kSay},
	{kTextPottedShrub, 0x47ca0, kSay},
	{kTextBasketNote, 0x47ce6, kSay},
	{kTextBasketClue, 0x47da4, kSay},
	{kTextHangingBaskets, 0x47e46, kSay},

	{kTextBackGarden, 0x47ee6, kSay},
	{kTextPond, 0x47f04, kSay},
	{kTextEdenGnome, 0x47f52, kSay},
	{kTextAdamGnome, 0x47f9e, kSay},
	{kTextEveGnome, 0x47fea, kSay},
	{kTextSilverBirch, 0x48036, kSay},
	{kTextDaffodils, 0x48090, kSay},
	{kTextDaffodilNote, 0x480a4, kSay},
	{kTextShedDoorOpen, 0x480f6, kSay},
	{kTextShedPadlock, 0x4810a, kSay},
	{kTextDigUpKey, 0x48738, kSay},
	{kTextDigEmptyHole, 0x48786, kSay},
	{kTextDigUpNote, 0x487d6, kSay},
	{kTextWrongPadlockKey, 0x48828, kSay},
	{kTextUnlockShed, 0x48850, kSay},
	{kTextGardenShed, 0x488b0, kSay},
	{kTextStraw, 0x488ca, kSay},
	{kTextDeckchair, 0x488f8, kSay},
	{kTextBroom, 0x48948, kSay},
	{kTextRedBucket, 0x489a0, kSay},
	{kTextShedFire, 0x48a28, kSay},

	{kTextLucyAsksForButter, 0x48140, kSay},
	{kTextLucyRefuseButter, 0x4824c, 3},
	{kTextLucyGiveButter, 0x48294, 2},
	{kTextLucyMakeOffer, 0x482ca, 2},
	{kTextLucyGreeting, 0x4854a, kSay},
	{kTextLucyAskHowSheIs, 0x4858e, 1},
	{kTextLucyAskAboutBoil, 0x485a2, 3},
	{kTextLucyAskForWater, 0x485ec, 2},
	{kTextLucyRebuffed, 0x48300, kSay},
	{kTextLucyThanks, 0x48394, kSay},
	{kTextLucyEnding, 0x48474, 9},
	{kTextLucyFine, 0x4862c, kSay},
	{kTextLucyDeclines, 0x48640, kSay},
	{kTextLucyFillsBucket, 0x4867c, kSay},
	{kTextLucyAcceptsOffer, 0x48412, kSay},
	{kTextLucyAsideFirst, 0x48200, 1},
	{kTextLucyAsideSecond, 0x48220, 1},

	{kTextTorchInBarrel, 0x490e0, kSay},
	{kTextKnifeInBarrel, 0x4910c, kSay},
	{kTextDrillInBarrel, 0x49138, kSay},
	{kTextPliersInBarrel, 0x4916a, kSay},
	{kTextBatteryInBarrel, 0x491b0, kSay},
	{kTextLighterEmpty, 0x49034, kSay},
	{kTextMazeDark, 0x490aa, kSay},
	{kTextEmptyBarrel, 0x491e4, kSay},
	{kTextMazeRoom, 0x490c4, kSay},
	{kTextLightLighter, 0x49240, kSay},
	{kTextTurnOnTorch, 0x4925c, kSay},
	{kTextTorchAlreadyLit, 0x49274, kSay},

	{kTextCellar, 0x48b16, kSay},
	{kTextGrate, 0x48b58, kSay},
	{kTextSecurityLock, 0x48b94, kSay},
	{kTextCellarLift, 0x48bb0, kSay},
	{kTextCounterweight, 0x48be6, kSay},
	{kTextLookThroughGrate, 0x48d9c, kSay},
	{kTextBurnSacks, 0x48e0e, kSay},
	{kTextDrillSacks, 0x48ece, kSay},
	{kTextBucketInCellarBarrel, 0x48fa0, kSay},
	{kTextLiftArrival, 0x48aae, 6},
	{kTextSecurityPrompt, 0x48c4c, kSay},
	{kTextCutSack, 0x48e4a, kSay},
	{kTextDrillBarrel, 0x48f34, kSay},
	{kTextCorrectCode, 0x48cf6, 2},
	{kTextIncorrectCode, 0x48d20, 2},

	{kTextLanding, 0x492d2, kSay},
	{kTextOperaHousePoster, 0x4930c, kSay},
	{kTextNormaRolsenPoster, 0x49338, kSay},
	{kTextAlpsPoster, 0x4937e, kSay},
	{kTextLandingWindow, 0x4939e, kSay},
	{kTextLooseFloorboard, 0x493de, kSay},
	{kTextPaintingSecondNote, 0x49628, kSay},
	{kTextShagsPainting, 0x4977c, kSay},
	{kTextOldKeyFits, 0x4982e, kSay},
	{kTextWrongLockKey, 0x49854, kSay},
	{kTextWobblyBitsPainting, 0x49910, kSay},
	{kTextVoiceBehindDoor, 0x4997a, kSay},
	{kTextDullKeyFits, 0x49a64, kSay},
	{kTextPaintingNote, 0x49560, kSay},
	{kTextPainting, 0x494de, kSay},
	{kTextMainHallNoise, 0x4989e, kSay},
	{kTextMainHall, 0x494c6, kSay},

	{kTextKeyInKeyhole, 0x49b56, kSay},
	{kTextKeyholeBlocked, 0x49c18, kSay},
	{kTextSlideMagazine, 0x49dc8, kSay},
	{kTextRecoverYellowKey, 0x49df8, kSay},
	{kTextYellowKeyFits, 0x49ed0, kSay},
	{kTextWireInKeyhole, 0x49efa, kSay},
	{kTextPliersInKeyhole, 0x49f3e, kSay},
	{kTextKnifeInKeyhole, 0x49f94, kSay},
	{kTextDrillInKeyhole, 0x49fea, kSay},
	{kTextPanelledHall, 0x4a06a, kSay},
	{kTextPanelHole, 0x4a0ae, kSay},
	{kTextSoapyPanelHole, 0x4a0f0, kSay},
	{kTextHallWindow, 0x4a166, kSay},
	{kTextBlackKeyFits, 0x4a20a, kSay},
	{kTextWrongPanelTool, 0x4a236, kSay},
	{kTextSpannerStuck, 0x4a288, kSay},
	{kTextSoapInHole, 0x4a2da, kSay},
	{kTextGoldKeyUnderPlant, 0x49ae6, kSay},
	{kTextRubberPlant, 0x49acc, kSay},
	{kTextLoseKeyThroughDoor, 0x49c92, kSay},
	{kTextPanelClicks, 0x4a300, kSay},
	{kTextPanelOpens, 0x4a362, kSay},

	{kTextBedroom, 0x4a424, kSay},
	{kTextBedroomBin, 0x4a43c, kSay},
	{kTextBedroomDoorClue, 0x4a478, kSay},
	{kTextMagazinesUnderBed, 0x4a4fa, kSay},
	{kTextBedroomDrawers, 0x4a550, kSay},
	{kTextBedroomWindow, 0x4a60e, kSay},
	{kTextMadeBed, 0x4a6b6, kSay},
	{kTextWardrobe, 0x4a6d4, kSay},
	{kTextPhotoKey, 0x4a766, kSay},
	{kTextGreyKeyFits, 0x4a7b0, kSay},
	{kTextBedroomCupboard, 0x4a800, kSay},
	{kTextCupboardDoorClue, 0x4a820, kSay},
	{kTextDressingGown, 0x4a858, kSay},
	{kTextHeavyChestLocked, 0x4a8bc, kSay},
	{kTextHeavyChestUnlocked, 0x4a8e6, kSay},
	{kTextHeavyChestOpen, 0x4a96c, kSay},
	{kTextHeavyChestEmpty, 0x4a9ae, kSay},
	{kTextMice, 0x4a9e4, kSay},
	{kTextUnlockHeavyChest, 0x4aa38, kSay},
	{kTextTorchInMousehole, 0x4ab28, kSay},
	{kTextPropChest, 0x4aac6, kSay},

	{kTextShowerRoom, 0x4abae, kSay},
	{kTextShowerSink, 0x4abdc, kSay},
	{kTextShower, 0x4ac00, kSay},
	{kTextPlugHole, 0x4ac38, kSay},
	{kTextTowel, 0x4ac72, kSay},
	{kTextShowerTapDry, 0x4acd6, kSay},
	{kTextSpareBedroom, 0x4ad38, kSay},
	{kTextRope, 0x4adda, kSay},
	{kTextBoxWithKey, 0x4ae84, kSay},
	{kTextSunlight, 0x4aea8, kSay},
	{kTextSnowPainting, 0x4aede, kSay},
	{kTextHighBox, 0x4af54, kSay},
	{kTextGlassesInShade, 0x4b082, kSay},
	{kTextBluntKnife, 0x4b12e, kSay},
	{kTextSoapOnRope, 0x4b158, kSay},
	{kTextWhiteKeyFits, 0x4b23c, kSay},
	{kTextBurnRope, 0x4afd0, kSay},

	{kTextToiletRoom, 0x4b276, kSay},
	{kTextWasteBasket, 0x4b286, kSay},
	{kTextToiletSink, 0x4b2f8, kSay},
	{kTextToiletTapDry, 0x4b95c, kSay},
	{kTextToilet, 0x4b32c, kSay},
	{kTextNurseComplaint, 0x4b346, kSay},
	{kTextNurseInsult, 0x4b520, 3},
	{kTextNurseApologize, 0x4b574, 3},
	{kTextNurseAskAboutVest, 0x4b5ca, 1},
	{kTextNurseLeaving, 0x4b754, kSay},
	{kTextNurseDismiss, 0x4b79c, 1},
	{kTextNurseMakeOffer, 0x4b7b0, 3},
	{kTextNurseAskAgain, 0x4b7fc, 2},
	{kTextNurseEnding, 0x4b5ee, kSay},
	{kTextNurseAcceptsApology, 0x4b6f0, kSay},
	{kTextNurseGoodbye, 0x4b82c, kSay},
	{kTextNurseDeclines, 0x4b83e, kSay},
	{kTextNurseVestClue, 0x4b878, kSay},
	{kTextNurseAsideFirst, 0x4b4c0, 1},
	{kTextNurseAsideSecond, 0x4b4e0, 1},
	{kTextNurseAsideThird, 0x4b500, 1},
	{kTextYouSay, 0x4b790, 1},

	{kTextClothesCupboard, 0x4b9be, kSay},
	{kTextMustyShirt, 0x4b9da, kSay},
	{kTextOldShirt, 0x4b9fa, kSay},
	{kTextAnotherShirt, 0x4ba20, kSay},
	{kTextHawaiianShirt, 0x4ba30, kSay},
	{kTextSpringSwitch, 0x4ba74, kSay},
	{kTextTapedSwitch, 0x4bada, kSay},
	{kTextOveralls, 0x4bb1a, kSay},
	{kTextTapeSwitch, 0x4bbf2, kSay},
	{kTextSecretRoom, 0x4bd1a, kSay},
	{kTextVestChestLocked, 0x4bd34, kSay},
	{kTextTreasureHuntNote, 0x4bd4c, kSay},
	{kTextVestInChest, 0x4be14, kSay},
	{kTextUnlockVestChest, 0x4be8c, kSay},

	{kTextWearGlasses, 0x4c16e, kSay},
	{kTextWearUnderpants, 0x4c220, kSay},
	{kTextReadMagazines, 0x4c284, kSay},
	{kTextUseTissue, 0x4c298, kSay},
	{kTextUseLighter, 0x4c304, kSay},
	{kTextUseCloserPrefix, 0x4c3a8, 3},
	{kTextUseCloserSuffix, 0x4c3f2, 1},
	{kTextReplaceBattery, 0x4c37c, kSay},
	{kTextAutomaticBattery, 0x4c67e, kSay},
	{kTextBatteryFlat, 0x4c61e, kSay},
	{kTextNothingToGetFirst, 0x4c118, 1},
	{kTextNothingToGetSecond, 0x4c128, 1},
	{kTextEmptyInventory, 0x4c146, 1},

	{kTextPlot, 0x4bee0, 2},
	{kTextEnding, 0x4c6d6, 2},
	{kTextScorePrefix, 0x4594a, 1},
	{kTextScoreSuffix, 0x45952, 1},
	{kTextEndingHeading, 0x4c6cc, 1},
	{kTextPlotHeading, 0x4bed6, 1},
	{kTextThanksForPlaying, 0x4c8ae, 1},
	{kTextYouReply, 0x4619e, 1},
};

static bool readString(const Common::Array<byte> &image, uint32 &pos, Common::String &text) {
	if (pos > image.size() || image.size() - pos < 2)
		return false;
	const uint length = READ_BE_UINT16(image.data() + pos);
	pos += 2;
	const uint paddedLength = (length + 1) & ~1U;
	if (!length || paddedLength > image.size() - pos || memchr(image.data() + pos, 0, length))
		return false;
	text = Common::String((const char *)image.data() + pos, length);
	pos += paddedLength;
	return true;
}

bool GameText::load(const Common::Array<byte> &image) {
	uint32 pos = 0x45788;
	for (int item = kItemDustyKey; item < kItemCount; ++item) {
		if (!readString(image, pos, _itemNames[item]))
			return false;
	}

	pos = 0x45964;
	for (int verb = 0; verb < ARRAYSIZE(_verbNames); ++verb) {
		if (!readString(image, pos, _verbNames[verb]))
			return false;
	}

	_messages.resize(kTextCount);
	// Generic LOOK fallback with no known counterpart in GRANDAD.PRG.
	_messages[kTextNothingUnusual] = "You see nothing unusual.";

	for (int i = 0; i < ARRAYSIZE(kProgramText); ++i) {
		const ProgramText &entry = kProgramText[i];
		pos = entry.offset;
		Common::String &text = _messages[entry.id];
		if (!readString(image, pos, text))
			return false;

		// Restore the two overwritten rows in the shorter executable.
		if (entry.id == kTextSecurityPrompt && text.size() == 167 && text.contains("ClockWork Orange/ICS"))
			text.replace(90, 60, "only available from Ian Scott.(See title screen).           ");

		if (entry.printLines == kSay) {
			// Two words can meet across a row boundary without a space.
			for (uint split = 30; split < text.size(); split += 31)
				text.insertChar('\n', split);
			continue;
		}
		for (int line = 1; line < entry.printLines; ++line) {
			Common::String next;
			if (!readString(image, pos, next))
				return false;
			text += '\n';
			text += next;
		}
	}

	return true;
}

} // namespace Grandad1

} // namespace Stos
