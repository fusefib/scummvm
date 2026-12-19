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

#ifndef VNM_SCRIPT_H
#define VNM_SCRIPT_H

#include "vnm/game.h"
#include "vnm/program.h"
#include "vnm/indian/cursor.h"
#include "vnm/indian/movie.h"
#include "vnm/orpheo/cursor.h"
#include "vnm/orpheo/movie.h"
#include "common/events.h"
#include "common/ptr.h"
#include "common/queue.h"
#include "graphics/macgui/macfontmanager.h"

namespace VNM {

class Clock;
class Scene;
class Sound;

namespace Orpheo {
struct MacMenuState;
class SoundEvents;
struct SoundState;
}

namespace Wiener {
class AnimationPlayer;
class Text;
}

class Script {
public:
	enum State {
		kRunning,
		kFinished,
		kUnsupported,
		kInvalidData
	};

	Script(GameId game, Program &program, ResourceFile &resources, Clock &clock, Scene &scene,
		Sound &sound, Wiener::AnimationPlayer &animations, Wiener::Text &text, uint quizTimeoutPercent,
		OrpheoEdition edition = kOrpheoDOS10, Orpheo::SoundEvents *soundEvents = nullptr);
	State step();
	bool canLoadGame() const;
	bool canSaveGame(bool autosave) const;
	bool saveGame(uint16 slot, const Common::String &name);
	bool loadGame(uint16 slot);
	void handleEvent(const Common::Event &input);
	void updateGameplayUI();
	bool startingSpeech() const { return _pendingSpeech.resource != 0; }
	uint16 serviceInterval() const { return _serviceInterval; }
	const Common::String &getError() const { return _error; }

private:
	enum Opcode {
		kOpContinue = 0,
		kOpIf = 0x25,
		kOpWhile = 0x26,
		kOpAssign = 0x38,
		kOpAdd = 0x39,
		kOpSubtract = 0x3a,
		kOpMultiply = 0x3b,
		kOpDivide = 0x3c,
		kOpAppendArray = 0x3d,
		kOpRemoveArrayItems = 0x3e,
		kOpInitializeArray = 0x3f,
		kOpRewindArray = 0x40,
		kOpNextArray = 0x41,
		kOpSetCursor = 0x42,
		kOpLockCapture = 0x44,
		kOpUnlockCapture = 0x45,
		kOpLocalHotspot = 0x46,
		kOpGlobalHotspot = 0x47,
		kOpRemoveHotspot = 0x48,
		kOpGotoView = 0x4c,
		kOpJump = 0x4d,
		kOpCall = 0x4e,
		kOpReturn = 0x4f,
		kOpWait = 0x50,
		kOpQuit = 0x51,
		kOpRetainOffscreen = 0x53,
		kOpOffScreen = 0x54,
		kOpOnScreen = 0x55,
		kOpOpenStill = 0x56,
		kOpCloseStill = 0x57,
		kOpOpenMovie = 0x59,
		kOpPrint = 0x5d,
		kOpDelay = 0x5f,
		kOpLocalTimer = 0x61,
		kOpGlobalTimer = 0x62,
		kOpRemoveTimer = 0x63,
		kOpRemoveLocalTimers = 0x64,
		kOpRemoveAllTimers = 0x65,
		kOpLocalKey = 0x78,
		kOpGlobalKey = 0x79,
		kOpOpenGraphic = 0x7d,
		kOpCloseGraphic = 0x7e,
		kOpPlaySound2 = 0x7f,
		kOpDrawRegion = 0x80,
		kOpDrawGraphic = 0x81,
		kOpRandom = 0x82,
		kOpWaitSound2 = 0x8a,
		kOpWaitSoundWithCursor = 0x8b,
		kOpPreloadResource = 0x8c,
		kOpStopSound2 = 0x8d,
		kOpDefaultCursor = 0x8e,
		kOpBusyCursor = 0x8f,
		kOpSoundCursor = 0x90,
		kOpPlaySoundAndWait = 0x95,
		kOpWriteSaveSlot = 0x97,
		kOpReadSaveSlot = 0x98,
		kOpSuspendEvents = 0x9d,
		kOpResumeEvents = 0x9e,
		kOpSetVolume2 = 0xa4,
		kOpSetVolume0 = 0xa5,
		kOpTransitionMode = 0xa6,
		kOpPrintAt = 0xa8,
		kOpClearSlotName = 0xa9,
		kOpEditSlotName = 0xaa,
		kOpDrawSlotName = 0xab,
		kOpQuerySaveSlot = 0xac,
		kOpEmptyArray = 0xb2,
		kOpRemoveKey = 0xb4,
		kOpRemoveAllKeys = 0xb5,
		kOpSetSaveTag = 0xba,
		kOpSetInputFlag0 = 0xbb,
		kOpSetInputFlag1 = 0xbc,
		kOpSetInputFlag2 = 0xbd,
		kOpSetInputFlag3 = 0xbe,
		kOpShowCursor = 0xc8,
		kOpHideCursor = 0xc9,
		kOpClearSaveSlot = 0xca,
		kOpSuspendMouse = 0xcc,
		kOpResumeMouse = 0xcd,
		kOpOpenMovieAlias = 0xda,
		kOpWaitMovie = 0xdb,
		kOpCloseMovie = 0xdc,
		kOpCheckWindow = 0xdd,
		kOpCreateTable = 0xe2,
		kOpDeleteTable = 0xe3,
		kOpWriteTable = 0xe4,
		kOpReadTable = 0xe5,
		kOpSaveTable = 0xe6,
		kOpLoadTable = 0xe7,
		kOpPrintArtwork = 0xe8,
		kOpCursorHotspot = 0xe9,
		kOpPauseMovie = 0xec,
		kOpResumeMovie = 0xed,
		kOpPlaySound0 = 0xee,
		kOpDissolveTicks = 0xef,
		kOpStopSound0 = 0xf2,
		kOpPlaySound0Alias = 0xf3,
		kOpStopSound0Alias = 0xf4,
		kOpFindArray = 0xf6,
		kOpOpenGString = 0xf9,
		kOpCloseGString = 0xfa,
		kOpInputGString = 0xfb,
		kOpShowGString = 0xfc,
		kOpShowNumber = 0x108,
		kOpReplaceAnimation = 0x104,
		kOpKillAnimation = 0x105,
		kOpWaitAnimation = 0x106,
		kOpFrameTicks = 0x109,
		kOpPlaySound1 = 0x10b,
		kOpWaitSound1 = 0x10e,
		kOpSetVolume1 = 0x10c,
		kOpSetVolume3 = 0x10d,
		kOpStopSound1 = 0x111,
		kOpCheckAnimation = 0x112,
		kOpKeyboardArray = 0x115,
		kOpLatenessLimit = 0x116,
		kOpCheckFirstTime = 0x117,
		kOpServiceInterval = 0x118,
		kOpMarkFirstTime = 0x119
	};

