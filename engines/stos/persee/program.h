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

#ifndef STOS_PERSEE_PROGRAM_H
#define STOS_PERSEE_PROGRAM_H

#include "stos/shared/resources/program_file.h"

namespace Stos {

namespace Persee {

class Translation;

enum PictureId {
	kNoPicture = -2, kKeepPicture,
	kPictureA, kPictureB1, kPictureC, kPictureCL, kPictureD, kPictureF, kPictureGR,
	kPictureM, kPictureM3, kPictureMO, kPictureP0, kPictureP1, kPictureP2, kPictureP3,
	kPictureP4, kPictureP5, kPictureP6, kPictureP7, kPictureP8, kPictureP9, kPictureP10,
	kPictureP11, kPictureP14, kPictureP17, kPicturePE, kPictureST, kPictureCount
};

PictureId findPicture(const Common::String &prefix);
const char *picturePrefix(PictureId picture);

enum Phrase {
	kVocabulary, kPrompt, kShortcuts, kMissingExit, kVictoryText, kWildFlowers,
	kGoatHere, kGo, kNorth, kSouth, kEast, kWest,
	kNorthEast, kNorthWest, kSouthWest, kSouthEast, kResumeSong, kSilence,
	kNoExits, kScoreText, kPeople, kInventory, kSpring, kGuard,
	kVisitHouse, kClimbPath, kLever, kFly, kRidePegasus, kBreakDoor,
	kWait, kEat, kTakeFlowers, kSeeFlowers, kSeeWoman, kSeeGirl,
	kTakeGoat, kSeeApple, kTravelNorth, kTravelSouth, kTravelEast, kTravelWest,
	kAskDirection, kRestart, kFollowGirl, kGreet, kExitSeparator, kExitNE,
	kExitSW, kExitSE, kExitNW, kZeus, kExamine, kCallAthena,
	kTryAgain, kGirlTrap, kLeaveTrap, kTakeMirror, kLookAt, kDropMirror,
	kThrow, kQuitPrompt, kDeathPrompt, kAthenaLimit, kAthenaVisit,
	kSacrificeGoat, kNegateReply, kHead, kAvoidLooking, kFlyAfterTrade, kFlyAfterRefusal,
	kPhraseCount
};

struct Reply {
	Common::String pattern;
	int32 destination;

	Reply() : destination(0) {}
};

enum SceneId {
	kWashedAshore = 94,
	kSeaCurrent = 98,
	kForest = 100,
	kBlindWoman = 200,
	kPlateau = 695,
	kGrove = 777,
	kHouseDoor = 778,
	kLockedDoor = 779,
	kEmptyHouse = 786,
	kKeyInLock = 787,
	kStuckDoor = 788,
	kStuckKey = 789,
	kHermesTemple = 793,
	kHermesPleased = 794,
	kMountainPath = 795,
	kBoulder = 797,
	kSpringWater = 799,
	kGuardAtDoor = 800,
	kMoveBoulder = 960,
	kAratavaros = 1000,
	kHilltop = 1600,
	kDesertEntrance = 1700,
	kDesertCrossing = 1800,
	kBehindWall = 2050,
	kGraeae = 2100,
	kSandalsReceived = 2500,
	kGraeaePleased = 2600,
	kGraeaeSilent = 2650,
	kGraeaeDirections = 2800,
	kTakeOff = 2895,
	kFlyingSouth = 2900,
	kAndromedaMirror = 4300,
	kGorgonIsland = 5000,
	kTurnedToStone = 5100,
	kMedusaGaze = 5300,
	kGorgonsAwake = 5500,
	kSeaMonster = 6400,
	kSwallowed = 6500,
	kSeriphosVictory = 7300
};

struct Scene {
	enum Type { kLocation = 'D', kDeath = '+', kVictory = '*' };

	uint16 id;
	Type type;
	Common::Array<Common::String> text;
	Common::String description;
	PictureId picture;
	int32 exits[4]; // North, south, east, west.
	Common::Array<Reply> replies;
	int32 fallback;

	Scene() : id(0), type(kLocation), picture(kNoPicture), fallback(0) {
		for (uint i = 0; i < 4; ++i)
			exits[i] = 0;
	}
};

class Program {
public:
	Program() : _languageCode("fr"), _answer(0) {
		memset(_scenePictures, 0, sizeof(_scenePictures));
	}
	bool load(const StosProgramFile &source, Common::String *error = nullptr,
	          const Translation *translation = nullptr, Common::String *intro = nullptr);
	const Scene *scene(int32 id) const;
	bool usesPicture(PictureId picture) const {
		return picture >= 0 && picture < kPictureCount && _scenePictures[picture];
	}
	Common::String word(Phrase phrase, uint index = 0) const {
		return index < _phrases[phrase].size() ? _phrases[phrase][index] : Common::String();
	}
	const Common::String &languageCode() const { return _languageCode; }
	bool usesGermanInput() const { return languageCode() == "de"; }
	Common::String comparisonKey(const Common::String &text) const;
	byte affirmativeKey() const { return _answer; }
	const Common::Array<Common::String> &filters() const { return _filters; }
	const Common::Array<Common::String> &vocabulary() const { return _phrases[kVocabulary]; }

private:
	void splitPhrase(Phrase source, uint first, Phrase target);
	void normalizeGermanCommands();
	bool readData(const StosProgramFile &source, Common::String *error,
	              const Translation *translation, Common::String *intro);
	Common::String _languageCode;
	byte _answer;
	bool _scenePictures[kPictureCount];
	Common::Array<Scene> _scenes;
	Common::Array<Common::String> _filters;
	Common::Array<Common::String> _phrases[kPhraseCount];
};

} // namespace Persee

} // namespace Stos

#endif // STOS_PERSEE_PROGRAM_H
