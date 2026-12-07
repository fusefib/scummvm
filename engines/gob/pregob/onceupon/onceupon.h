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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#ifndef GOB_PREGOB_ONCEUPON_ONCEUPON_H
#define GOB_PREGOB_ONCEUPON_ONCEUPON_H

#include "common/list.h"
#include "common/ptr.h"
#include "common/str.h"

#include "gob/detection/detection.h"
#include "gob/pregob/pregob.h"
#include "gob/sound/sounddesc.h"

#include "gob/pregob/onceupon/checkpoint.h"
#include "gob/pregob/onceupon/input.h"
#include "gob/pregob/onceupon/palette.h"
#include "gob/pregob/onceupon/reading.h"
#include "gob/pregob/onceupon/runtime_clock.h"
#include "gob/pregob/onceupon/scene.h"

#ifdef USE_TTS
#include "gob/pregob/onceupon/tts.h"
#endif

namespace Gob {

class ANIFile;
class Font;
class GCTFile;
class SEQFile;
class Surface;

namespace OnceUpon {

class Assets;
class BossEncounter;
class CastleEncounter;
class CharacterCreation;
class DwellingSearch;
class Ending;
class Forest;
class HouseChoice;
class Parents;
class StoryText;
class Title;

class OnceUpon : public PreGob {
public:
	static const uint kLanguageCount = 5;

	explicit OnceUpon(GobEngine *vm);
	~OnceUpon() override;
	void run() override;
	void handleMouseDown(int16 x, int16 y, MouseButtons buttons) override;
	void handleFocusLost() override;
	bool handleKeyEvent(const Common::Event &event) override;
	void pauseChanged(bool paused, uint32 duration) override;
	bool canSaveGameState(Common::U32String *msg = nullptr) const override;
	bool canLoadGameState(Common::U32String *msg = nullptr) const override;
	Common::Error saveGameStream(Common::WriteStream &stream, bool isAutosave = false) const override;
	Common::Error loadGameStream(Common::SeekableReadStream &stream) override;


private:
	/** A description of a menu button. */
	struct MenuButton {
		bool needDraw; ///< Does the button need drawing?

		int16 left;   ///< Left   coordinate of the button.
		int16 top;    ///< Top    coordinate of the button.
		int16 right;  ///< Right  coordinate of the button.
		int16 bottom; ///< Bottom coordinate of the button.

		int16 srcLeft;   ///< Left  coordinate of the button's sprite.
		int16 srcTop;    ///< Top   coordinate of the button's sprite.
		int16 srcRight;  ///< Right coordinate of the button's sprite.
		int16 srcBottom; ///< Bottom coordinate of the button's sprite.

		int16 dstX; ///< Destination X coordinate of the button's sprite.
		int16 dstY; ///< Destination Y coordinate of the button's sprite.

		uint id; ///< The button's ID.
	};

	void init();
	void deinit();

	bool doCopyProtection();
	void doStartMenu();
	const MenuButton &animalNamesButton() const;

	bool prepareStartupLoad();
	void runStory();

	friend class DwellingSearch;
	friend class Forest;
	friend class Encounter;
	friend class CastleEncounter;
	friend class BossEncounter;
	friend class StoryText;
	friend class Ending;
	friend class HouseChoice;
	friend class CharacterCreation;
	friend class Title;
	friend class Parents;

	/** All actions a user can request in a menu. */
	enum MenuAction {
		kMenuActionNone = 0, ///< No action.
		kMenuActionAnimals,  ///< Do the animal names.
		kMenuActionPlay,     ///< Play the game.
		kMenuActionSave,     ///< Open ScummVM's save chooser.
		kMenuActionLoad,     ///< Open ScummVM's load chooser.
		kMenuActionSkipRoom, ///< Skip the current forest room.
		kMenuActionRestart,  ///< Restart the section.
		kMenuActionMainMenu, ///< Go to the main menu.
		kMenuActionQuit      ///< Quit the game.
	};

	enum Sound {
		kSoundClick = 0,
		kSoundCourier,
		kSoundJump,
		kSoundReward,
		kSoundCount
	};

	struct ScreenBackup {
		Common::ScopedPtr<Surface> screen;
		Palette::State palette; ///< Target and visible color roles.

		bool changedCursor;
		bool cursorVisible;

		ScreenBackup();
		~ScreenBackup();
	};


	// Host reading timeout; active narration can keep a published page visible.
	static const uint32 kGCTDelay = 12000;

	static const MenuButton kMainMenuDifficultyButton[]; ///< Progress::Difficulty buttons.
	static const MenuButton kSectionButtons[];           ///< Section buttons.

	static const MenuButton kIngameButtons[];            ///< Ingame menu buttons.

