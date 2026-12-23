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

#include "slickrock/congo/midi.h"

#include "audio/midiparser.h"
#include "common/file.h"
#include "common/mutex.h"
#include "common/ptr.h"
#include "slickrock/slickrock.h"
#include "slickrock/srf.h"

namespace SlickRock {

Midi::Midi(SlickRockEngine &engine) : _engine(engine), _scene(0), _current(0), _pending(0),
		_paused(false), _fading(false), _fadeStart(0), _volume(0) {
}

Midi::~Midi() {
	if (_driver)
		_driver->setTimerCallback(nullptr, nullptr);
	stop();
}

void Midi::unload(uint16 scene) {
	// Both discs declare all music in GMIDI. On restore the old parser
	// keeps playing, but even the same song is a new declaration.
	if (_scene == scene)
		_scene = _current = _pending = 0;
}

void Midi::syncVolume() {
	Audio::MidiPlayer::syncVolume();
	_volume = getVolume();
}

void Midi::setPaused(bool paused) {
	Common::StackLock lock(_mutex);
	if (_parser) {
		if (paused || _paused)
			_parser->pausePlaying();
		else
			_parser->resumePlaying();
	}
}

void Midi::start(uint16 id) {
	if (!_driver) {
		createDriver();
		if (_driver->open() != 0)
			return;
		if (_nativeMT32)
			_driver->sendMT32Reset();
		else
			_driver->sendGMReset();
		_driver->setTimerCallback(this, timerCallback);
	}
	if (!_driver->isOpen())
		return;

	// The .MID files referenced by the descriptors contain XMIDI.
	const Srf &srf = _engine.srf();
	Common::ScopedPtr<MidiParser> parser(MidiParser::createParser_XMIDI());
	Common::File file;
	if (!file.open(Common::Path(srf.info(id, "PathName"))))
		return;
	const int64 size = file.size();
	if (size < 12 || size > 16 * 1024 * 1024 || parser->determineDataSize(&file) != size || !file.seek(0))
		return;
	_data.resize(size);
	if (file.read(_data.begin(), size) != size || !parser->loadMusic(_data.begin(), size))
		return;
	parser->setMidiDriver(this);
	parser->setTimerRate(_driver->getBaseTempo());
	parser->property(MidiParser::mpAutoLoop, srf.number(id, "fLoop"));
	syncVolume();

	Common::StackLock lock(_mutex);
	_current = id;
	_parser = parser.release();
	_isPlaying = true;
	_paused = false;
}

void Midi::fade() {
	if (_parser && !_fading) {
		_fading = true;
		_fadeStart = _engine.now();
	}
}

void Midi::handle(const Common::String &command, const Common::String &name) {
	if (command == "play") {
		const Srf &srf = _engine.srf();
		const uint16 id = srf.child(_scene, name);
		if (id == _current || srf.type(id) != ".audio.midi" ||
				!Common::File::exists(Common::Path(srf.info(id, "PathName"))))
			return;
		if (!_parser) {
			start(id);
		} else {
			fade();
			_pending = id;
		}
	} else if (command == "stop") {
		fade();
	} else if (_parser && !_fading && (command == "pause" || command == "resume")) {
		_paused = command == "pause";
		setPaused(_paused);
	}
}

void Midi::endOfTrack() {
	// The driver holds the player mutex. Retire the parser on the game thread.
	_isPlaying = false;
}

bool Midi::tick() {
	if (!_parser)
		return false;
	if (_fading) {
		const uint32 elapsed = _engine.now() - _fadeStart;
		if (elapsed < 750) {
			setVolume(_volume * (750 - elapsed) / 750);
			return false;
		}
	} else {
		Common::StackLock lock(_mutex);
		if (_isPlaying)
			return false;
	}

	stop();
	_current = 0;
	_fading = false;
	if (_pending) {
		start(_pending);
		_pending = 0;
	}
	return true;
}

} // End of namespace SlickRock
