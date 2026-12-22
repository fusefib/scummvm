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

#include "stos/shared/audio/music.h"

#ifdef ATARI
#include "audio/ym2149.h"
#else
#include "audio/softsynth/ym2149.h"
#include "common/mutex.h"
#endif
#include "common/endian.h"
#include "common/util.h"

namespace Stos {

#ifndef ATARI
class StosMusicStream : public Audio::YM2149Emu {
public:
	StosMusicStream(StosMusicSequence &sequence, int rate)
		: _sequence(sequence), _rate(rate), _position(0), _remaining(0), _fraction(0), _valid(rate > 0 && init()) {
		if (_valid)
			_buffer.resize((uint32(rate) + 49) / 50);
	}

	Audio::AudioStream *stream() { return this; }
	bool valid() const { return _valid; }

	void restart(StosMusicSequence *next) {
		Common::StackLock lock(_mutex);
		if (next)
			_sequence = Common::move(*next);
		else
			_sequence.restart();
		_position = _remaining = 0;
		_fraction = 0;
		reset();
	}

	void playPsgPreset() {
		Common::StackLock lock(_mutex);
		_sequence.playPsgPreset();
		_sequence.writeRegisters(*this);
	}

	void setEnvelope(byte shape, uint16 period) {
		Common::StackLock lock(_mutex);
		_sequence.setEnvelope(shape, period);
		_sequence.writeRegisters(*this);
	}

	bool setTempo(uint tempo) {
		Common::StackLock lock(_mutex);
		return _sequence.setTempo(tempo);
	}

	bool setTranspose(int semitones) {
		Common::StackLock lock(_mutex);
		return _sequence.setTranspose(semitones);
	}

	int getRate() const override { return _rate; }
	bool endOfData() const override {
		Common::StackLock lock(_mutex);
		return finished();
	}

	int readBuffer(int16 *buffer, int numSamples) override {
		Common::StackLock lock(_mutex);
		int done = 0;
		while (done < numSamples && !finished()) {
			if (!_remaining) {
				_sequence.tick();
				if (!_sequence.valid())
					break;
				_sequence.writeRegisters(*this);
				_fraction += _rate;
				_remaining = _fraction / 50;
				_fraction %= 50;
				if (!_remaining)
					continue;
				// Render a VBL at a time so mixer buffer sizes cannot shift register writes.
				generateSamples(_buffer.data(), _remaining);
				_position = 0;
			}
			const int count = MIN(numSamples - done, _remaining);
			memcpy(buffer + done, &_buffer[_position], count * sizeof(int16));
			_position += count;
			_remaining -= count;
			done += count;
		}
		return done;
	}

private:
	bool finished() const {
		return !_sequence.valid() || (!_remaining && _sequence.silent());
	}

