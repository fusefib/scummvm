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

#ifndef STOS_PERSEE_GAME_H
#define STOS_PERSEE_GAME_H

#include "common/error.h"
#include "common/events.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/serializer.h"

#include "stos/audio/music.h"
#include "stos/graphics/cursor.h"

#include "stos/persee/parser.h"
#include "stos/persee/resources.h"
#include "stos/persee/state.h"

namespace Stos {

class StosPresenter;

namespace Persee {

class Renderer;

class PerseeGame {
public:
	PerseeGame(bool launchFromSave, Audio::Mixer *mixer);
	~PerseeGame();

	bool overridesQuitDialog() const { return _phase == kStopped; }
	Common::Error initialize(StosPresenter &presenter);
	void handleEvent(const Common::Event &event);
	void tick();
	void render();
	void pause(bool paused);
	bool saveState(Common::Serializer &ser);
	bool canSaveState() const;
	bool canLoadState() const;
	bool loadState(Common::SeekableReadStream &stream);

private:
	enum Phase {
		kLoading, kTitle, kIntroduction, kMainOpening, kTextReveal, kText, kPicture, kMap,
		kWaitMessage, kForestWait, kAthenaWait, kBlockedWait, kVictoryWait, kVictoryMessage,
		kGirlTrap, kRestartQuestion, kDeathQuestion, kQuitQuestion,
		kEndingLead, kEnding, kStopped, kCaptionWait, kPictureWait
	};

	enum View { kNoView, kTextView, kPictureView, kSequenceView };
	enum IntroStage {
		kTitleWait, kMythPicture, kNarrationWait, kNarration, kNarrationEnd,
		kBoatArrival, kBoatWait, kWalk, kRise, kStepLeft, kDescend,
		kPoseWait, kLiftWait, kAscend, kBoatDeparture, kBeachWait, kIntroLastWait,
		kIntroHandoff
	};
	enum OpeningStage { kOpeningP0Before, kOpeningAthena, kOpeningP0After, kOpeningP1 };
	enum SkipRequest { kNoSkip, kFinishEffect, kSkipSequence };

	StosCursor _cursor;
	const bool _launchFromSave;
	StosPresenter *_presenter;
	StosMusicPlayer _music;
	Resources _resources;
	Parser _parser;
	Common::ScopedPtr<Renderer> _renderer;
	State _state;
	Phase _phase;
	View _view;
	IntroStage _introStage;
	OpeningStage _openingStage;
	SkipRequest _skip;
	Common::KeyCode _skipKey;
	uint32 _ticks, _delay;
	uint _introCharacter, _introFrame, _endingIndex, _textRevealTick, _textRevealY;
	int _introCoordinate;
	byte _mouseButtons, _titleChoice;
	Common::String _input, _questionMacro;
	bool _paused, _dirty, _initialPicture, _pictureMoved;
	bool _endingExitRequested;
	int _mouseShape;

	void drawView();
	bool selectMusic(const Common::Array<byte> &bank);
	void warpMouse(const Common::Point &position);
	void saveGame();
	void startTitle();
	void tickSequence();
	void finishAppear();
	void startBoat();
	void startIntroduction();
	void tickIntroduction();
	void tickNarration();
	void tickWalk();
	void startMain();
	void tickMainOpening();
	void showFirstPicture();
	void showBook(bool ambient = true);
	void beginFirstTextReveal();
	void tickFirstTextReveal();
	void finishFirstTextEntry();
	void openPicture();
	void enterPicture();
	void showScene(bool entered);
	void openMap();
	void returnFromMap();
	void closePicture();
	void commitPicture();
	void submit(const Common::String &command, bool echo, bool newlineEcho = false);
	void navigate(uint direction);
	void resumeTurn();
	void leaveTrap();
	void runFileCommand(bool saving);
	void prompt();

	enum EntryPurpose { kPictureEntry, kTextEntry, kScoredTextEntry, kForestEntry, kAthenaEntry };

	void runCommand(const ParsedCommand &command, const Scene &scene);
	void listExits(const Scene &scene);
	bool globalCommand(const Common::String &word, const Scene &scene);
	bool checkPassage(const Common::String &word);
	void updateTravelFlags(const Common::String &word);
	bool interact(const Common::String &word);
	bool inspectForest(const Common::String &word);
	void travel(const ParsedCommand &command, const Scene &scene);
	bool interceptReply(const Common::String &word);
	bool localReply(const Common::String &word, const Scene &scene);
	void fallback(const Common::String &word, const Scene &scene);
	void enterScene(int32 scene, EntryPurpose purpose);
	void describeScene(const Scene *destination);
	void look(const Scene &scene);
	bool generic(const Common::String &word, const Scene &scene);
	bool exact(const Common::String &command, Phrase phrase, uint ordinal = 0);
	bool has(const Common::String &command, Phrase phrase, uint ordinal = 0);
	bool hasAny(const Common::String &command, Phrase phrase, uint count, uint first = 0);
	bool hasAffirmative(const Common::String &word, Phrase phrase, uint count);
	void text(const Common::String &text, bool newline = true, byte ink = 2);
	void blank(uint count = 1);
	void print(Phrase phrase, uint ordinal, bool newline = true);
	void endReply();
	void death(bool zeus = false);
	void invalidDestination(int32 destination);

	void resetTextMouse();
	void updateCursor();
	bool inOpening() const;
	bool awaitingAnswer() const;
	void handlePointer(const Common::Event &event);
	void handleKey(const Common::KeyState &key, bool repeat);
	void handleOpeningKey(Common::KeyCode key, bool repeat);
	void editCommand(const Common::KeyState &key);
	void handleAction(uint action);
	void handleQuestionKey(const Common::KeyState &key);
	void answerFromMacro();
	void handleMouseClick(const Common::Point &position);
	void answer(byte character);
	void stop();
	void tickEnding();
	void startEndingMusic();
};

} // namespace Persee

} // namespace Stos

#endif // STOS_PERSEE_GAME_H
