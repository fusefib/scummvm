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

#ifndef EARTHRISE_EARTHRISE_H
#define EARTHRISE_EARTHRISE_H

#include "engines/engine.h"
#include "audio/mixer.h"
#include "common/queue.h"
#include "earthrise/audio.h"
#include "earthrise/figures.h"
#include "earthrise/game_data.h"
#include "earthrise/input.h"
#include "earthrise/opening.h"
#include "earthrise/parser.h"
#include "earthrise/random.h"
#include "earthrise/resident_ui.h"
#include "earthrise/route.h"
#include "earthrise/user_keys.h"

struct ADGameDescription;

namespace Earthrise {

class SoundStream;

class EarthriseEngine : public Engine {
public:
	EarthriseEngine(OSystem *system, const ADGameDescription *description);
	~EarthriseEngine() override;
	Common::Error run() override;
	bool hasFeature(EngineFeature feature) const override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;

private:
	friend class Console;
	friend class Route;
	friend class SecurityTerminal;
	bool collectRoomKeys();
	bool readMoveInput();
	void advanceAudio(uint32 now);
	void advanceScreenDeadline(uint32 now);
	bool waitRoomDeadline(uint32 deadline);
	bool roomMove();
	bool roomHold(uint milliseconds);
	bool holdStaticPanel(uint period);
	bool readRoomLines(const GameTextId ids[], uint count);
	bool readRoomPassage(GameTextId first, uint count);
	bool appendRoomPassage(GameTextId first, uint count);
	bool waitForScoreVoice();
	bool waitRoomDialog(int topRow = 0, bool accent = false);
	bool acknowledgeRoomDialog();
	bool showRoomWarning(GameTextId first, uint count);
	bool waitDialogFrame(uint32 deadline, bool &acknowledged);
	// Acknowledge text over the retained live scene.
	bool sayRoomText(GameTextId first, uint count = 1, int topRow = 0, bool accent = false);
	bool sayRoomText(const GameTextId ids[], uint count, int topRow = 0, bool accent = false);
	bool roomMenu(GameTextId title, GameTextId firstChoice, uint count, int x, int y, byte &selection);
	bool openRoomMenu(const Common::String &title, GameTextId firstChoice, uint count, int x, int y);
	bool runRoomMenu(const Common::String &title, GameTextId firstChoice, uint count,
			int x, int y, byte &selection);
	bool postGameMenu();
	void pauseEngineIntern(bool pause) override;
	uint32 sampleSeed();
	bool handleKey(const Common::Event &event);
	bool executeCommand(const Common::String &command);
	bool chooseNativeSave(bool save);
	bool clearSaves();
	bool text(GameTextId id, Common::Array<byte> &out) const;
	bool text(GameTextId id, Common::String &out) const;
	bool openSpeedMenu();
	bool confirmGameAction(bool restart);
	bool initializeNewGame();
	bool showHelp();
	bool showInventory();
	bool waitPanelKey(Common::Event *key = nullptr);
	bool defineKeys();
	bool closeKeyPanel(int rows);
	bool formatScoreStatus();
	bool helmet(bool wear);
	void clearTunes(uint32 now);
	bool publishRoomEffects();
	void drawStatus();
	Common::Rect composeDisplay(int sayRow, bool accent);
	void publishDisplay();
	Common::Rect present(int sayRow = 0, bool accent = false);
	void scheduleRoomStep(uint32 now);
	void initDebugger();
	bool teleport(uint16 room);
	bool playRoomStep(bool timedDoor);
	Common::Error roomError() const;
	uint32 gameTime() const;

	ResourceManager _resources;
	PlayerFigureSet _figures;
	GameState _state;
	Route _route;
	Opening _opening;
	Vocabulary _vocabulary;
	ResidentUIRenderer _ui;
	GameTextCatalog _text;
	CommandLineEditor _editor;
	UserKeys _keys;
	Common::Queue<Common::Event> _movementKeys;
	Common::String _command;
	Common::Array<Common::Array<byte> > _lines;
	Common::Array<byte> _status;
	Common::Array<byte> _display;
	MenuState _menu;
	SoundCueLibrary _cues;
	SoundSequencer _music;
	SoundOutputMode _soundMode;
	Audio::SoundHandle _handle;
	SoundStream *_stream;
	uint32 _pauseStart;
	uint32 _totalPaused;
	uint32 _deadline;
	uint32 _lastAudio;
	uint32 _screenDeadline;
	uint _screenRemainder;
	uint16 _clockRoom;
	uint16 _clockSpeed;
	uint _catchup;
	uint16 _teleportRoom;
	bool _pollingRoomEvents;
	bool _ready;
	bool _loaded;
	bool _menuOpen;
	bool _clockValid;
	bool _roomReplaced;
	bool _inRoomAction;
	char _manualWord[11]; // CS4 stores a Pascal string[10].
};

} // End of namespace Earthrise

#endif // EARTHRISE_EARTHRISE_H
