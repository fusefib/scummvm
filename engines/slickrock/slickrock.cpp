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

#include "slickrock/slickrock.h"

#include "common/archive.h"
#include "common/config-manager.h"
#include "common/endian.h"
#include "common/events.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/list.h"
#include "common/serializer.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "graphics/pixelformat.h"
#include "video/video_decoder.h"

namespace SlickRock {

// The activity tables are ordinary data in NE segments, not resources.
bool readModuleData(const char *fileName, uint segment, uint offset, byte *dst, uint length) {
	Common::File file;
	if (!file.open(Common::Path(fileName)) || file.readUint16BE() != 0x4d5a || !file.seek(0x3c))
		return false;
	const uint32 header = file.readUint32LE();
	byte ne[0x34];
	if (!file.seek(header) || file.read(ne, sizeof(ne)) != sizeof(ne) || READ_BE_UINT16(ne) != 0x4e45)
		return false;
	const uint shift = READ_LE_UINT16(ne + 0x32);
	if (!segment || segment > READ_LE_UINT16(ne + 0x1c) || shift > 16)
		return false;
	if (!file.seek((int64)header + READ_LE_UINT16(ne + 0x22) + (segment - 1) * 8))
		return false;
	const int64 base = (int64)file.readUint16LE() << shift;
	const uint size = file.readUint16LE();
	if (!base || offset > size || length > size - offset || base + size > file.size())
		return false;
	return file.seek(base + offset) && file.read(dst, length) == length && !file.err();
}

SlickRockEngine::SlickRockEngine(OSystem *system, bool congo)
	: Engine(system), _congo(congo), _pauseStart(0), _pausedTime(0),
	  _state(*this), _stage(*this), _inventory(*this, _stage), _sound(*this), _midi(*this),
	  _serial(0), _depth(0),
	  _changing(false), _mousePending(false), _failure(Common::kNoError), _movie(nullptr), _movieId(0),
	  _spriteMovie(false), _holdSprites(false), _spriteWait(false), _firstFrame(0) {
}

SlickRockEngine::~SlickRockEngine() {
	delete _movie;
}

bool SlickRockEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsReturnToLauncher ||
		   (_congo && (feature == kSupportsLoadingDuringRuntime || feature == kSupportsSavingDuringRuntime));
}

uint32 SlickRockEngine::now() const {
	// Saves taken inside the menu need the time left when it opened.
	return (isPaused() ? _pauseStart : _system->getMillis()) - _pausedTime;
}

void SlickRockEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	if (pause)
		_pauseStart = _system->getMillis();
	else
		_pausedTime += _system->getMillis() - _pauseStart;
	if (_movie)
		_movie->pauseVideo(pause);
	if (_congo)
		_midi.setPaused(pause);
}

void SlickRockEngine::syncSoundSettings() {
	Engine::syncSoundSettings();
	if (_congo)
		_midi.syncVolume();
}

Common::Error SlickRockEngine::run() {
	if (!_srf.open(Common::Path(_congo ? "CONGO.SRF" : "HM0509A.SRF"), _congo))
		return Common::kNoGameDataFoundError;

	const Common::FSNode folder(ConfMan.getPath("path"));
	SearchMan.addSubDirectoryMatching(folder, "MOVIES", 0, _congo ? 3 : 1);
	if (_congo)
		SearchMan.addSubDirectoryMatching(folder, "MUSIC");
	// Hyperman's AVI window can play in high color even though the
	// surrounding stage is indexed. Cinepak supports 16 and 32 bpp.
	Graphics::PixelFormat format = Graphics::PixelFormat::createFormatCLUT8();
	if (!_congo) {
		const Common::List<Graphics::PixelFormat> formats = _system->getSupportedFormats();
		for (Common::List<Graphics::PixelFormat>::const_iterator i = formats.begin(); i != formats.end(); ++i) {
			if (i->bytesPerPixel == 2 || i->bytesPerPixel == 4) {
				format = *i;
				break;
			}
		}
	}
	initGraphics(_congo ? 640 : 512, _congo ? 480 : 384, &format);
	CursorMan.showMouse(true);
	if (_congo)
		_inventory.init();
	enter(1, Common::String());

	while (!shouldQuit() && _failure.getCode() == Common::kNoError) {
		// The Windows loop gives the producer one turn between messages.
		// A mouse cue can stop a wave before its completion is delivered.
		const bool suspendStage = _congo && _movie && !_spriteMovie;
		bool busy = false;
		if (!_panelPause.isActive() && (!_restore || _posts.empty())) {
			busy = poll() || _state.tick(now()) || (!suspendStage && _stage.tick(now())) ||
				   _sound.tick() || (_congo && _midi.tick()) || updateMovie(false);
		}
		if (!_posts.empty() && !shouldQuit()) {
			Cue cue = _posts.pop();
			dispatch(cue);
		} else if (!busy) {
			_system->delayMillis(5);
		}
	}
	if (_panelPause.isActive())
		_panelPause.clear();
	return _failure;
}

