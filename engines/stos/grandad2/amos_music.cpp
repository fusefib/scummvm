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

#include "stos/grandad2/amos_music.h"
#include "stos/shared/bounds.h"

#include "audio/audiostream.h"
#include "common/endian.h"
#include "common/file.h"
#include "common/util.h"

namespace Stos {

namespace Grandad2 {

static bool resolveSpan(uint32 size, uint32 base, uint32 relative, uint32 length, uint32 &absolute) {
	if (base > size || !containsSpan(size - base, relative, length))
		return false;
	absolute = base + relative;
	return true;
}

static uint16 readBE16(const Common::Array<byte> &b, uint32 p) {
	if (!containsSpan(b.size(), p, 2))
		return 0;
	return READ_BE_UINT16(&b[p]);
}

static uint32 readBE32(const Common::Array<byte> &b, uint32 p) {
	if (!containsSpan(b.size(), p, 4))
		return 0;
	return READ_BE_UINT32(&b[p]);
}

static int8 signedSample(byte x) {
	return (x >= 128) ? int(x) - 256 : x;
}

class AmosMusicStream : public Audio::AudioStream {
public:
	AmosMusicStream(const AmosMusicBank &bank, uint oneBasedMusic, int rate)
		: _data(bank._data), _instrumentBase(bank._payloadOffset + bank._instrumentOffset),
		  _musicBase(bank._payloadOffset + bank._musicOffset),
		  _patternBase(bank._payloadOffset + bank._patternOffset),
		  _instrumentCount(bank._instrumentCount),
		  _patternCount(bank._patternCount),
		  _rate(rate > 0 ? rate : 44100), _tempo(16), _samplesUntilTick(0.0),
		  _ended(false) {
		memset(_voice, 0, sizeof(_voice));
		_valid = startMusic(oneBasedMusic);
	}

	int readBuffer(int16 *buffer, const int numSamples) override {
		if (!_valid || _ended || numSamples <= 0)
			return 0;

		const int count = numSamples & ~1;
		int produced = 0;

		while (produced + 1 < count && !_ended) {
			if (_samplesUntilTick <= 0.0)
				processTick();

			double left = 0.0;
			double right = 0.0;

			for (int vn = 0; vn < 4; ++vn) {
				Voice &v = _voice[vn];
				const Instrument &ins = v.instrument;
				if (!v.active || v.finished || !ins.valid)
					continue;

				const uint32 ip = uint32(v.samplePosition);
				if (ip >= ins.pcmBytes) {
					v.active = false;
					continue;
				}

				const byte raw = _data[ins.pcmOffset + ip];
				double amp = signedSample(raw) / 128.0;
				amp *= (v.volume / 64.0) * (ins.volume / 64.0);

				// Amiga channels 0 and 3 play on the left.
				if (vn == 0 || vn == 3)
					left += amp;
				else
					right += amp;

				v.samplePosition += v.sampleStep;
			}

			left = MAX<double>(-1.0, MIN<double>(1.0, left * 0.5));
			right = MAX<double>(-1.0, MIN<double>(1.0, right * 0.5));
			buffer[produced++] = int16(left * 32767.0);
			buffer[produced++] = int16(right * 32767.0);
			_samplesUntilTick -= 1.0;
		}

		return produced;
	}

	bool valid() const { return _valid; }
	bool isStereo() const override { return true; }
	int getRate() const override { return _rate; }
	bool endOfData() const override { return !_valid || _ended; }

private:
	struct Instrument {
		bool valid;
		uint32 pcmOffset;
		uint32 pcmBytes;
		uint16 volume;
	};

	struct Voice {
		uint16 sequence[256];
		uint sequenceLength;
		uint sequencePos;
		uint32 patternPc;
		bool hasPattern;
		int delay;
		Instrument instrument;
		uint16 volume;
		uint16 period;
		int slide;
		double samplePosition;
		double sampleStep;
		bool active;
		bool finished;
	};

	const Common::Array<byte> &_data;
	uint32 _instrumentBase;
	uint32 _musicBase;
	uint32 _patternBase;
	uint16 _instrumentCount;
	uint16 _patternCount;
	int _rate;
	int _tempo;
	double _samplesUntilTick;
	bool _ended;
	bool _valid;
	Voice _voice[4];

	Instrument instrument(uint index) const {
		Instrument out = {false, 0, 0, 0};
		if (index >= _instrumentCount)
			return out;

		uint32 p;
		if (!resolveSpan(_data.size(), _instrumentBase, 2 + index * 32, 32, p))
			return out;

		const uint32 attackOffset = readBE32(_data, p);
		const uint16 attackWords = readBE16(_data, p + 8);
		out.volume = readBE16(_data, p + 12);
		out.pcmBytes = uint32(attackWords) * 2;
		out.valid = attackOffset != 0 && out.pcmBytes != 0 &&
			resolveSpan(_data.size(), _instrumentBase, attackOffset, out.pcmBytes, out.pcmOffset);
		return out;
	}

