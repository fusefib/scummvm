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

#include "earthrise/earthrise.h"

#include "audio/mididrv.h"
#include "common/config-manager.h"
#include "common/rendermode.h"
#include "common/system.h"
#include "earthrise/audio_stream.h"
#include "engines/util.h"
#include "graphics/paletteman.h"

namespace Earthrise {

EarthriseEngine::EarthriseEngine(OSystem *system, const ADGameDescription *)
	: Engine(system), _route(*this, _resources, _figures, _state),
	  _editor(_state),
	  _keys(_targetName, ConfMan.hasKey("earthrise_persist_user_keys", _targetName) &&
			ConfMan.getBool("earthrise_persist_user_keys", _targetName)),
	  _soundMode(kSoundPCSpeaker), _stream(nullptr), _pauseStart(0), _totalPaused(0),
	  _deadline(0), _lastAudio(0), _screenDeadline(0), _screenRemainder(0), _clockRoom(0), _clockSpeed(0), _catchup(0),
	  _teleportRoom(0), _pollingRoomEvents(false), _ready(false), _loaded(false),
	  _menuOpen(false), _clockValid(false), _roomReplaced(false), _inRoomAction(false) {
	_manualWord[0] = 0;
}

EarthriseEngine::~EarthriseEngine() {
	if (_mixer)
		_mixer->stopHandle(_handle);
	delete _stream;
}

bool EarthriseEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsReturnToLauncher || feature == kSupportsLoadingDuringRuntime ||
			feature == kSupportsSavingDuringRuntime;
}

uint32 EarthriseEngine::sampleSeed() {
	TimeDate date;
	_system->getTimeAndDate(date);
	return packDosRandomSeed(date.tm_hour, date.tm_min, date.tm_sec, (_system->getMillis() / 10) % 100);
}

uint32 EarthriseEngine::gameTime() const {
	return _system->getMillis() - _totalPaused;
}

void EarthriseEngine::pauseEngineIntern(bool pause) {
	if (pause)
		_pauseStart = _system->getMillis();
	else
		_totalPaused += _system->getMillis() - _pauseStart;
	if (!_route.tunnelDoorDelay())
		_clockValid = false;
	Engine::pauseEngineIntern(pause);
}

void EarthriseEngine::scheduleRoomStep(uint32 now) {
	const uint16 hold = _route.tunnelDoorDelay();
	if (hold) {
		// Hold the published scene, including the closed door before it opens.
		present();
		_deadline = gameTime() + hold;
		_clockValid = true;
		return;
	}
	const uint16 speed = _state.character.speed;
	const uint32 period = 10 + (uint16)((10 - (int)speed) * 10);
	if (!_clockValid || _clockRoom != _state.roomNumber || _clockSpeed != speed ||
			(int32)(now - _deadline) > 250 || _catchup >= 4) {
		_deadline = now;
		_catchup = 0;
	}
	_clockRoom = _state.roomNumber;
	_clockSpeed = speed;
	_clockValid = true;
	_deadline += period;
	_catchup = (int32)(now - (_deadline + period)) >= 0 ? _catchup + 1 : 0;
}

void EarthriseEngine::drawStatus() {
	for (uint column = 1; column < 40; ++column)
		_ui.drawGlyph(_display, column <= _status.size() ? _status[column - 1] : ' ',
				column, 24, _resources.colors().statusText, 0);
}

Common::Rect EarthriseEngine::composeDisplay(int sayRow, bool accent) {
	Common::Rect sayWindow;
	const Common::Array<byte> &frame = _route.frame();
	if (frame.size() != kScreenWidth * kScreenHeight) {
		_display.clear();
		return sayWindow;
	}
	_display.resize(frame.size());
	memcpy(_display.data(), frame.data(), frame.size());
	const uint length = MIN<uint>(_editor.displayLength(), 38);
	for (uint column = 0; column < 40; ++column) {
		const byte ch = column == 0 ? '>' : column <= length ? _editor.bufferData()[column - 1] :
				column == length + 1 ? '_' : ' ';
		_ui.drawGlyph(_display, ch, column, 23, 15, 0);
	}
	drawStatus();
	if (_menuOpen) {
		if (!_ui.drawMenu(_display, _menu))
			_display.clear();
	} else if (!_lines.empty()) {
		sayWindow = drawSayWindow(_display, _ui, _lines, accent ? _resources.colors().accentSay : _resources.colors().say,
				sayRow ? sayRow : _route.sayTopRow());
		if (sayWindow.isEmpty())
			_display.clear();
	}
	return sayWindow;
}