	static const MenuButton kAbracadabraAnimalsButtons;
	static const MenuButton kAbracadabraAnimalButtons[10];
	static const char *kAbracadabraAnimalNames[10];
	static const MenuButton kBabaYagaAnimalsButtons;
	static const MenuButton kBabaYagaAnimalButtons[10];
	static const char *kBabaYagaAnimalNames[10];
	static const MenuButton kAnimalNamesBack;   ///< "Back" button in the animal names screens.
	static const MenuButton kLanguageButtons[]; ///< Language buttons in the animal names screen.

	/** All general game sounds we know about. */
	static const char *kSound[kSoundCount];

	/** Did we open the game archives? */
	bool _openedArchives;

	Font *_plettre;
	Font *_glettre;

	Palette _palette;

	bool _quit; ///< Did the user request a normal game quit?

	/** Each dwelling keeps its animation frames and orientation between visits. */
	struct DwellingHotspots {
		int16 cabin[13], castle[11];
		bool cabinMirrored, castleMirrored;
		DwellingHotspots();
		void enter(bool inCabin, bool mirror);
	};

	Common::ScopedPtr<Assets> _assets;
	RuntimeClock _clock;
	uint32 _frameStart, _menuFrameStart;
	DwellingHotspots _dwellingHotspots;
	Progress _progress;
	Common::ScopedPtr<Section> _scene;
	SceneKind _sceneKind;
	int16 _sceneFrameRate;

	struct Activation {
		int16 x, y;
		MouseButtons buttons;
	};
	enum RightPress { kRightUnqueued, kRightQueued, kRightIgnored };

	struct SceneInput {
		int16 x, y, key;
		MouseButtons buttons;
		uint32 keys;
		uint8 confirmation;
		bool activation, awaitingRelease;
	};
	enum InputPolicy {
		kSceneInput = 0,
		kNameConfirmation = 1,
		kWaitNameMouseRelease = 2,
		kFlushCharacters = 4
	};
	SceneInput readSceneInput(uint policy = kSceneInput);
	ReadingPage _page;
	void readPagePresses(int16 key = 0);
	void openPreparedPage();
	void publishPreparedPage();

	enum YieldPoint { kNotYielded, kFrameYield, kMovieYield, kInputYield, kNativeEffectYield };
	YieldPoint _yield;
	enum IntroStage { kIntroLoading, kIntroQuote, kIntroTitle, kIntroGameTitle, kIntroReady, kIntroDone };
	IntroStage _introStage;
	Checkpoint _checkpoint;
	Common::ScopedPtr<Checkpoint> _pendingRestore;
	bool _initialized;
	SoundDesc _commonSounds[kSoundCount];
	void playSample(SoundDesc &sample, int16 repeats, int16 frequency = 0);
	void replaceSample(SoundDesc &sample, int16 repeats, int16 frequency = 0);
	void playSound(Sound sound, int16 frequency = 0, int16 repeats = 0);
	bool _paused;
	bool _selectionCursor, _limitActionCursor;
	const ANIFile *_actionCursorANI;
	uint16 _actionCursorAnimation, _actionCursorFrame;
	int16 _actionCursorX, _actionCursorY;
	bool _acceptActivations;
	bool _freshInput;
	RightPress _rightPress;
	KeyboardInput _keyboard;
	Common::List<Activation> _activations;
	bool _menuInputActive, _menuIgnoreEscape;
	uint _menuEscapePending;
	MouseButtons _menuHeld, _menuIgnoredButtons;
#ifdef USE_TTS
	Narration _narration;
	// Publication requests are transient, never continuation state.
	Common::String _menuWords;
	bool _menuNarrationPending;
#endif

	// -- General helpers --

#ifdef USE_TTS
	void narrateText(const Common::String &text);
#endif
	void resetProgress();
	void captureChapterCheckpoint();
	void captureRoomCheckpoint(uint room, uint energy);
	void commitRestore();
	void beginScene(SceneKind kind);
	void beginMovie(SEQFile &movie);
	void endMovie(SEQFile &movie);
	void finishScene();
	void beginStorySection();
	SectionOutcome stepScene();
	void leaveScene(SectionOutcome outcome);
	void completeScene(SectionOutcome outcome);
	bool atSaveBoundary() const;
#ifdef USE_TTS
	void cancelNarration();
	void publishCaptionNarration();
	void publishMenuNarration();
	void waitMenuNarration();
#endif
	void pauseGameplay();
	void setFrameRate(int16 rate);
	void restartFrameTimer();
	bool waitFrame();
	bool endFrame();
	bool finishPage(bool timedOut);
	bool captionReady(uint32 start) { return finishPage(_clock.now() - start > kGCTDelay); }
	GCTFile *loadStoryGCT(const Common::String &name) const;
	void setGamePalette(uint palette); ///< Select the next game palette.
	void showTemporaryPalette(uint palette); ///< Publish a temporary color pulse.
	void setPalette(const byte *palette, uint16 size);
	void fadeOut();
	void fadeIn();
	void fadeToTarget(bool pollBeforeReveal = false);
	bool fadeDOS(bool toBlack, bool pollBeforeReveal = false);
	void fade68000(bool toBlack);
	void setGameCursor();              ///< Set the default game cursor.
	void showSelectionCursor(Surface &cursor);
	void showActionCursor(const ANIFile &ani, uint16 animation, uint16 frame, int16 x, int16 y);
	void holdActionCursor();
	void removeSelectionCursor();