	void setPeriod(Voice &v, uint16 period, bool retrigger) {
		if (period == 0)
			return;
		v.period = period;
		v.sampleStep = (3546895.0 / double(period)) / double(_rate);
		if (retrigger)
			v.samplePosition = 0.0;
		v.active = v.instrument.valid;
	}

	bool startMusic(uint oneBasedMusic) {
		if (oneBasedMusic == 0)
			return false;

		const uint16 musicCount = readBE16(_data, _musicBase);
		if (oneBasedMusic > musicCount)
			return false;

		const uint32 rel = readBE32(_data, _musicBase + 2 + (oneBasedMusic - 1) * 4);
		uint32 m;
		if (!resolveSpan(_data.size(), _musicBase, rel, 28, m))
			return false;

		// Four sequence offsets, tempo, one unused word and a 16-byte name.
		const uint16 voiceOffsets[4] = {
			readBE16(_data, m), readBE16(_data, m + 2),
			readBE16(_data, m + 4), readBE16(_data, m + 6)
		};
		_tempo = MAX<int>(1, readBE16(_data, m + 8));

		for (int vn = 0; vn < 4; ++vn) {
			Voice &v = _voice[vn];
			v.sequenceLength = 0;
			uint32 q;
			if (!resolveSpan(_data.size(), m, voiceOffsets[vn], 2, q))
				return false;
			while (containsSpan(_data.size(), q, 2) && v.sequenceLength < 256) {
				const uint16 n = readBE16(_data, q);
				q += 2;
				if (n == 0xffff)
					break;
				v.sequence[v.sequenceLength++] = n;
			}
			v.sequencePos = 0;
			v.hasPattern = false;
			v.delay = 0;
			v.instrument = instrument(0);
			v.volume = 64;
			v.period = 0;
			v.slide = 0;
			v.samplePosition = 0.0;
			v.sampleStep = 0.0;
			v.active = false;
			v.finished = (v.sequenceLength == 0);
			startNextPattern(vn);
			runCommands(vn);
		}
		return true;
	}

	void startNextPattern(int vn) {
		Voice &v = _voice[vn];
		if (v.sequencePos >= v.sequenceLength) {
			v.finished = true;
			v.active = false;
			v.hasPattern = false;
			return;
		}

		const uint16 pattern = v.sequence[v.sequencePos++];
		if (pattern >= _patternCount) {
			v.finished = true;
			v.active = false;
			return;
		}

		const uint32 ptr = _patternBase + 2 + pattern * 8 + vn * 2;
		const uint16 rel = readBE16(_data, ptr);
		v.hasPattern = resolveSpan(_data.size(), _patternBase, rel, 2, v.patternPc);
		if (!v.hasPattern) {
			v.finished = true;
			v.active = false;
		}
	}

	void runCommands(int vn) {
		Voice &v = _voice[vn];

		// GRANDAD.ABK uses at most six words between waits, including pattern ends.
		uint remaining = 64;
		while (!v.finished && v.delay <= 0) {
			if (!v.hasPattern) {
				startNextPattern(vn);
				if (v.finished)
					return;
			}
			if (!remaining || !containsSpan(_data.size(), v.patternPc, 2)) {
				v.finished = true;
				v.active = false;
				return;
			}

			--remaining;
			const uint16 word = readBE16(_data, v.patternPc);
			v.patternPc += 2;

			if (word & 0x8000) {
				const byte label = (word >> 8) & 0x7f;
				const byte param = word & 0xff;

				switch (label) {
				case 0: // PATTERN_END
					v.hasPattern = false;
					continue;
				case 3: // SET_VOLUME
					v.volume = MIN<uint16>(64, param);
					break;
				case 4: // STOP_EFFECT
					v.slide = 0;
					v.active = false;
					break;
				case 8: // SET_TEMPO
					_tempo = MAX<int>(1, param);
					break;
				case 9: // SET_INSTRUMENT (0-based in this bank)
					v.instrument = instrument(param);
					break;
				case 14: // SLIDE_UP
					v.slide = -int(param);
					break;
				case 15: // SLIDE_DOWN
					v.slide = int(param);
					break;
				case 16: // DELAY, documented in 1/50-second units
					v.delay = param;
					return;
				default:
					break;
				}
			} else {
				// The data uses standard Amiga period values in the low 12 bits.
				const uint16 period = word & 0x0fff;
				if (period)
					setPeriod(v, period, true);
			}
		}
	}

