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

#include "vnm/sound.h"
#include "vnm/resource.h"
#include "audio/audiostream.h"
#include "audio/decoders/raw.h"
#include "common/endian.h"
#include "common/memstream.h"

namespace VNM {

Sound::Sound(ResourceFile &resources, Audio::Mixer &mixer, bool windowsRate)
	: _resources(resources), _mixer(mixer), _windowsRate(windowsRate), _masterVolume(100),
	_orpheoSpeechVolume(-1), _indianVolume(0), _unsupported(false) {
	for (uint i = 0; i < ARRAYSIZE(_volumes); ++i) {
		_volumes[i] = 100;
		_movies[i] = 0;
	}
}

Sound::~Sound() {
	for (uint i = 0; i < ARRAYSIZE(_sounds); ++i)
		stop(i);
}

void Sound::stop(uint channel) {
	if (channel < ARRAYSIZE(_sounds)) {
		_mixer.stopHandle(_sounds[channel]);
		_movies[channel] = 0;
	}
}

void Sound::stopMovie(uint32 movie) {
	for (uint i = 0; i < ARRAYSIZE(_movies); ++i) {
		if (_movies[i] == movie)
			stop(i);
	}
}

void Sound::start(Audio::AudioStream *stream, uint channel, Audio::Mixer::SoundType type) {
	assert(channel < ARRAYSIZE(_sounds));
	if (channel == 2 && _orpheoSpeechVolume >= 0)
		_volumes[channel] = _orpheoSpeechVolume;
	_movies[channel] = 0;
	_mixer.playStream(type, &_sounds[channel], stream, -1, mixerVolume(channel));
}

bool Sound::fail(const char *message, bool unsupported) {
	_error = message;
	_unsupported = unsupported;
	return false;
}

void Sound::setVolume(uint channel, uint32 percent) {
	if (channel >= 4)
		return;
	_volumes[channel] = MIN<uint32>(percent, 100);
	_mixer.setChannelVolume(_sounds[channel], mixerVolume(channel));
}

byte Sound::mixerVolume(uint channel) const {
	if (!_indianVolume)
		return _volumes[channel] * _masterVolume * Audio::Mixer::kMaxChannelVolume / 10000;
	const uint level = _indianVolume * _volumes[channel] / 100;
	if (!level)
		return 0;
	// Indian maps steps 1..127 to DirectSound attenuation in hundredths
	// of a decibel. ScummVM's mixer takes a linear amplitude.
	const int attenuation = int((level * 3000 + 63) / 127) - 3000;
	return byte(Audio::Mixer::kMaxChannelVolume * pow(10.0, attenuation / 2000.0) + 0.5);
}

void Sound::setOrpheoVolumes(uint master, uint speech) {
	_masterVolume = master;
	// Mac samples the music setting when it opens a new speech stream.
	// An existing stream follows only the master mixer; DOS uses full
	// speech volume regardless of the music setting.
	_orpheoSpeechVolume = speech;
	for (uint i = 0; i < ARRAYSIZE(_sounds); ++i)
		_mixer.setChannelVolume(_sounds[i], mixerVolume(i));
}

void Sound::setIndianVolume(uint32 volume) {
	_indianVolume = CLIP<uint32>(volume, 1, 127);
	for (uint i = 0; i < ARRAYSIZE(_sounds); ++i)
		_mixer.setChannelVolume(_sounds[i], mixerVolume(i));
}

bool Sound::isActive(uint channel) const {
	return channel < ARRAYSIZE(_sounds) && _mixer.isSoundHandleActive(_sounds[channel]);
}

bool Sound::isStandaloneActive(uint channel) const {
	return isActive(channel) && !_movies[channel];
}

bool Sound::play(uint32 resource, uint channel, uint32 movie, Audio::Mixer::SoundType type) {
	if (channel >= ARRAYSIZE(_sounds) || resource > 65535)
		return fail("Invalid sound channel or resource");
	stop(channel);
	if (!resource)
		return true;
	Audio::AudioStream *stream = load(resource);
	if (!stream)
		return false;
	if (movie)
		setVolume(channel, 100);
	start(stream, channel, type);
	_movies[channel] = movie;
	return true;
}

static bool hasSampleFrames(uint32 frames, uint32 bytes) {
	// Some Indian sounds include an alignment byte in the SSND length.
	return frames && bytes >= frames && bytes - frames <= (frames & 1);
}

Audio::AudioStream *Sound::load(uint16 resource) {
	return loadStream(_resources.readResource(resource));
}

Audio::AudioStream *Sound::loadStream(Common::SeekableReadStream *input) {
	SoundSample sample;
	return readSample(input, sample) ? sample.createStream() : nullptr;
}

bool Sound::readSample(Common::SeekableReadStream *input, SoundSample &sample) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(input);
	if (!stream)
		return fail("Missing sound resource");
	uint32 rate = 0;
	uint32 frames = 0;
	uint32 sampleOffset = 0;
	uint32 sampleBytes = 0;
	uint32 loopStart = 0;
	uint32 loopEnd = 0;
	uint32 markerOffset = 0;
	uint32 markerBytes = 0;
	uint loopMode = 0;
	uint begin = 0;
	uint finish = 0;
	bool hasInstrument = false;
	bool valid = stream->size() >= 12 && stream->readUint32BE() == MKTAG('F', 'O', 'R', 'M');
	uint64 end = valid ? uint64(stream->readUint32BE()) + 8 : 0;
	// The disc can omit the final alignment byte counted by its FORM.
	valid = valid && end >= 12 && end <= uint64(stream->size()) + 1 && stream->readUint32BE() == MKTAG('A', 'I', 'F', 'F');
	end = MIN<uint64>(end, stream->size());
	while (valid && uint64(stream->pos()) < end) {
		if (end - stream->pos() < 8) {
			valid = false;
			break;
		}
		const uint32 tag = stream->readUint32BE();
		const uint32 size = stream->readUint32BE();
		// The Macintosh WIND.AIF ends with an empty MARK and zero padding.
		if (!_windowsRate && !tag && !size && sampleOffset)
			break;
		const uint64 payloadEnd = uint64(stream->pos()) + size;
		const uint64 next = MIN<uint64>(payloadEnd + (size & 1), end);
		if (payloadEnd > end) {
			// Some files have an unframed trailer after complete PCM.
			if (tag != MKTAG('C', 'O', 'M', 'M') && tag != MKTAG('S', 'S', 'N', 'D') &&
				tag != MKTAG('M', 'A', 'R', 'K') && tag != MKTAG('I', 'N', 'S', 'T') &&
				rate && sampleOffset && hasSampleFrames(frames, sampleBytes))
				break;
			valid = false;
			break;
		}
		if (tag == MKTAG('C', 'O', 'M', 'M')) {
			if (rate || size != 18 || stream->readUint16BE() != 1) {
				valid = false;
				break;
			}
			frames = stream->readUint32BE();
			if (stream->readUint16BE() != 8) {
				valid = false;
				break;
			}
			const uint32 extended = stream->readUint32BE();
			// Windows assumes the exponent used for 22 kHz. Orpheo
			// also plays 11 kHz samples under its outdoor scenes.
			const int shift = _windowsRate ? 1 : 0x400e - int(extended >> 16);
			if (shift >= 0 && shift <= 15)
				rate = uint16(extended) >> shift;
		} else if (tag == MKTAG('S', 'S', 'N', 'D')) {
			if (sampleOffset || size < 8 || stream->readUint32BE() || stream->readUint32BE()) {
				valid = false;
				break;
			}
			sampleOffset = stream->pos();
			sampleBytes = size - 8;
		} else if (tag == MKTAG('M', 'A', 'R', 'K')) {
			if (markerOffset) {
				valid = false;
				break;
			}
			markerOffset = stream->pos();
			markerBytes = size;
		} else if (tag == MKTAG('I', 'N', 'S', 'T')) {
			if (hasInstrument || size != 20) {
				valid = false;
				break;
			}
			hasInstrument = true;
			stream->skip(8);
			loopMode = stream->readUint16BE();
			begin = stream->readUint16BE();
			finish = stream->readUint16BE();
			// Inactive sustain loops can carry arbitrary marker IDs.
			if (loopMode > 1)
				return fail("Sound loop mode is not implemented", true);
			if (loopMode && !markerOffset) {
				valid = false;
				break;
			}
			for (uint i = 0; i < 3; ++i) {
				if (stream->readUint16BE())
					return fail("Sound release loops are not implemented", true);
			}
		}
		valid = stream->seek(next) && !stream->err();
	}
	// Only active sustain loops consume marker records.
	if (valid && loopMode) {
		uint32 markers[100];
		for (uint i = 0; i < ARRAYSIZE(markers); ++i)
			markers[i] = 0xffffffffU;
		valid = markerBytes >= 2 && stream->seek(markerOffset);
		const uint count = valid ? stream->readUint16BE() : 0;
		const uint64 markerEnd = uint64(markerOffset) + markerBytes;
		valid = valid && count <= ARRAYSIZE(markers) && begin < ARRAYSIZE(markers) && finish < ARRAYSIZE(markers);
		for (uint i = 0; i < count && valid; ++i) {
			if (markerEnd - stream->pos() < 7) {
				valid = false;
				break;
			}
			const uint marker = stream->readUint16BE();
			const uint32 position = stream->readUint32BE();
			const uint nameBytes = (stream->readByte() + 2) & ~1U;
			if (marker >= ARRAYSIZE(markers) || markers[marker] != 0xffffffffU ||
				nameBytes - 1 > markerEnd - stream->pos()) {
				valid = false;
				break;
			}
			markers[marker] = position;
			valid = stream->skip(nameBytes - 1);
		}
		valid = valid && uint64(stream->pos()) == markerEnd && !stream->err();
		if (valid) {
			// Windows resolves marker IDs, not their order in the MARK chunk.
			loopStart = markers[begin];
			loopEnd = markers[finish];
			valid = loopStart != 0xffffffffU && loopEnd != 0xffffffffU && loopStart < loopEnd && loopEnd <= frames;
		}
	}
	if (!valid || !rate || !hasSampleFrames(frames, sampleBytes) || !sampleOffset)
		return fail("Invalid or unsupported PCM");
	if (!stream->seek(sampleOffset))
		return fail("Could not seek to PCM data");
	Common::SharedPtr<byte> pcm(new byte[frames], Common::ArrayDeleter<byte>());
	if (!pcm || stream->read(pcm.get(), frames) != frames || stream->err())
		return fail("Truncated PCM");
	sample.pcm = pcm;
	sample.frames = frames;
	sample.rate = rate;
	sample.loopStart = loopStart;
	sample.loopEnd = loopEnd;
	return true;
}

Audio::AudioStream *SoundSample::createStream() const {
	Common::MemoryReadStream *pcmStream = new Common::MemoryReadStream(pcm, frames);
	Audio::SeekableAudioStream *sound = Audio::makeRawStream(pcmStream, rate, 0, DisposeAfterUse::YES);
	if (loopEnd)
		return new Audio::SubLoopingAudioStream(sound, 0, Audio::Timestamp(0, loopStart, rate),
			Audio::Timestamp(0, loopEnd, rate));
	return sound;
}

} // End of namespace VNM