	enum ItemType {
		kItemSystem = 0x0a,
		kItemVariable = 0x0b,
		kItemArray = 0x0c,
		kItemViewProperty = 0x72
	};

	const GameId _game;
	const OrpheoEdition _orpheoEdition;
	Orpheo::SoundEvents *_soundEvents;
	uint32 _orpheoDemoFlag;
	Common::SharedPtr<Orpheo::MacMenuState> _orpheoMenu;
	uint32 _orpheoMenuUpdate;
	Program &_program;
	ResourceFile &_resources;
	Clock &_clock;
	Scene &_scene;
	Sound &_sound;
	Wiener::AnimationPlayer &_animations;
	Wiener::Text &_text;
	uint32 _lastResult;
	Common::String _saveSlotName;
	uint32 _saveTag;
	Common::String _previousSlotName;
	Common::Point _slotNamePos;
	Common::ScopedPtr<Graphics::MacFontManager> _macSlotFonts;
	Common::DisposablePtr<const Graphics::Font> _slotFont;
	int _slotCaret;
	uint32 _slotEditStarted;
	uint32 _pc;
	uint32 _instruction;
	uint16 _opcode;
	State _state;
	Common::String _error;
	enum ReturnKind {
		kContinue,
		kLoop,
		kViewChange,
		kEvent,
		kOpenMovie,
		kPlayVideo,
		kPlayEnlargedVideo,
		kPlayAnimation,
		kMacMenuUpdate
	};
	struct ReturnPoint {
		uint32 address;
		uint32 deadline;
		ReturnKind kind;
	};
	Common::Array<ReturnPoint> _returns;
	struct Table {
		uint32 id;
		uint32 width;
		uint32 height;
		Common::Array<uint32> cells;
	};
	Common::Array<Table> _tables;
	struct KeyHandler {
		uint32 descriptor;
		uint32 owner;
	};
	struct Event {
		uint32 handler;
		uint32 owner;
		uint32 time;
		byte kind;
		byte priority;
	};
	Common::Array<KeyHandler> _keys;
	struct HotRect {
		uint16 left;
		uint16 top;
		uint16 right;
		uint16 bottom;
	};
	struct Hotspot {
		uint32 address;
		uint32 owner;
		uint32 enter;
		uint32 leave;
		uint32 drag;
		uint32 down;
		uint32 up;
		uint32 alternate;
		uint16 priority;
		uint16 cursor;
		bool inside;
		Common::Array<HotRect> rects;
	};
	Common::Array<Hotspot> _hotspots;
	Common::Array<Hotspot> _orpheoSavedHotspots;
	Common::Array<KeyHandler> _orpheoSavedKeys;
	struct IndianSlot {
		uint32 view, tag, clock;
		uint16 seed;
		Common::Array<uint32> variables;
		Common::Array<KeyHandler> keys;
		Common::Array<Event> timers;
	};
	struct OrpheoPacket {
		uint32 view, clock, tag;
		Common::Array<uint32> variables;
		Common::Array<Hotspot> hotspots;
		Common::Array<KeyHandler> keys;
		Common::Array<Event> timers;
		Common::SharedPtr<const Orpheo::SoundState> sound;
	};
	Common::HashMap<uint16, OrpheoPacket> _orpheoPackets;
	int _pendingOrpheoPacket;
	bool _orpheoReadFailed;
	Common::Queue<Common::Event> _mouseEvents;
	Common::Queue<Common::Event> _transitionEvents;
	Common::Point _mouse;
	Common::Point _indianPointer;
	uint32 _selectedHotspot;
	uint32 _capturedHotspot;
	bool _refreshHotspots;
	bool _lockCapture;
	bool _leftDown;
	Indian::Cursor _indianCursor;
	Orpheo::Cursor _orpheoCursor;
	Orpheo::Movie _orpheoMovie;
	uint32 _movieStarted;
	uint32 _afterVideo;
	uint32 _orpheoRandomSeed;
	Indian::MoviePlayer _movies;
	uint32 _waitingMovie;
	uint16 _indianRandomSeed;
	uint16 _defaultCursor, _busyCursor, _soundCursor, _outsideCursor;
	uint32 _mouseSuspendDepth;
	uint16 _soundWaitOpcode;
	uint32 _soundWaitStarted;
	struct {
		uint32 resource, started, callback;
	} _pendingSpeech;
	Common::Array<Event> _events;
	uint32 _queuedInputCount;
	uint32 _removedInputCount;
	uint16 _serviceInterval;
	uint32 _eventLockDepth;
	uint32 _delayUntil;
	uint32 _viewPC;
	struct View {
		uint32 entry;
		uint32 exit;
		uint32 items;
		uint16 itemCount;
	};
	View _view;
	uint32 _closeStarted;
	uint32 _cachedParameter;
	uint32 _transitionMode;
	bool _firstBackground;
	bool _navigation;
	uint32 _inputFlags[4];
	byte _keySequence;
	uint32 _keyboardArray;
	uint32 _lastKey;
	uint16 _keyModifiers;
	int16 _bonusChoiceX;
	bool _skipQuizIntro;
	const uint _quizTimeoutPercent;