bool SlickRockEngine::poll() {
	Common::Event event;
	bool received = _eventMan->pollEvent(event);
	if (!_congo && received && event.type == Common::EVENT_MOUSEMOVE) {
		// Hyperman only samples the position on motion. Keep the last
		// position before a button press, including over the PDA movie.
		// Congo sends script events when entering and leaving regions.
		Common::Point pos;
		do {
			pos = event.mouse;
			received = _eventMan->pollEvent(event);
		} while (received && event.type == Common::EVENT_MOUSEMOVE);
		_mousePending = false;
		if (!windowActive() || !_window.contains(pos))
			_stage.mouse(pos, false);
		// The Win16 pointer moved independently of RKSTAGE. A still
		// scene can go seconds without another paint.
		if (!_stage.pointerHidden())
			_system->updateScreen();
	}
	if (!received) {
		// RKDIRECT 1:36da coalesces requests to recheck a stationary
		// pointer. A region can change again before this move arrives.
		if (!_mousePending)
			return false;
		event.type = Common::EVENT_MOUSEMOVE;
		event.mouse = _eventMan->getMousePos();
	}

	switch (event.type) {
	case Common::EVENT_LBUTTONUP:
		if (_congo)
			nudgeMouse();
		break;
	case Common::EVENT_MOUSEMOVE:
	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_RBUTTONDOWN:
		if (event.type == Common::EVENT_MOUSEMOVE)
			_mousePending = false;
		if (_congo && windowActive() && event.type == Common::EVENT_MOUSEMOVE) {
			// SMKVIDEO 4:1622 clips steering to the movie window.
			if (_branch.interactive() && !_window.contains(event.mouse)) {
				_window.constrain(event.mouse.x, event.mouse.y, 1, 1);
				_system->warpMouse(event.mouse.x, event.mouse.y);
			}
			_branch.mouse(_movie->getCurFrame() + 1, event.mouse.x - _window.left, _window.width());
			if (CursorMan.isVisible())
				_system->updateScreen();
			break;
		}
		if (_congo && event.type == Common::EVENT_RBUTTONDOWN) {
			if (!_stage.pointerHidden() && !windowActive())
				post(Cue("RightMouseButton", "press"));
			break;
		}
		if (!windowActive() || !_window.contains(event.mouse))
			_stage.mouse(event.mouse, event.type != Common::EVENT_MOUSEMOVE);
		if (event.type == Common::EVENT_MOUSEMOVE && !_stage.pointerHidden())
			_system->updateScreen();
		break;
	case Common::EVENT_KEYDOWN:
		if (_congo && (event.kbd.keycode == Common::KEYCODE_ESCAPE || event.kbd.keycode == Common::KEYCODE_F1)) {
			Cue key("KeyPress", event.kbd.keycode == Common::KEYCODE_ESCAPE ? "ESC" : "F1");
			send(key);
		}
		break;
	default:
		break;
	}
	return true;
}

void SlickRockEngine::setValue(const char *name, int value) {
	Cue set("$state.variable", "set");
	set.text += Common::String::format("\tVarI\t%s\tValL\t%d", name, value);
	send(set);
}

uint32 SlickRockEngine::send(Cue &cue) {
	if (_congo)
		cue.expand(_state);
	return dispatch(cue);
}

void SlickRockEngine::post(const Cue &cue) {
	Cue queued(cue);
	if (_congo)
		queued.expand(_state);
	_posts.push(queued);
}

