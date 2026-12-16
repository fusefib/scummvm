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

#include "vnm/vnm.h"
#include "vnm/clock.h"
#include "vnm/graphics.h"
#include "vnm/orpheo/sound.h"
#include "vnm/program.h"
#include "vnm/resource.h"
#include "vnm/saves.h"
#include "vnm/script.h"
#include "vnm/sound.h"
#include "vnm/wiener/animation.h"
#include "vnm/wiener/options.h"
#include "vnm/wiener/text.h"
#include "backends/keymapper/keymapper.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/file.h"
#include "common/macresman.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"

namespace VNM {

VNMEngine::VNMEngine(OSystem *system, GameId game, bool alphaDissolves, Common::Platform platform)
	: Engine(system), _game(game), _platform(platform), _alphaDissolves(alphaDissolves), _clock(nullptr), _script(nullptr) {
}

bool VNMEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsReturnToLauncher || (_game != kGameWiener &&
			(feature == kSupportsSavingDuringRuntime || feature == kSupportsLoadingDuringRuntime));
}

int VNMEngine::getAutosaveSlot() const {
	return _game == kGameWiener ? -1 : 0;
}

bool VNMEngine::canLoadGameStateCurrently(Common::U32String *) {
	return _game != kGameWiener && _script && _script->canLoadGame();
}

bool VNMEngine::canSaveGameStateCurrently(Common::U32String *) {
	return _script && _script->canSaveGame(false);
}

bool VNMEngine::canSaveAutosaveCurrently() {
	return _script && _script->canSaveGame(true);
}

static bool validSaveSlot(GameId game, int slot) {
	if (slot < 0)
		return false;
	return (game == kGameIndian && slot <= kIndianSaveFormat.lastNamedSlot) ||
			(game == kGameOrpheo && slot <= kOrpheoSaveFormat.lastNamedSlot);
}

Common::Error VNMEngine::saveGameState(int slot, const Common::String &desc, bool isAutosave) {
	if (!_script || !validSaveSlot(_game, slot) || isAutosave != (slot == 0) || !_script->saveGame(slot, desc))
		return Common::kWritingFailed;
	return Common::kNoError;
}

Common::Error VNMEngine::loadGameState(int slot) {
	if (!canLoadGameStateCurrently() || !validSaveSlot(_game, slot))
		return Common::kReadingFailed;
	// Reading the selected slot must not advance the outgoing game's clock.
	PauseToken pause = pauseEngine();
	return _script->loadGame(slot) ? Common::kNoError : Common::kReadingFailed;
}

void VNMEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	if (_clock)
		_clock->pause(pause);
}

static Common::SeekableReadStream *openGameFile(const char *name, bool mac) {
	return mac ? Common::MacResManager::openFileOrDataFork(name) : SearchMan.createReadStreamForMember(name);
}

