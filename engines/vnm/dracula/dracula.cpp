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

#include "vnm/dracula/dracula.h"
#include "audio/audiostream.h"
#include "audio/decoders/raw.h"
#include "common/archive.h"
#include "common/events.h"
#include "common/substream.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"

namespace VNM {

namespace Dracula {

GameState::GameState() : minutes(520260), pendingScene(-1), inSlot(0), pendingJournal(-1) {
	memset(flags, 0, sizeof(flags));
}

void GameState::enterHome() {
	// Location zero. The pen commits the journal entry later.
	if (minutes >= 520260 && !flags[0]) {
		flags[0] = true;
		pendingScene = 0;
		inSlot = 5;
		pendingJournal = 4;
	}
}

DraculaEngine::DraculaEngine(OSystem *system, DisplayMode mode)
	: Engine(system), _mode(mode), _screen(*system, _catalog, _art, mode), _movie(*_mixer),
	_view(kOpening), _seed(system->getMillis()) {
}

bool DraculaEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsReturnToLauncher;
}

uint DraculaEngine::randomBelow(uint limit) {
	_seed = _seed * 1103515245U + 12345;
	return (((_seed >> 16) & 0x7fff) * limit) >> 15;
}

bool DraculaEngine::drawHome() {
	_screen.clear();
	if (!_screen.still(_room[2]))
		return false;
	// Neither sleep nor telegrams are available at the opening date.
	for (uint i = 3; i <= 8; ++i) {
		if (!_screen.button(_room[i], i == 3 ? kLeave : kNone, i >= 7 ? 1 : 0, i >= 7))
			return false;
	}
	return true;
}

bool DraculaEngine::home() {
	_mixer->stopHandle(_ambience);
	_movie.close();
	CursorMan.showMouse(true);
	_view = kHome;
	if (!drawHome())
		return false;

	// Both encounter and arrival dispatch draw once even when the
	// current location has no probabilistic rule.
	randomBelow(100);
	_state.enterHome();
	if (_state.pendingScene < 0)
		return true;

	const Common::Path movie = readPath(_scenes, _state.pendingScene);
	_state.pendingScene = -1;
	_view = kEncounter;
	// In VGA the Close button overlaps the left edge of the movie border.
	return readWords(_catalog, _room[9], _player, ARRAYSIZE(_player)) &&
			_movie.open(movie, _player + 2, _player[5] != 0, getTotalPlayTime()) &&
			_movie.update(_screen, getTotalPlayTime()) && transport();
}

bool DraculaEngine::transport() {
	return _screen.slider(_player[7], _player[15]) &&
			_screen.button(_player[8], kClose) && _screen.button(_player[9], kRestart) &&
			playButtons() && _screen.button(_player[12], kStop) &&
			_screen.button(_player[13], kNone) && _screen.button(_player[14], kNone);
}

bool DraculaEngine::playButtons() {
	const bool stopped = _view == kStopped;
	const bool playing = !stopped && !_movie.ended() && !_movie.paused();
	return _screen.button(_player[10], kPlay, 0, playing) &&
			_screen.button(_player[11], kPause, !stopped && _movie.paused() ? 1 : 0, stopped);
}

bool DraculaEngine::outside() {
	_movie.close();
	_view = kOutside;
	_screen.clear();
	uint16 composite;
	uint16 parts[9];
	if (!readWords(_catalog, _address[3], &composite, 1) ||
			!readWords(_catalog, composite, parts, ARRAYSIZE(parts)) || !_screen.still(parts[0]))
		return false;
	// The two controls on the photograph are carriage and interior.
	for (uint i = 1; i < ARRAYSIZE(parts); ++i) {
		if (!_screen.button(parts[i], i == 2 ? kEnter : kNone))
			return false;
	}
	randomBelow(100);
	return playAmbience();
}

bool DraculaEngine::playAmbience() {
	const uint sound = _address[5] + randomBelow(_address[6]);
	Common::ScopedPtr<Common::SeekableReadStream> in(_sounds.readResource(sound));
	if (!in || in->size() <= 8 || in->readUint32BE() != 22050 || in->readUint32BE() != 0)
		return false;
	const uint32 end = in->size();
	Common::SeekableReadStream *pcm = new Common::SeekableSubReadStream(in.release(), 8, end, DisposeAfterUse::YES);
	_mixer->playStream(Audio::Mixer::kSFXSoundType, &_ambience, Audio::makeRawStream(pcm, 22050, Audio::FLAG_UNSIGNED));
	return true;
}

bool DraculaEngine::act(uint action) {
	switch (action) {
	case kLeave:
		return outside();
	case kEnter:
		return home();
	case kClose:
		_movie.close();
		_view = kHome;
		return drawHome();
	case kStop:
		_movie.stop();
		_view = kStopped;
		return drawHome() && transport();
	case kRestart:
	case kPlay:
	case kPause:
		if (action == kRestart || _view == kStopped) {
			_view = kEncounter;
			return _movie.restart(getTotalPlayTime()) &&
					_movie.update(_screen, getTotalPlayTime()) && transport();
		}
		_movie.pause(action == kPause && !_movie.paused(), getTotalPlayTime());
		return playButtons();
	default:
		return true;
	}
}

bool DraculaEngine::update() {
	if (_view == kOutside)
		return _mixer->isSoundHandleActive(_ambience) || playAmbience();
	if (_view != kOpening && _view != kEncounter)
		return true;
	const bool ended = _movie.ended();
	if (!_movie.update(_screen, getTotalPlayTime()))
		return false;
	if (_view == kOpening)
		return !_movie.ended() || home();
	if (!ended && _movie.ended() && !playButtons())
		return false;
	_screen.progress(_movie.frame(), _movie.lastFrame());
	return true;
}

Common::Error DraculaEngine::run() {
	const char *catalog = _mode == kMac ? "RESOURCE.MAC" : _mode == kVGA ? "RESOURCE.VGA" : "RESOURCE.DTA";
	if (!_catalog.open(SearchMan.createReadStreamForMember(catalog)))
		return Common::Error(Common::kReadingFailed, catalog);
	ResourceFile *archives[] = {&_art, nullptr, &_sounds, &_scenes};
	for (uint i = 0; i < ARRAYSIZE(archives); ++i) {
		if (!archives[i])
			continue;
		const Common::Path name = readPath(_catalog, i);
		if (name.empty() || !archives[i]->open(SearchMan.createReadStreamForMember(name)))
			return Common::Error(Common::kReadingFailed, name.toString());
	}
	uint16 shell[3];
	uint16 root[9];
	uint16 intro[3];
	if (!readWords(_catalog, 11, shell, ARRAYSIZE(shell)) || !readWords(_catalog, shell[2], root, ARRAYSIZE(root)) ||
			!readWords(_catalog, root[6], _room, ARRAYSIZE(_room)) ||
			!readWords(_catalog, root[2], _address, ARRAYSIZE(_address)) ||
			!readWords(_catalog, 525, intro, ARRAYSIZE(intro)))
		return Common::kReadingFailed;

	initGraphics(_mode == kVGA ? 320 : 640, _mode == kVGA ? 200 : 480);
	CursorMan.setDefaultArrowCursor();
	CursorMan.showMouse(false);
	// The original continues to the new game if the opening is missing.
	if (!_movie.open(readPath(_catalog, 525, 6), intro, false, getTotalPlayTime()) && !home())
		return Common::kReadingFailed;

	while (!shouldQuit()) {
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			if (_view == kOpening) {
				// Limit the original any-key shortcut to Escape to avoid accidental skips.
				const bool skip = event.type == Common::EVENT_KEYDOWN && !event.kbdRepeat &&
						event.kbd.keycode == Common::KEYCODE_ESCAPE;
				if ((event.type == Common::EVENT_LBUTTONDOWN || skip) && !home())
					return Common::kReadingFailed;
			} else if (!act(_screen.input(event))) {
				return Common::kReadingFailed;
			}
		}
		if (!isPaused() && !update())
			return Common::kReadingFailed;
		_screen.present();
		_system->delayMillis(5);
	}
	_mixer->stopHandle(_ambience);
	return Common::kNoError;
}

} // End of namespace Dracula

} // End of namespace VNM
