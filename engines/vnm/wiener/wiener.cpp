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

#include "vnm/wiener/wiener.h"
#include "vnm/wiener/animation.h"
#include "vnm/wiener/clock.h"
#include "vnm/wiener/options.h"
#include "vnm/program.h"
#include "vnm/resource.h"
#include "vnm/wiener/script.h"
#include "vnm/wiener/sound.h"
#include "vnm/wiener/text.h"
#include "backends/keymapper/keymapper.h"
#include "common/events.h"
#include "common/file.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"

namespace VNM {

namespace Wiener {

WienerEngine::WienerEngine(OSystem *system) : Engine(system), _clock(nullptr) {
}

WienerEngine::~WienerEngine() {
}

bool WienerEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsReturnToLauncher;
}

int WienerEngine::getAutosaveSlot() const {
	return -1;
}

void WienerEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	if (_clock)
		_clock->pause(pause);
}

Common::Error WienerEngine::run() {
	Common::File *dataFile = new Common::File();
	if (!dataFile->open("WIENER.DTA")) {
		delete dataFile;
		return Common::Error(Common::kNoGameDataFoundError, "WIENER.DTA is required");
	}
	ResourceFile data;
	if (!data.open(dataFile))
		return Common::Error(Common::kReadingFailed, data.getError());

	Program program;
	{
		Common::File *codeFile = new Common::File();
		if (!codeFile->open("WIENER.GNC")) {
			delete codeFile;
			return Common::Error(Common::kNoGameDataFoundError, "WIENER.GNC is required");
		}
		ResourceFile code;
		if (!code.open(codeFile))
			return Common::Error(Common::kReadingFailed, code.getError());
		if (!program.load(code))
			return Common::Error(Common::kReadingFailed, program.getError());
	}

	initGraphics(640, 480);
	CursorMan.setDefaultArrowCursor();
	CursorMan.showMouse(false);
	// Destruction reverses this order: users before resources, sounds before mixer.
	Clock gameClock(*_system);
	Scene scene(data, *_system, gameClock);
	Sound sound(data, gameClock, *_mixer);
	AnimationPlayer animations(program, gameClock, scene, sound);
	Text text(data, scene, gameClock);
	Script script(program, data, gameClock, scene, sound, animations, text, readQuizTimeoutPercent(_targetName));
	_clock = &gameClock;
	gameClock.pause(isPaused());
	Common::Keymap *gameKeys = _eventMan->getKeymapper()->getKeymap("wiener-game");
	Common::Keymap *menuKeys = _eventMan->getKeymapper()->getKeymap("wiener-menu");
	const bool gameKeysEnabled = gameKeys && gameKeys->isEnabled();
	const bool menuKeysEnabled = menuKeys && menuKeys->isEnabled();
	Common::Error result(Common::kNoError);
	Script::State state = Script::kRunning;
	PauseToken pause;
	uint32 lastScreenUpdate = _system->getMillis();
	while (!shouldQuit() && state == Script::kRunning) {
		if (!pause.isActive()) {
			for (uint i = 0; i < script.serviceInterval() && state == Script::kRunning; ++i)
				state = script.step();
			animations.update();
			script.updateGameplayUI();
			if (!scene.present()) {
				result = Common::Error(Common::kReadingFailed, scene.getError());
				break;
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
			if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kActionPause) {
				if (pause.isActive())
					pause.clear();
				else
					pause = pauseEngine();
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

} // End of namespace Wiener

} // End of namespace VNM