	Common::Mutex _mutex;
	StosMusicSequence &_sequence;
	Common::Array<int16> _buffer;
	int _rate;
	int _position;
	int _remaining;
	uint64 _fraction;
	bool _valid;
};
#endif

StosMusicPlayer::StosMusicPlayer(Audio::Mixer *mixer)
	: _mixer(mixer), _state(kStopped), _paused(false) {
#ifndef ATARI
	_outputPaused = false;
#endif
}

StosMusicPlayer::~StosMusicPlayer() {
	closeOutput();
}

static bool readTune(StosMusicSequence &score, const byte *data, uint32 size, uint tune) {
	if (!data || size < 392 || READ_BE_UINT32(data) != 0x13490157)
		return false;
	const uint32 length = READ_BE_UINT32(data + 132);
	if (length < 388 || length > size - 4)
		return false;

	return score.load(Common::Span<const byte>(data, length + 4), tune);
}

bool StosMusicPlayer::loadBank(const byte *data, uint32 size) {
	StosMusicSequence next;
	if (!readTune(next, data, size, 1))
		return false;

	closeOutput();
	_sequence = Common::move(next);
	return true;
}

void StosMusicPlayer::closeOutput() {
#ifdef ATARI
	if (_chip) {
		_chip->stop();
		_chip->reset();
		_chip.reset();
	}
#else
	if (_stream) {
		_mixer->stopHandle(_handle);
		_stream.reset();
	}
#endif
	_state = kStopped;
}

void StosMusicPlayer::stop() {
	_state = kStopped;
	applySuspension();
}

bool StosMusicPlayer::prepareOutput() {
	_state = kPlaying;
	if (!_mixer)
		return false;
#ifdef ATARI
	if (!_chip) {
		_chip.reset(YM2149::Config::create());
		if (!_chip || !_chip->init()) {
			_chip.reset();
			return false;
		}
	}
	_chip->stop();
#else
	if (!_stream) {
		_stream.reset(new StosMusicStream(_sequence, _mixer->getOutputRate()));
		if (!_stream->valid()) {
			_stream.reset();
			return false;
		}
	}
#endif
	return true;
}

void StosMusicPlayer::startOutput() {
#ifndef ATARI
	if (!_mixer->isSoundHandleActive(_handle)) {
		_mixer->playStream(Audio::Mixer::kMusicSoundType, &_handle, _stream->stream(),
		                  -1, Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
		_outputPaused = false;
	}
#endif
	applySuspension();
}

void StosMusicPlayer::play() {
	startScore(nullptr);
}

void StosMusicPlayer::playTune(const Common::Array<byte> &bank, uint tune) {
	StosMusicSequence next;
	if (readTune(next, bank.data(), bank.size(), tune))
		startScore(&next);
}

void StosMusicPlayer::startScore(StosMusicSequence *next) {
	if (!prepareOutput())
		return;
#ifdef ATARI
	if (next)
		_sequence = Common::move(*next);
	else
		_sequence.restart();
	if (!_paused)
		_chip->reset();
#else
	_stream->restart(next);
#endif
	startOutput();
}

void StosMusicPlayer::playPsgPreset() {
	if (!prepareOutput())
		return;
#ifdef ATARI
	_sequence.playPsgPreset();
#else
	_stream->playPsgPreset();
#endif
	startOutput();
}

void StosMusicPlayer::setEnvelope(byte shape, uint16 period) {
	if (!prepareOutput())
		return;
#ifdef ATARI
	_sequence.setEnvelope(shape, period);
#else
	_stream->setEnvelope(shape, period);
#endif
	startOutput();
}

void StosMusicPlayer::pause(bool paused) {
	if (_paused == paused)
		return;
	_paused = paused;
	applySuspension();
}

void StosMusicPlayer::freeze() {
	if (_state != kPlaying)
		return;
	_state = kFrozen;
	applySuspension();
}

void StosMusicPlayer::resume() {
	if (_state == kStopped)
		return;
	_state = kPlaying;
	applySuspension();
}

#ifdef ATARI
void StosMusicPlayer::tickNative() {
	if (!_sequence.valid())
		return;
	_sequence.tick();
	if (_sequence.valid()) {
		_sequence.writeRegisters(*_chip);
	} else {
		for (int channel = 8; channel <= 10; ++channel)
			_chip->writeReg(channel, 0);
	}
}
#endif

void StosMusicPlayer::applySuspension() {
	const bool suspended = _paused || _state != kPlaying;
#ifdef ATARI
	if (!_chip)
		return;
	_chip->stop();
	if (suspended) {
		for (int channel = 8; channel <= 10; ++channel)
			_chip->writeReg(channel, 0);
	} else if (_sequence.valid()) {
		_sequence.writeRegisters(*_chip);
		_chip->start(new Common::Functor0Mem<void, StosMusicPlayer>(this, &StosMusicPlayer::tickNative), 50);
	}
#else
	// Mixer pauses are counted. Own at most one across host and story pauses.
	if (_stream && _outputPaused != suspended && _mixer->isSoundHandleActive(_handle)) {
		_outputPaused = suspended;
		_mixer->pauseHandle(_handle, suspended);
	}
#endif
}

bool StosMusicPlayer::setTempo(uint tempo) {
#ifdef ATARI
	if (_chip)
		_chip->stop();
	const bool changed = _sequence.setTempo(tempo);
	applySuspension();
	return changed;
#else
	return _stream ? _stream->setTempo(tempo) : _sequence.setTempo(tempo);
#endif
}

bool StosMusicPlayer::setTranspose(int semitones) {
#ifdef ATARI
	if (_chip)
		_chip->stop();
	const bool changed = _sequence.setTranspose(semitones);
	applySuspension();
	return changed;
#else
	return _stream ? _stream->setTranspose(semitones) : _sequence.setTranspose(semitones);
#endif
}

} // namespace Stos
