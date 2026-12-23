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

#include "slickrock/sound.h"

#include "audio/audiostream.h"
#include "audio/decoders/wave.h"
#include "audio/mixer.h"
#include "common/events.h"
#include "common/rect.h"
#include "common/system.h"
#include "slickrock/script.h"
#include "slickrock/slickrock.h"
#include "slickrock/srf.h"

namespace SlickRock {

struct Sound::Wave {
	uint slot;
	uint16 scene, id, channel;
	bool interruptible, looping;
	Common::ScopedPtr<Audio::SeekableAudioStream> preload;
	Common::SharedPtr<Cue> ret;
};

struct Sound::Sample {
	explicit Sample(const WavePtr &owner) : wave(owner), state(kQueued), radius(0), lastTrack(0) {}

	WavePtr wave;
	enum {
		kQueued,
		kPlaying,
		kStopped
	} state;
	Audio::SoundHandle handle;
	Common::SharedPtr<Cue> ret;
	Common::Point origin;
	int radius;
	uint32 lastTrack;
};

Sound::Sound(SlickRockEngine &engine) : _engine(engine), _mixer(*g_system->getMixer()) {
}

Sound::~Sound() {
	clear();
}

void Sound::clear() {
	for (uint i = 0; i < _samples.size(); ++i) {
		if (_samples[i].state == Sample::kPlaying)
			_mixer.stopHandle(_samples[i].handle);
	}
	_samples.clear();
	_waves.clear();
}

void Sound::load(uint16 id, uint16 scene) {
	Srf &srf = _engine.srf();
	uint slot = 0;
	while (slot < _waves.size() && _waves[slot])
		++slot;
	if (slot == _waves.size())
		_waves.push_back(WavePtr());

	WavePtr &wave = _waves[slot];
	wave.reset(new Wave());
	wave->slot = slot;
	wave->scene = scene;
	wave->id = id;
	wave->channel = _engine.isCongo() ? srf.number(id, "Channel") : 0;
	wave->interruptible = srf.number(id, "fInterruptible") != 0;
	wave->looping = srf.number(id, "fLoop") != 0;
	if (srf.number(id, "fPreload"))
		prepare(*wave);
}

void Sound::unload(uint16 scene) {
	// Queued and playing samples keep their declaration registered.
	for (uint i = 0; i < _waves.size(); ++i) {
		WavePtr &wave = _waves[i];
		if (wave && wave->scene == scene) {
			wave->scene = 0;
			if (wave.unique())
				wave.reset();
		}
	}
}

void Sound::retire(uint index) {
	WavePtr &wave = _waves[_samples[index].wave->slot];
	_samples.remove_at(index);
	if (!wave->scene && wave.unique())
		wave.reset();
}

bool Sound::prepare(Wave &wave) {
	if (wave.preload)
		return true;
	Srf &srf = _engine.srf();
	Common::SeekableReadStream *input = srf.stream(srf.child(wave.id, "wave"));
	if (!input)
		return false;
	wave.preload.reset(Audio::makeWAVStream(input, DisposeAfterUse::YES));
	return wave.preload.get() != nullptr;
}

// Project Congo's default Miles master and sample levels onto the mixer.
static byte congoVolume(int volume) {
	return (volume * 100 / 127) * Audio::Mixer::kMaxChannelVolume / 127;
}

bool Sound::startPending() {
	const bool congo = _engine.isCongo();
	uint16 busy = 0;
	for (uint i = 0; i < _samples.size(); ++i) {
		Sample &sample = _samples[i];
		Wave &wave = *sample.wave;
		// Congo shifts a WORD. Channels 16..31 can overlap.
		const uint16 mask = wave.channel < 16 ? 1U << wave.channel : 0;
		if (sample.state != Sample::kQueued) {
			busy |= mask;
			continue;
		}
		if (busy & mask)
			continue;

		if (!_mixer.isReady() || !prepare(wave)) {
			retire(i);
			return false;
		}
		const uint loops = congo ? 0 : 1000;
		Audio::AudioStream *stream = Audio::makeLoopingAudioStream(wave.preload.release(), wave.looping ? loops : 1);
		byte volume = Audio::Mixer::kMaxChannelVolume;
		if (congo)
			volume = congoVolume(100);
		_mixer.playStream(Audio::Mixer::kSFXSoundType, &sample.handle, stream, -1, volume);
		if (sample.handle == Audio::SoundHandle()) {
			retire(i);
			return false;
		}
		sample.state = Sample::kPlaying;
		busy |= mask;
		if (!congo)
			break;
	}
	return true;
}

void Sound::stop(uint index) {
	Sample &sample = _samples[index];
	_mixer.stopHandle(sample.handle);
	if (_engine.isCongo()) {
		// Miles releases the channel on the later end-of-sample message.
		sample.ret.reset();
		sample.state = Sample::kStopped;
	} else {
		// WinMM stop drains the current completion without starting the FIFO.
		sample.wave->ret.reset();
		retire(index);
	}
}

uint32 Sound::play(const WavePtr &wave, const Cue &cue, bool track) {
	const bool congo = _engine.isCongo();
	if (!_mixer.isReady())
		return 0x11;
	Sample request(wave);
	if (track) {
		int x, y;
		if (sscanf(cue.get("OrgX").c_str(), "%d %d", &x, &y) != 2 || cue.get("ValL").empty())
			return 0x12;
		request.origin = Common::Point(x, y);
		request.radius = (int16)cue.number("ValL");
		request.lastTrack = _engine.now();
	}

	for (uint i = 0; i < _samples.size(); ++i) {
		const Sample &sample = _samples[i];
		if (sample.wave == wave && (track || (!congo && sample.state == Sample::kQueued && wave->ret)))
			return 0x1a;
	}
	if (congo && (_samples.size() >= 14 || !prepare(*wave)))
		return 0x1e;

	for (uint i = 0; i < _samples.size(); ++i) {
		const Sample &sample = _samples[i];
		if (sample.state == Sample::kPlaying && sample.wave->channel == wave->channel) {
			if (sample.wave->interruptible)
				stop(i);
			break;
		}
	}

	if (congo)
		request.ret = cue.ret;
	_samples.push_back(request);
	if (!startPending())
		return congo ? 0x1e : 0xa3;
	// Hyperman stores RetC on the wave itself. An omitted field leaves it intact.
	if (!congo && cue.ret)
		wave->ret = cue.ret;
	return cue.ret ? 1 : 0;
}

uint32 Sound::handle(const Common::String &port, const Common::String &command, const Cue &cue) {
	const bool congo = _engine.isCongo();
	if (port != "$audio.wave" && !(port == "$audio" && command == "play"))
		return 0;
	const Common::String name = cue.get("ResI");
	if (command == "play" || command == "load" || (congo && command == "track")) {
		if (name.empty())
			return 0x12;
		for (uint i = 0; i < _waves.size(); ++i) {
			const WavePtr &wave = _waves[i];
			if (!wave || _engine.srf().name(wave->id) != name)
				continue;
			if (command == "load")
				return prepare(*wave) ? 0 : 0xa3;
			return play(wave, cue, command == "track");
		}
		return 0xa3;
	}

	if (!congo) {
		if ((command == "stop" || command == "flush") &&
			!_samples.empty() && _samples.front().state == Sample::kPlaying)
			stop(0);
		if (command == "flush") {
			while (!_samples.empty())
				retire(_samples.size() - 1);
		}
	} else if (command == "stop" || command == "pause" || command == "resume") {
		const int channel = command == "stop" ? cue.number("Chan", -1) : -1;
		for (uint i = 0; i < _samples.size(); ++i) {
			Sample &sample = _samples[i];
			if (sample.state != Sample::kPlaying)
				continue;
			if (channel >= 0 && sample.wave->channel != channel)
				continue;
			if (channel < 0 && !name.empty() && _engine.srf().name(sample.wave->id) != name)
				continue;
			if (command == "stop")
				stop(i);
			else
				_mixer.pauseHandle(sample.handle, command == "pause");
		}
	}
	return 0;
}

bool Sound::tick() {
	for (uint i = 0; i < _samples.size(); ++i) {
		Sample &sample = _samples[i];
		if (sample.state == Sample::kQueued)
			continue;
		if (sample.state == Sample::kPlaying && _mixer.isSoundHandleActive(sample.handle)) {
			if (sample.radius && _engine.now() - sample.lastTrack >= 20) {
				sample.lastTrack = _engine.now();
				const double distance = sample.origin.sqrDist(g_system->getEventManager()->getMousePos());
				const int volume = (int)(100 * exp(-0.693 * distance / (sample.radius * sample.radius)));
				_mixer.setChannelVolume(sample.handle, congoVolume(volume));
			}
			continue;
		}
		Common::SharedPtr<Cue> &ret = _engine.isCongo() ? sample.ret : sample.wave->ret;
		if (ret) {
			_engine.post(*ret);
			ret.reset();
		}
		retire(i);
		startPending();
		return true;
	}
	return false;
}

} // End of namespace SlickRock
