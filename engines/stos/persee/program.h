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

#include "stos/resources/program_file.h"

namespace Stos {

namespace Persee {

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
	kTryAgain, kGirlTrap, kLeaveTrap, kTakeMirror, kLookAtHead, kDropMirror,
	kThrow, kQuitPrompt, kDeathPrompt, kAthenaLimit, kAthenaVisit,
	kPhraseCount
};

struct Reply {
	Common::String pattern;
	int32 destination;

	Reply() : destination(0) {}
};

struct Scene {
	uint16 id;
	char type; // D normal, + death, * victory
	Common::Array<Common::String> text;
	Common::String description;
	Common::String picture; // Original prefix (e.g. P1.) or #; never a filename guess.
	int32 exits[4]; // North, south, east, west.
	Common::Array<Reply> replies;
	int32 fallback;

	Scene() : id(0), type('D'), fallback(0) {
		for (uint i = 0; i < 4; ++i)
			exits[i] = 0;
	}
};

class Program {
public:
	Program() : _answer(0) {}
	bool load(StosProgramFile &source, Common::String *error = nullptr);
	const Scene *scene(int32 id) const;
	const Common::Array<Scene> &scenes() const { return _scenes; }
	Common::String word(Phrase phrase, uint index = 0) const {
		return index < _phrases[phrase].size() ? _phrases[phrase][index] : Common::String();
	}
	byte affirmativeKey() const { return _answer; }
	const Common::Array<Common::String> &filters() const { return _filters; }
	const Common::Array<Common::String> &vocabulary() const { return _phrases[kVocabulary]; }

private:
	bool readData(StosProgramFile &source, Common::String *error);
	byte _answer;
	Common::Array<Scene> _scenes;
	Common::Array<Common::String> _filters;
	Common::Array<Common::String> _phrases[kPhraseCount];
};

} // namespace Persee

} // namespace Stos

#endif // STOS_PERSEE_PROGRAM_H