	bool fail(State state, const char *message);
	void discardExecutionContext();
	bool handleIndianOpcode();
	uint32 orpheoSite(uint32 dos10, uint32 dos11, uint32 mac) const;
	bool handleOrpheoOpcode();
	bool declareOrpheoMenu(uint32 pc);
	bool handleOrpheoMenuEvent(const Common::Event &input);
	bool trackingOrpheoMenu() const;
	void showOrpheoMenu();
	void closeOrpheoMenu();
	void captureOrpheoPacket(OrpheoPacket &packet);
	bool loadOrpheoPacket(uint16 id);
	bool finishOrpheoPacketLoad();
	bool syncOrpheoPacket(Common::SeekableReadStream *in, Common::WriteStream *out, OrpheoPacket &packet);
	bool readOrpheoSlot(uint16 slot, uint16 operation, bool fromGMM = false);
	bool readOrpheoPackets(Common::SeekableReadStream &in, Common::HashMap<uint16, OrpheoPacket> &packets);
	bool writeOrpheoSlot(uint16 slot, const Common::String &name, OrpheoPacket *current = nullptr);
	bool atOrpheoChoice() const;
	bool atOrpheoStaircase() const;
	bool hasOrpheoDisc() const;
	bool canSaveOrpheo(bool autosave) const;
	bool saveOrpheoDecision(uint16 slot, const Common::String &name);
	bool playOrpheoMovie(uint32 descriptor, ReturnKind kind, bool afterSetup);
	bool readOrpheoMediaHeader(uint32 &pc, uint16 &flags, uint32 (&callbacks)[3]);
	bool openIndianMovie(uint32 address, bool afterSetup);
	bool canSaveIndian(bool autosave) const;
	bool syncIndianSlot(Common::SeekableReadStream *in, Common::WriteStream *out, IndianSlot &slot);
	uint32 writeIndianSlot(uint32 slotNumber, const Common::String &name, bool autosave = false);
	bool loadIndianSlot(uint32 slotNumber, bool fromGMM = false);
	void printText(byte ink, byte background);
	void drawFixedText(const Common::String &text, int16 x, int16 y, byte ink, byte background, bool editing = false);
	void loadOrpheoSlotFont();
	void slotName();
	void drawSlotName(const Common::String &name, bool editing);
	void drawSlotCaret(int caret, byte color);
	void editSlotName(byte key);
	bool isWienerSecondVoice(uint32 resource) const;
	void executeWienerOpcode();
	bool wienerInput(const Common::Event &input, uint32 &key);
	bool skipWienerSetup();
	bool advanceWienerQuizIntroSkip();
	bool readItem(Item &item);
	bool readValue(uint32 &value);
	bool evaluateItem(const Item &item, uint32 &value);
	bool arrayCapacity(uint32 base, uint32 &capacity);
	bool arrayInfo(uint32 base, uint32 &count, uint32 &cursor);
	bool populateArray(bool append);
	bool removeArrayItems();
	bool nextArray();
	int findTable(uint32 id) const;
	bool createTable();
	bool resizeTable(uint32 id, uint32 width, uint32 height);
	void indianTableFile(bool save);
	bool accessTable(bool write);
	bool variableTarget(const Item &item, uint32 &index, bool &present);
	bool arithmetic();
	bool equation(uint32 &pc, uint32 end, uint16 operation, bool &result, uint depth);
	bool conditional();
	bool changeView();
	bool isOrpheoNavigationGoto() const;
	bool isOrpheoNavigationBackground(uint32 descriptor) const;
	bool isIndianNavigationBackground(uint32 descriptor) const;
	bool isIndianSkyStory() const;
	bool isOrpheoCopyrightDraw() const;
	bool waitingForOrpheoPictureCue() const;
	uint32 orpheoStageDoorCue(uint32 millis) const;
	void deliverInput(const Common::Event &input);
	bool openView(uint32 operands);
	State readView(uint32 pc, View &view) const;
	bool enterView(uint32 address, uint32 parameter, const View &view, bool navigation = false);
	void closeView();
	bool clearView();
	bool preloadResource(uint32 resource);
	bool still(bool open);
	int16 graphicX(int16 x) const;
	bool positionBonusChoice(int16 &x, int16 &y);
	uint32 quizTimeoutDuration(uint32 duration) const;
	enum QuizInput { kNoQuizInput, kBuzzerInput, kAnswerInput, kBonusBuzzerInput, kBonusAnswerInput };
	QuizInput quizInput() const;
	byte quizKeyAt(QuizInput input, Common::Point point) const;
	bool eligiblePlayer(uint player, uint flag) const;
	byte bonusBuzzers(uint32 players) const;
	bool readRegisteredKey(const KeyHandler &entry, uint32 &key);
	bool registerKey();
	bool removeKey();
	uint32 encodeKey(const Common::Event &event);
	void processKey(byte key);
	bool bufferKey(uint32 key);
	bool allowIndianMouseCallback(uint32 handler) const;
	bool registerHotspot();
	void removeHotspot(uint index);
	int findHotspot(uint32 address) const;
	void queueMouseCallback(uint32 handler, uint32 owner);
	void suspendMouse(bool suspend);
	void setOutsideCursor();
	void processMouse();
	bool scheduleTimer();
	void addEvent(Event event);
	void removeEvent(uint index);
	bool dispatchEvent();
	bool playSpeech(uint32 resource, uint32 callback = 0);
	bool waitingForSound(bool interrupted);
	bool jump(uint32 target);
	bool pushReturn(uint32 address, ReturnKind kind = kContinue);
	void finishBlock();
};

} // End of namespace VNM

#endif // VNM_SCRIPT_H