uint32 SlickRockEngine::dispatch(const Cue &cue) {
	if (_depth >= 64) {
		_failure = Common::Error(Common::kReadingFailed, "Recursive SlickRock script");
		return 0;
	}

	Common::String port = cue.get("Port");
	const Common::String command = cue.get("CueI");
	if (command.empty())
		return 0x12;

	// WORKAROUND: Microscope's scroll and slide controls have separate
	// input locks but share ButtonTimer. Replacing a pending release
	// leaves the other controls locked for the rest of the visit.
	if (!_congo && command == "mouse down" && port != "On" &&
		_srf.name(cue.scene) == "Microscope" && (value("IsScrollInhibited") || value("IsMouseInhibited")))
		return 0;

	// An absent port is resolved against the modules' default ports.
	// The Woods scripts use "POrt", so animate reaches the Stage here.
	if (port.empty() && command == "animate")
		port = "$stage";
	if (port == "$state" || port == "$state.variable" || port == "$state.timer")
		return _state.handle(port, command, cue);
	if (port == "$stage" || port.hasPrefix("$stage."))
		return _stage.handle(port, command, cue);
	if (port == "$audio" || port == "$audio.wave")
		return _sound.handle(port, command, cue);
	if (_congo && port == "$audio.midi")
		return _midi.handle(command, cue);
	if (port == "$digvideo" || port == "$smkvideo" || port == "$smksprite")
		return movie(command, cue, port == "$smksprite");
	if (port == "$play")
		return play(command, cue);
	if (_congo && (port == "$inventory" || port == "$director.mouse"))
		return _inventory.handle(port, command, cue);
	if (!_congo && port == "$mine")
		return _mine.handle(*this, command);
	if (!_congo && port == "$balloon") {
		if (!_balloon.handle(*this, command))
			_failure = Common::Error(Common::kReadingFailed, "RKBALOON.ROC");
		return 0;
	}
	if (port == "$director" && command == "terminate") {
		quitGame();
		return 0;
	}
	if (!_congo && port == "$director")
		return desk(command, cue);
	if (_congo && port == "$director" && command == "restore") {
		if (!_restore)
			return 0x12;
		restoreCongo();
		return 0;
	}
	if (_congo && port == "$director" && command == "pause") {
		if (!_panelPause.isActive())
			_panelPause = pauseEngine();
		return 0;
	}
	if (_congo && port == "$director" && command == "resume") {
		if (_panelPause.isActive())
			_panelPause.clear();
		return 0;
	}
	if (_congo && port == "$panel" && command == "dismiss")
		return 0;
	if (port.hasPrefix("$")) {
		warning("SlickRock: Unhandled %s / %s in %s", port.c_str(), command.c_str(), _srf.name(cue.scene).c_str());
		return 0;
	}

	const uint32 key = Script::key(port, command);
	++_depth;
	for (uint i = 0; i < _scenes.size(); ++i) {
		// A synchronous send may unload the calling scene.
		Common::SharedPtr<Script> script = _scenes[i].script;
		if (script && (!cue.target || cue.target == script->_serial))
			script->receive(*this, key);
	}
	--_depth;
	return 0;
}

Common::Error SlickRockEngine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	if (isAutosave)
		return Common::kWritingFailed;
	Common::Serializer s(nullptr, stream);
	if (_congo)
		return canSaveGameStateCurrently() && syncCongo(s) ? Common::kNoError : Common::kWritingFailed;
	if (_scenes.size() < 2 || _srf.name(_scenes[1].id) != "SaveRestore")
		return Common::kWritingFailed;
	stream->writeUint32BE(MKTAG('H', 'Y', 'P', 'M'));
	s.syncVersion(1);
	stream->writeDoubleLE(_balloon.gas());
	return _state.syncDesk(s) ? Common::kNoError : Common::kWritingFailed;
}

Common::Error SlickRockEngine::loadGameStream(Common::SeekableReadStream *stream) {
	Common::Serializer s(stream, nullptr);
	if (_congo)
		return canLoadGameStateCurrently() && syncCongo(s) ? Common::kNoError : Common::kReadingFailed;
	if (_scenes.size() < 2 || _srf.name(_scenes[1].id) != "SaveRestore")
		return Common::kReadingFailed;
	if (stream->readUint32BE() != MKTAG('H', 'Y', 'P', 'M') || !s.syncVersion(1) || s.getVersion() != 1)
		return Common::kReadingFailed;
	const double gas = stream->readDoubleLE();
	if (!(gas >= 0 && gas <= 2) || !_state.syncDesk(s))
		return Common::kReadingFailed;
	_balloon.setGas(gas);
	return Common::kNoError;
}

} // End of namespace SlickRock