	/** Reveal alternating rows downwards, then the remaining rows upwards. */
	void drawLineByLine(const Surface &src, int16 left, int16 top, int16 right, int16 bottom,
	                    int16 x, int16 y) const;

	void backupScreen(ScreenBackup &backup, bool setDefaultCursor = false);
	void restoreScreen(ScreenBackup &backup, bool keepBlack = false);
	void finishMenu(ScreenBackup &backup, bool fade);
	void waitInputDelay(uint16 milliseconds);

	Common::String fixString(const Common::String &str) const; ///< Fix a string if necessary.
	void fixTXTStrings(TXTFile &txt) const override;                    ///< Fix all strings in a TXT.


	// -- Copy protection helpers --

	/** Set up the copy protection. */
	int8 cpSetup(const uint8 colors[7], const uint8 shapes[7 * 20],
	             const uint8 obfuscate[4], const Surface sprites[2]);
	/** Display the "You are wrong" screen. */
	void cpWrong();


	// -- Show different game screens --

	void showWait(uint palette);
	void beginStoryText(int chapter);
	void beginTitle();
	void showByeBye();                    ///< Show the "bye bye" screen.

	/** Handle the "listen to animal names" part. */
	void handleAnimalNames();


	// -- Menu helpers --

	MenuAction handleStartMenu(const MenuButton *animalsButton); ///< Handle the start  menu.
	MenuAction handleMainMenu();                                 ///< Handle the main   menu.
	MenuAction handleIngameMenu();                               ///< Handle the ingame menu.
	void beginMenuInput();
	void endMenuInput();
	int16 checkMenuInput(int16 &x, int16 &y, MouseButtons &buttons);

	void drawStartMenu(const MenuButton *animalsButton); ///< Draw the start  menu.
	void drawMainMenu();                                 ///< Draw the main   menu.
	void drawIngameMenu();                               ///< Draw the ingame menu.

	/** Draw the difficulty label. */
	void drawMenuDifficulty();

	/** Clear the ingame menu in an animated way. */
	void clearIngameMenu(const ScreenBackup &backup);

	/** Handle the whole ingame menu. */
	MenuAction doIngameMenu();
	SectionOutcome sceneMenu(bool *resumePage = nullptr);


	// -- Menu button helpers --

	/** Find the button under these coordinates. */
	int checkButton(const MenuButton *buttons, uint count, int16 x, int16 y, int failValue = -1) const;

	/** Draw a menu button. */
	void drawButton (Surface &dest, const Surface &src, const MenuButton &button, int transp = -1) const;
	/** Draw multiple menu buttons. */
	void drawButtons(Surface &dest, const Surface &src, const MenuButton *buttons, uint count, int transp = -1) const;

	/** Draw a border around a button. */
	void drawButtonBorder(const MenuButton &button, uint8 color);


	// -- Animal names helpers --

	/** Set up the animal chooser. */
	void anSetupChooser();
	/** Set up the language chooser for one animal. */
	void anSetupNames(const MenuButton &animal);
	/** Play / Display the name of an animal in one language. */
	void anPlayAnimalName(const Common::String &animal, uint language);


	// -- Game sections --


	void beginHouseChoice();
	void finishHouseChoice();
	void beginParents();
	void pollFreshInput();
	void discardCharacters();
	void drawScore(uint8 color = 10);
	void drawScore(Surface &dest, int32 score, uint8 color = 10) const;
	void changeScore(int16 amount);
	void beginForest(uint variant, uint room = 0, uint energy = 180);
	void beginForestRoom(uint room, uint energy);
	SectionOutcome skipForestRoom();
	Surface *captureSceneTextBackground(const Surface &source) const;
	void clearSceneCaption(const Surface &background);
	bool keepActionCaption(const Surface &background, uint32 start);
	bool drawScenePage(GCTFile &text, const Surface &background, uint16 item, uint32 &captionStart, ReadingPage::Mode lastPage = ReadingPage::kNoReading);
	struct EncounterSpec {
		SceneKind kind;
		int16 exteriorPalette, fightPalette, frameRate, retrySection;
		const char *text;
	};
	static const EncounterSpec &encounterSpec(bool boss);
	void beginEncounter(bool boss);
	SectionOutcome playEnding();

	void beginCharacterCreation();
	void finishCharacterCreation();
};

} // End of namespace OnceUpon

} // End of namespace Gob

#endif // GOB_PREGOB_ONCEUPON_ONCEUPON_H
