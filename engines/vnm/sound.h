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

#ifndef VNM_SOUND_H
#define VNM_SOUND_H

#include "audio/mixer.h"
#include "common/ptr.h"
#include "common/str.h"

namespace Audio {
class AudioStream;
}

namespace Common {
class SeekableReadStream;
}

namespace VNM {

class ResourceFile;

struct SoundSample {
	Common::SharedPtr<byte> pcm;
	uint32 frames, rate, loopStart, loopEnd;

	SoundSample() : frames(0), rate(0), loopStart(0), loopEnd(0) {}
	Audio::AudioStream *createStream() const;
};

class Sound {
public:
	Sound(ResourceFile &resources, Audio::Mixer &mixer, bool windowsRate = true);
	~Sound();

	bool play(uint32 resource, uint channel, uint32 movie = 0, Audio::Mixer::SoundType type = Audio::Mixer::kSFXSoundType);
	void stop(uint channel);
	void stopMovie(uint32 movie);
	bool isActive(uint channel) const;
	bool isStandaloneActive(uint channel) const;
	void setVolume(uint channel, uint32 percent);
	void setOrpheoVolumes(uint master, uint speech);
	void setIndianVolume(uint32 volume);
	uint indianVolume() const { return _indianVolume; }

	Audio::AudioStream *load(uint16 resource);
	Audio::AudioStream *loadStream(Common::SeekableReadStream *input);
	bool readSample(Common::SeekableReadStream *input, SoundSample &sample);
	// Takes ownership of a decoded stream, also used by animation replacement.
	void start(Audio::AudioStream *stream, uint channel, Audio::Mixer::SoundType type = Audio::Mixer::kSFXSoundType);
	bool unsupported() const { return _unsupported; }
	const Common::String &getError() const { return _error; }

private:
	ResourceFile &_resources;
	Audio::Mixer &_mixer;
	const bool _windowsRate;
	Audio::SoundHandle _sounds[4];
	uint32 _movies[4];
	uint32 _volumes[4];
	uint _masterVolume;
	int _orpheoSpeechVolume;
	uint _indianVolume;
	Common::String _error;
	bool _unsupported;

	bool fail(const char *message, bool unsupported = false);
	byte mixerVolume(uint channel) const;
	Sound(const Sound &);
	Sound &operator=(const Sound &);
};

} // End of namespace VNM

#endif // VNM_SOUND_H