void EarthriseEngine::publishDisplay() {
	if (_display.empty())
		return;
	_system->copyRectToScreen(_display.begin(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
	_system->updateScreen();
}

Common::Rect EarthriseEngine::present(int sayRow, bool accent) {
	const Common::Rect window = composeDisplay(sayRow, accent);
	publishDisplay();
	return window;
}

void EarthriseEngine::clearTunes(uint32 now) {
	_music.clearTunes();
	if (_stream)
		_stream->clearTunes(now);
}

bool EarthriseEngine::publishRoomEffects() {
	uint32 now = gameTime();
	if (_route.takeClearTunes())
		clearTunes(now);
	for (SoundCueCode cue = _route.takeCue(); cue != kSoundCueNone; cue = _route.takeCue()) {
		// The laser calls CRT:SOUND directly, even with DOS music turned off.
		const bool play = _state.soundOn || cue == kSoundCueLaser;
		if (play && !_music.start(_cues, cue, _soundMode, _state.pendingComputerSeed))
			return false;
		if (play && _stream)
			_stream->replaceTimeline(_music.timeline(), now);
		if (cue == kSoundCueLaser) {
			// PLAY_LASER waits 10 ms for each tone before its final NOSOUND.
			_clockValid = false;
			if (!waitRoomDeadline(now + 10 * _music.timeline().durationTicks))
				return false;
			now = gameTime();
		}
	}
	if (!_state.pendingScoreFeedback)
		return true;
	if (!formatScoreStatus())
		return false;
	_state.pendingScoreFeedback = false;
	if (_state.roomNumber == 7) {
		// The valve pose appears with SAYIT. SHOWSCORE first erases the actor.
		if (_display.empty()) {
			if (_route.frame().size() != kScreenWidth * kScreenHeight)
				return false;
			_display = _route.frame();
		}
		const Common::Rect repair = _route.eraseActor(_display);
		if (!repair.isEmpty())
			_system->copyRectToScreen(&_display[repair.top * kScreenWidth + repair.left],
					kScreenWidth, repair.left, repair.top, repair.width(), repair.height());
		drawStatus();
		_system->copyRectToScreen(&_display[192 * kScreenWidth + 8], kScreenWidth, 8, 192, 312, 8);
		_system->updateScreen();
	} else {
		present();
	}
	// The shuttle and personnel office wait for voice 1 after SHOWSCORE.
	return (_state.character.room != 3 && _state.character.room != 42) || waitForScoreVoice();
}

bool EarthriseEngine::waitForScoreVoice() {
	_clockValid = false;
	while (_music.voiceActive(1)) {
		if (!collectRoomKeys())
			return false;
		if (_music.voiceActive(1))
			_system->delayMillis(10);
	}
	return true;
}

bool EarthriseEngine::playRoomStep(bool timedDoor) {
	if (timedDoor)
		return _route.advanceTimedTunnelDoor(_music.voiceActive(1));

	if (!readMoveInput())
		return false;
	if (_roomReplaced)
		return true;
	if (_opening.active())
		return _route.moveActor() && _opening.finishAfterMove(_route);
	if (!_route.move(_music.voiceActive(1)))
		return false;
	if (!_route.decompressing())
		return true;
	return publishRoomEffects() && _route.decompress();
}

Common::Error EarthriseEngine::roomError() const {
	if (!Route::supportsRoom(_state.character.room))
		return Common::Error(Common::kUnknownError, Common::String::format(
				"Room %u is not supported by the Earthrise engine.", _state.character.room));
	return Common::kReadingFailed;
}

Common::Error EarthriseEngine::run() {
	initDebugger();
	const int slot = ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1;
	Common::Array<byte> solCode;
	if (!_cues.load(solCode))
		return Common::kReadingFailed;
	const bool ask = slot < 0 && (!ConfMan.hasKey("copy_protection") || ConfMan.getBool("copy_protection"));
	const uint32 seed = ask ? sampleSeed() : 0;
	const bool cga = Common::parseRenderMode(ConfMan.get("render_mode").c_str()) == Common::kRenderCGA;
	_resources.setGraphicsProfile(cga ? kGraphicsCgaColor : kGraphicsEga);
	initGraphics(kScreenWidth, kScreenHeight);
	_system->getPaletteManager()->setPalette(graphicsPalette(_resources.graphicsProfile()), 0, 16);
	if (ask) {
		if (!_ui.load(_resources))
			return Common::kReadingFailed;
		const OpeningResult result = runManualChallenge(*_system, _ui, solCode, seed, _manualWord);
		memset(_manualWord, 0, sizeof(_manualWord));
		if (result == kOpeningQuit)
			return Common::kNoError;
		if (result != kOpeningCompleted)
			return Common::kReadingFailed;
		// DOS asks at every launch. Remember a pass for this target only.
		ConfMan.setBool("copy_protection", false, _targetName);
		ConfMan.flushToDisk();
	}
	solCode.clear();

	const MidiDriver::DeviceHandle device = MidiDriver::getDeviceHandle(ConfMan.get("music_driver"));
	const bool pcjr = MidiDriver::getDeviceString(device, MidiDriver::kDriverId) == "pcjr";
	const MusicType music = MidiDriver::getMusicType(MidiDriver::detectDevice(MDT_PCSPK | (pcjr ? MDT_PCJR : 0)));
	_soundMode = music == MT_PCJR ? kSoundTandy : kSoundPCSpeaker;
	Audio::Mixer *mixer = music == MT_NULL ? nullptr : _mixer;
	Common::Array<byte> frame;
	if (slot < 0) {
		const OpeningResult result = runSolIntro(*_system, _resources, mixer, _handle,
				_cues, _soundMode, sampleSeed(), frame);
		if (result == kOpeningQuit)
			return Common::kNoError;
		if (result != kOpeningCompleted)
			return Common::kReadingFailed;
	}

	frame.resize(0);
	frame.resize(kScreenWidth * kScreenHeight, canonicalBlack(_resources.graphicsProfile()));
	if ((!_ui.loaded() && !_ui.load(_resources)) || !_text.load(kGameDataDosEnglish) ||
			!drawBootstrapNotice(frame, _ui, _resources.colors(), _text))
		return Common::kReadingFailed;
	_system->copyRectToScreen(frame.begin(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
	_system->updateScreen();
	// DOS leaves "Time Passes..." up during loading, then asks about a restore.
	// Give fast hosts a skippable reading interval that includes loading time.
	const uint32 noticeDeadline = _system->getMillis() + 1600;
	frame.clear();
	if (!_figures.load(_resources) || !_vocabulary.load(_resources))
		return Common::kReadingFailed;
	resetGameState(_state, slot < 0);
	_state.randomSeed = sampleSeed();
	Common::Array<byte> recall;
	if (!text(kTextInitialRecallCommand, recall))
		return Common::kReadingFailed;
	_editor.initializeRecall(Common::move(recall));
	_ready = true;
	if (slot >= 0) {
		if (loadGameState(slot).getCode() != Common::kNoError)
			return Common::kReadingFailed;
	} else {
		_loaded = _route.enter(5, 0, false);
		if (!_loaded)
			return Common::kReadingFailed;
		const OpeningResult result = _opening.runRoom5(_route, *_system, mixer, _handle,
				_cues, _music, _soundMode, _movementKeys, _ui, _text, noticeDeadline);
		if (result == kOpeningQuit)
			return Common::kNoError;
		if (result == kOpeningFailed)
			return Common::kReadingFailed;
	}
	if (mixer) {
		SoundTimeline initial;
		initial.mode = _soundMode;
		_stream = new SoundStream(initial, 22050, true);
		mixer->stopHandle(_handle);
		mixer->playStream(Audio::Mixer::kSFXSoundType, &_handle, _stream, -1,
				Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
	}
	_screenDeadline = _lastAudio = gameTime();
	bool redraw = false;
	while (!shouldQuit()) {
		const uint32 now = gameTime();
		advanceAudio(now);
		if (!_loaded)
			return Common::kReadingFailed;
		if (_state.gameOver && !_route.busy()) {
			_roomReplaced = false;
			_inRoomAction = true;
			const bool finished = postGameMenu();
			_inRoomAction = false;
			if (!finished && !_roomReplaced && !shouldQuit())
				return roomError();
			_clockValid = false;
			continue;
		}
		if (_route.hasEntrySequence()) {
			_roomReplaced = false;
			if (!_route.playEntrySequence()) {
				if (shouldQuit())
					return Common::kNoError;
				if (_roomReplaced)
					continue;
				return roomError();
			}
			_clockValid = false;
			_status.clear();
			if (!publishRoomEffects())
				return Common::kReadingFailed;
			continue;
		}
		if (!_clockValid && !_menuOpen && _lines.empty()) {
			scheduleRoomStep(now);
			_screenDeadline = now;
			_screenRemainder = 0;
			redraw = false;
		}
		if (redraw && (_menuOpen || !_lines.empty() || (int32)(now - _screenDeadline) >= 0)) {
			// Walking and movement-driven doors share the display budget.
			// The next MOVE deadline is already set before the backend refresh.
			advanceScreenDeadline(now);
			present();
			redraw = false;
		}
		Common::Event event;
		_pollingRoomEvents = true;
		while (!_teleportRoom && _system->getEventManager()->pollEvent(event)) {
			if (event.type == Common::EVENT_QUIT || event.type == Common::EVENT_RETURN_TO_LAUNCHER)
				return Common::kNoError;
			if (isMovementInput(event))
				_movementKeys.push(event);
		}
		_pollingRoomEvents = false;
		// The event manager consumes the debugger event inside pollEvent().
		if (_teleportRoom) {
			if (!teleport(_teleportRoom) || !publishRoomEffects())
				return roomError();
			_teleportRoom = 0;
			present();
			_clockValid = false;
			continue;
		}
		if (_menuOpen || !_lines.empty()) {
			if (_movementKeys.empty()) {
				_system->updateScreen();
				_system->delayMillis(10);
				continue;
			}
			if (!handleKey(_movementKeys.pop()) || !publishRoomEffects())
				return Common::kReadingFailed;
			redraw = true;
			continue;
		}
		// Global loading can replace the scene from inside an empty poll.
		if (!_clockValid)
			continue;
		const uint32 beforeWait = gameTime();
		const int32 wait = (int32)(_deadline - beforeWait);
		if (wait > 0) {
			int32 sleep = MIN<int32>(10, wait);
			if (redraw)
				sleep = MIN<int32>(sleep, (int32)(_screenDeadline - beforeWait));
			if (sleep > 0)
				_system->delayMillis(sleep);
			continue;
		}
		const uint16 room = _state.roomNumber;
		const bool timedDoor = _route.tunnelDoorDelay() != 0;
		_roomReplaced = false;
		_inRoomAction = true;
		const bool stepped = playRoomStep(timedDoor);
		_inRoomAction = false;
		if (!stepped) {
			if (shouldQuit())
				return Common::kNoError;
			if (_roomReplaced)
				continue;
			return roomError();
		}
		if (room != _state.roomNumber)
			_status.clear();
		if (!timedDoor && room == _state.roomNumber && !_route.busy() && !_command.empty()) {
			Common::String submitted = Common::move(_command);
			_inRoomAction = true;
			const bool success = executeCommand(submitted);
			_inRoomAction = false;
			if (shouldQuit())
				return Common::kNoError;
			if (_roomReplaced)
				continue;
			if (!success)
				return Common::kReadingFailed;
		}
		if (!publishRoomEffects())
			return Common::kReadingFailed;
		redraw = true;
		if (_menuOpen || !_lines.empty()) {
			_clockValid = false;
		} else {
			redraw = !_route.tunnelDoorDelay();
			if (timedDoor)
				_clockValid = false;
			scheduleRoomStep(gameTime());
		}
	}
	return Common::kNoError;
}

} // End of namespace Earthrise
