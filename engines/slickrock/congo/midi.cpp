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
#include "slickrock/script.h"
#include "slickrock/slickrock.h"
#include "slickrock/srf.h"

namespace SlickRock {

struct Midi::Track {
	uint16 id, scene;
	Common::Array<byte> data;
	Common::SharedPtr<Cue> ret;
};

Midi::Midi(SlickRockEngine &engine) : _engine(engine), _paused(false), _fading(false), _fadeStart(0), _volume(0) {
}

Midi::~Midi() {
	if (_driver)
		_driver->setTimerCallback(nullptr, nullptr);
	stop();
}

void Midi::load(uint16 id, uint16 scene) {
	// RKAUDIO ignores fPreload for MIDI. Only PLAY reads the sequence.
	if (!Common::File::exists(Common::Path(_engine.srf().info(id, "PathName"))))
		return;
	TrackPtr track(new Track());
	track->id = id;
	track->scene = scene;
	_tracks.push_back(track);
}

void Midi::unload(uint16 scene) {
	// Active playback holds its own reference until completion.
	for (uint i = _tracks.size(); i > 0; --i) {
		if (_tracks[i - 1]->scene != scene)
			continue;
		if (_pending == _tracks[i - 1])
			_pending.reset();
		_tracks.remove_at(i - 1);
	}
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

bool Midi::start(const TrackPtr &track) {
	if (!_driver) {
		createDriver();
		if (_driver->open() != 0)
			return false;
		if (_nativeMT32)
			_driver->sendMT32Reset();
		else
			_driver->sendGMReset();
		_driver->setTimerCallback(this, timerCallback);
	}
	if (!_driver->isOpen())
		return false;

	// The .MID files referenced by the descriptors contain XMIDI.
	Srf &srf = _engine.srf();
	Common::ScopedPtr<MidiParser> parser(MidiParser::createParser_XMIDI());
	if (track->data.empty()) {
		Common::File file;
		if (!file.open(Common::Path(srf.info(track->id, "PathName"))))
			return false;
		const int64 size = file.size();
		if (size < 12 || size > 16 * 1024 * 1024 || parser->determineDataSize(&file) != size || !file.seek(0))
			return false;
		track->data.resize(size);
		if (file.read(track->data.begin(), size) != size) {
			track->data.clear();
			return false;
		}
	}
	if (!parser->loadMusic(track->data.begin(), track->data.size()))
		return false;
	parser->setMidiDriver(this);
	parser->setTimerRate(_driver->getBaseTempo());
	parser->property(MidiParser::mpAutoLoop, srf.number(track->id, "fLoop"));
	syncVolume();

	Common::StackLock lock(_mutex);
	_current = track;
	_parser = parser.release();
	_isPlaying = true;
	_paused = false;
	return true;
}

void Midi::fade() {
	if (_current && !_fading) {
		_fading = true;
		_fadeStart = _engine.now();
	}
}

uint32 Midi::handle(const Common::String &command, const Cue &cue) {
	const Common::String name = cue.get("ResI");
	if (command == "play") {
		if (name.empty())
			return 0x12;
		for (uint i = 0; i < _tracks.size(); ++i) {
			const TrackPtr &track = _tracks[i];
			if (!_engine.srf().name(track->id).equalsIgnoreCase(name))
				continue;
			if (!_current) {
				if (!start(track))
					return 0xaa;
			} else if (track != _current) {
				fade();
				_pending = track;
			} else if (_fading) {
				return 0x1a;
			}
			track->ret = cue.ret;
			return cue.ret ? 1 : 0;
		}
		return 0xaa;
	}
	if (command == "stop") {
		if (name.empty() || (_current && _engine.srf().name(_current->id).equalsIgnoreCase(name)))
			fade();
	} else if (_current && !_fading && (command == "pause" || command == "resume")) {
		_paused = command == "pause";
		setPaused(_paused);
	}
	return 0;
}

void Midi::endOfTrack() {
	// The driver holds the player mutex. Retire the parser on the game thread.
	_isPlaying = false;
}

bool Midi::tick() {
	if (!_current)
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
	if (!_fading && _current->ret)
		_engine.post(*_current->ret);
	_current->ret.reset();
	_current.reset();
	_fading = false;
	if (_pending) {
		start(_pending);
		_pending.reset();
	}
	return true;
}

} // End of namespace SlickRock