Common::Error VNMEngine::run() {
	const bool mac = _platform == Common::kPlatformMacintosh;
	const bool wiener = _game == kGameWiener;
	const bool orpheo = _game == kGameOrpheo;
	if (orpheo)
		SearchMan.addDirectory("orpheo-disc", ConfMan.getPath("path"), 0, 3, false);
	const char *dataName = orpheo ? "AFRAID.DTA" : wiener ? "WIENER.DTA" : "INDIAN.DTA";
	Common::SeekableReadStream *dataFile = openGameFile(dataName, mac);
	if (!dataFile)
		return Common::Error(Common::kNoGameDataFoundError, Common::String::format("%s is required", dataName));
	ResourceFile data(orpheo);
	if (!data.open(dataFile))
		return Common::Error(Common::kReadingFailed, data.getError());

	Program program;
	Common::ScopedPtr<Common::SeekableReadStream> bank;
	if (orpheo) {
		const char *bankName = mac ? "music/music.bin" : "MUSIC.BIN";
		bank.reset(openGameFile(bankName, mac));
		if (!bank)
			return Common::Error(Common::kNoGameDataFoundError, Common::String::format("%s is required", bankName));
		if (bank->readUint32BE() != MKTAG('S', 'B', 'I', 'N'))
			return Common::Error(Common::kReadingFailed, bankName);
		if (!program.load(data))
			return Common::Error(Common::kReadingFailed, program.getError());
	} else {
		const char *codeName = wiener ? "WIENER.GNC" : "INDIAN.GNC";
		Common::File *codeFile = new Common::File();
		if (!codeFile->open(codeName)) {
			delete codeFile;
			return Common::Error(Common::kNoGameDataFoundError, Common::String::format("%s is required", codeName));
		}
		ResourceFile code;
		if (!code.open(codeFile))
			return Common::Error(Common::kReadingFailed, code.getError());
		if (!program.load(code))
			return Common::Error(Common::kReadingFailed, program.getError());
	}

	Graphics::ModeWithFormatList modes;
	if (_system->hasFeature(OSystem::kFeatureCursorPalette)) {
		const Common::List<Graphics::PixelFormat> formats = _system->getSupportedFormats();
		for (int bytes = 4; bytes >= 2; bytes -= 2) {
			for (Common::List<Graphics::PixelFormat>::const_iterator it = formats.begin(); it != formats.end(); ++it) {
				if (it->bytesPerPixel == bytes)
					modes.push_back(Graphics::ModeWithFormat(640, 480, *it));
			}
		}
	}
	const Graphics::ModeWithFormat indexed(640, 480, Graphics::PixelFormat::createFormatCLUT8());
	modes.insert_at(_alphaDissolves ? modes.size() : 0, indexed);
	initGraphicsAny(modes);
	CursorMan.setDefaultArrowCursor();
	CursorMan.showMouse(!wiener);
	// Destruction reverses this order: users before resources, sounds before mixer.
	Clock gameClock(*_system);
	Scene scene(data, *_system, gameClock, !orpheo, _alphaDissolves);
	Sound sound(data, *_mixer, !orpheo);
	Common::ScopedPtr<Orpheo::SoundEvents> soundEvents;
	if (orpheo)
		soundEvents.reset(new Orpheo::SoundEvents(sound, *_mixer, gameClock, mac, *bank));
	Wiener::AnimationPlayer animations(program, gameClock, scene, sound);
	Wiener::Text text(data, scene, gameClock);
	Script script(_game, program, data, gameClock, scene, sound, animations, text,
			wiener ? Wiener::readQuizTimeoutPercent(_targetName) : 100, _platform, soundEvents.get());
	_script = &script;
	_clock = &gameClock;
	gameClock.pause(isPaused());
	Common::Keymap *gameKeys = wiener ? _eventMan->getKeymapper()->getKeymap("wiener-game") : nullptr;
	Common::Keymap *menuKeys = wiener ? _eventMan->getKeymapper()->getKeymap("wiener-menu") : nullptr;
	const bool gameKeysEnabled = gameKeys && gameKeys->isEnabled();
	const bool menuKeysEnabled = menuKeys && menuKeys->isEnabled();
	Common::Error result(Common::kNoError);
	Script::State state = Script::kRunning;
	PauseToken pause;
	uint32 lastScreenUpdate = _system->getMillis();
	while (!shouldQuit() && state == Script::kRunning) {
		if (!pause.isActive()) {
			for (uint i = 0; i < script.serviceInterval() && state == Script::kRunning; ++i) {
				state = script.step();
				if (scene.transitioning() || script.startingSpeech())
					break;
			}
			if (soundEvents)
				soundEvents->update();
			// Wiener resumes its animation with the new voice, as after
			// the original sound start. The cursor is serviced below.
			if (!scene.transitioning() && !script.startingSpeech()) {
				if (wiener) {
					animations.update();
					script.updateGameplayUI();
				}
				if (!scene.present()) {
					result = Common::Error(Common::kReadingFailed, scene.getError());
					break;
				}
			}
		}
		Common::Event event;
		for (;;) {
			// Name entry consumes literal keys, not remapped buzzers or answers.
			if (gameKeys)
				gameKeys->setEnabled(gameKeysEnabled && !text.active());
			if (menuKeys)
				menuKeys->setEnabled(menuKeysEnabled && !text.active());
			if (!_eventMan->pollEvent(event))
				break;
			if (event.type == Common::EVENT_QUIT || event.type == Common::EVENT_RETURN_TO_LAUNCHER) {
				state = Script::kFinished;
				break;
			}
			if (wiener && event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == Wiener::kActionPause) {
				if (pause.isActive())
					pause.clear();
				else
					pause = pauseEngine();
			} else if (pause.isActive() && event.type == Common::EVENT_MAINMENU) {
				// The event manager forwards the menu action during an engine pause.
				openMainMenuDialog();
			} else if (!pause.isActive()) {
				script.handleEvent(event);
			}
		}
		// The software cursor needs updates even when the scene has no damage.
		const uint32 now = _system->getMillis();
		if (now - lastScreenUpdate >= 16) {
			_system->updateScreen();
			lastScreenUpdate = now;
		}
		_system->delayMillis(1);
	}
	_script = nullptr;
	_clock = nullptr;
	if (gameKeys)
		gameKeys->setEnabled(gameKeysEnabled);
	if (menuKeys)
		menuKeys->setEnabled(menuKeysEnabled);
	if (result.getCode() != Common::kNoError)
		return result;
	if (state == Script::kUnsupported)
		return Common::Error(Common::kUnsupportedGameidError, script.getError());
	if (state == Script::kInvalidData)
		return Common::Error(Common::kReadingFailed, script.getError());
	return result;
}

} // End of namespace VNM