	void processTick() {
		if (_ended)
			return;

		bool any = false;
		for (int vn = 0; vn < 4; ++vn) {
			Voice &v = _voice[vn];
			if (v.finished)
				continue;
			any = true;

			if (v.delay > 0)
				--v.delay;

			if (v.slide != 0 && v.period != 0) {
				int p = int(v.period) + v.slide;
				p = CLIP<int>(p, 1, 4095);
				setPeriod(v, uint16(p), false);
			}
			runCommands(vn);
		}

		if (!any) {
			_ended = true;
			return;
		}

		// AMOS tempo is relative to the 50 Hz music clock.
		_samplesUntilTick += _rate * 16.0 / (50.0 * MAX<int>(1, _tempo));
	}
};

AmosMusicBank::AmosMusicBank(Audio::Mixer *mixer)
	: _mixer(mixer), _payloadOffset(20), _instrumentOffset(0), _musicOffset(0),
	  _patternOffset(0), _instrumentCount(0), _musicCount(0), _patternCount(0) {
}

AmosMusicBank::~AmosMusicBank() {
	stop();
}

void AmosMusicBank::clear() {
	_data.clear();
	_instrumentOffset = _musicOffset = _patternOffset = 0;
	_instrumentCount = _musicCount = _patternCount = 0;
}

bool AmosMusicBank::load(const Common::Path &path) {
	stop();
	clear();

	Common::File f;
	if (!f.open(path) || f.size() < 36 || f.size() > 0x7fffffff)
		return false;
	_data.resize(f.size());
	if (f.read(_data.data(), _data.size()) != _data.size() || f.err()) {
		clear();
		return false;
	}

	if (memcmp(_data.data(), "AmBk", 4) || readBE16(_data, 4) != 3) {
		clear();
		return false;
	}

	_instrumentOffset = readBE32(_data, _payloadOffset);
	_musicOffset = readBE32(_data, _payloadOffset + 4);
	_patternOffset = readBE32(_data, _payloadOffset + 8);

	uint32 ib, mb, pb;
	if (!resolveSpan(_data.size(), _payloadOffset, _instrumentOffset, 2, ib) ||
	    !resolveSpan(_data.size(), _payloadOffset, _musicOffset, 2, mb) ||
	    !resolveSpan(_data.size(), _payloadOffset, _patternOffset, 2, pb)) {
		clear();
		return false;
	}

	_instrumentCount = readBE16(_data, ib);
	_musicCount = readBE16(_data, mb);
	_patternCount = readBE16(_data, pb);

	if (!_instrumentCount || !_musicCount || !_patternCount ||
	    !containsSpan(_data.size() - ib, 2, uint32(_instrumentCount) * 32) ||
	    !containsSpan(_data.size() - mb, 2, uint32(_musicCount) * 4) ||
	    !containsSpan(_data.size() - pb, 2, uint32(_patternCount) * 8)) {
		clear();
		return false;
	}
	for (uint i = 0; i < _instrumentCount; ++i) {
		const uint32 p = ib + 2 + i * 32;
		const uint32 offset = readBE32(_data, p);
		const uint32 bytes = uint32(readBE16(_data, p + 8)) * 2;
		uint32 absolute;
		if (offset && !resolveSpan(_data.size(), ib, offset, bytes, absolute)) {
			clear();
			return false;
		}
	}
	for (uint i = 0; i < _musicCount; ++i) {
		uint32 song;
		if (!resolveSpan(_data.size(), mb, readBE32(_data, mb + 2 + i * 4), 28, song)) {
			clear();
			return false;
		}
		for (uint voice = 0; voice < 4; ++voice) {
			uint32 sequence;
			if (!resolveSpan(_data.size(), song, readBE16(_data, song + voice * 2), 2, sequence)) {
				clear();
				return false;
			}
		}
	}
	for (uint i = 0; i < uint32(_patternCount) * 4; ++i) {
		uint32 commands;
		if (!resolveSpan(_data.size(), pb, readBE16(_data, pb + 2 + i * 2), 2, commands)) {
			clear();
			return false;
		}
	}
	return true;
}

Audio::AudioStream *AmosMusicBank::makeStream(uint oneBasedId, int outputRate) const {
	if (!isLoaded())
		return nullptr;
	AmosMusicStream *stream = new AmosMusicStream(*this, oneBasedId, outputRate);
	if (!stream->valid()) {
		delete stream;
		return nullptr;
	}
	return stream;
}

void AmosMusicBank::play(uint oneBasedId) {
	if (!_mixer || !_mixer->isReady())
		return;
	Audio::AudioStream *stream = makeStream(oneBasedId, _mixer->getOutputRate());
	if (stream) {
		stop();
		_mixer->playStream(Audio::Mixer::kMusicSoundType, &_handle, stream);
	}
}

bool AmosMusicBank::isPlaying() const {
	return _mixer && _mixer->isSoundHandleActive(_handle);
}

void AmosMusicBank::setVolume(byte volume) {
	if (_mixer)
		_mixer->setChannelVolume(_handle, volume);
}

void AmosMusicBank::stop() {
	if (_mixer)
		_mixer->stopHandle(_handle);
}

} // namespace Grandad2

} // namespace Stos
