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

#include "stos/shared/audio/music_sequence.h"

#include "stos/shared/bounds.h"

#include "audio/ym2149.h"
#include "common/endian.h"
#include "common/util.h"

namespace Stos {

StosMusicSequence::StosMusicSequence()
	: _tempo(0), _tempoAccumulator(0), _transpose(0), _valid(false) {
	_output[7] = 0;
	restart();
}

bool StosMusicSequence::load(Common::Span<const byte> bank, uint tune) {
	if (tune < 1 || tune > 32 || bank.size() < 392)
		return false;
	const uint32 start = READ_BE_UINT32(&bank[4 * tune]);
	uint32 end = bank.size();
	for (uint i = 1; i <= 32; ++i) {
		const uint32 offset = READ_BE_UINT32(&bank[4 * i]);
		if (offset > start && offset < end)
			end = offset;
	}
	if (start < 388 || !containsSpan(bank.size(), start, 12) || end < start + 12 ||
	    READ_BE_UINT32(&bank[start]) != 0x19631969)
		return false;
	const byte *score = &bank[start];
	const uint16 tempo = READ_BE_UINT16(score + 4);
	if (tempo > 100)
		return false;
	for (uint i = 0; i < ARRAYSIZE(_voices); ++i) {
		const uint16 offset = READ_BE_UINT16(score + 6 + i * 2);
		if (offset && !containsSpan(end - start, offset, 2))
			return false;
	}

	_tune = Common::Array<byte>(score, end - start);
	_tempo = tempo;
	_transpose = 0;
	restart();
	return true;
}

void StosMusicSequence::restart() {
	memset(_voices, 0, sizeof(_voices));
	memset(_effects, 0, sizeof(_effects));
	memset(_score, 0, sizeof(_score));
	_score[7] = 0x38;
	const byte portBits = _output[7] & 0xc0;
	memset(_output, 0, sizeof(_output));
	_output[7] = _score[7] | portBits;
	_presetTicks = 0;
	_restoreVoices = false;
	_envelopePending = false;
	_tempoAccumulator = 0;
	_valid = !_tune.empty();
	if (!_valid)
		return;
	for (uint i = 0; i < ARRAYSIZE(_voices); ++i) {
		Voice &voice = _voices[i];
		voice.volume = 15;
		voice.position = READ_BE_UINT16(&_tune[6 + i * 2]);
		if (!voice.position)
			continue;
		voice.ticks = 1;
		voice.repeatTarget = voice.position;
		voice.repeats = 1;
	}
}

bool StosMusicSequence::setTempo(uint tempo) {
	if (tempo < 1 || tempo > 100)
		return false;
	_tempo = tempo;
	return true;
}

bool StosMusicSequence::setTranspose(int semitones) {
	if (semitones < -90 || semitones > 90)
		return false;
	_transpose = semitones;
	return true;
}

void StosMusicSequence::playPsgPreset() {
	static const byte kPreset[] = {47, 0, 47, 0, 47, 0, 0, 0xf8, 16, 0, 0, 0, 20, 9};
	memcpy(_output, kPreset, sizeof(kPreset));
	_presetTicks = 50;
	_envelopePending = true;
	if (_tune.empty())
		_valid = true;
}

void StosMusicSequence::setEnvelope(byte shape, uint16 period) {
	WRITE_LE_UINT16(&_output[11], period);
	_output[13] = shape & 15;
	_envelopePending = true;
	if (_tune.empty())
		_valid = true;
}

void StosMusicSequence::writeRegisters(YM2149::YM2149 &chip) {
	for (uint i = 0; i <= 12; ++i)
		chip.writeReg(i, _output[i]);
	// Even a repeated write to register 13 restarts the hardware envelope.
	if (_envelopePending) {
		chip.writeReg(13, _output[13]);
		_envelopePending = false;
	}
}

bool StosMusicSequence::readWord(Voice &voice, uint16 &value) {
	if (!containsSpan(_tune.size(), voice.position, 2)) {
		_valid = false;
		return false;
	}
	value = READ_BE_UINT16(&_tune[voice.position]);
	voice.position += 2;
	return true;
}

void StosMusicSequence::nextNote(uint channel) {
	Voice &voice = _voices[channel];
	for (uint commands = 0; _valid && commands < 4096; ++commands) {
		uint16 word;
		if (!readWord(voice, word))
			return;
		const byte command = word >> 8;
		const byte value = word & 0xff;
		if (command < 0x80) {
			startNote(channel, command, value);
			return;
		}

		if (command == 0x80) {
			// END stops note fetching but leaves the last note and envelope running.
			// A zero repeat count loops indefinitely.
			if (voice.repeats && --voice.repeats == 0)
				return;
			voice.position = voice.repeatTarget;
		} else if (command == 0xc3) {
			if (!readWord(voice, voice.repeatTarget))
				return;
			voice.repeats = value;
		} else if (command >= 0xc0) {
			uint16 offset;
			if (!readWord(voice, offset))
				return;
			startEffect(channel, command, static_cast<int16>(offset));
		} else {
			controlVoice(channel, command, value);
		}
	}
	_valid = false;
}

void StosMusicSequence::startNote(uint channel, byte duration, byte note) {
	static const uint16 kDurations[] = { 1, 2, 4, 6, 8, 12, 16, 24, 32, 48 };
	if (duration >= ARRAYSIZE(kDurations) || note >= 128) {
		_valid = false;
		return;
	}
	Voice &voice = _voices[channel];
	voice.ticks = kDurations[duration];
	if (voice.noiseOnly)
		setNoise(note & 31);
	else
		setPitch(channel, note);

	if (voice.envelope) {
		_score[8 + channel] = 0;
		loadEffect(channel * 2 + 1, 0);
	}
}

void StosMusicSequence::setPeriod(uint index, uint16 period) {
	WRITE_LE_UINT16(&_score[index], period);
	if (!_presetTicks)
		WRITE_LE_UINT16(&_output[index], period);
}

void StosMusicSequence::setNoise(byte period) {
	_score[6] = period;
	if (!_presetTicks)
		_output[6] = period;
}

void StosMusicSequence::setPitch(uint channel, byte note) {
	static const uint16 kPeriods[] = {
		0, 3822, 3608, 3405, 3214, 3034, 2863, 2703, 2551, 2408, 2273, 2145,
		2025, 1911, 1804, 1703, 1607, 1517, 1432, 1351, 1276, 1204, 1136, 1073,
		1012, 956, 902, 851, 804, 758, 716, 676, 638, 602, 568, 536,
		506, 476, 451, 426, 402, 379, 358, 338, 319, 301, 284, 268,
		253, 239, 225, 213, 201, 190, 179, 169, 159, 150, 142, 134,
		127, 119, 113, 106, 100, 95, 89, 84, 80, 75, 71, 67,
		63, 60, 56, 53, 50, 47, 45, 42, 40, 38, 36, 34,
		32, 30, 28, 27, 25, 24, 22, 21, 20, 19, 18, 17
	};
	const int pitched = note ? int(note) + _transpose : 0;
	const uint shiftedNote = pitched > 0 && pitched < int(ARRAYSIZE(kPeriods)) ? pitched : 0;
	const uint16 period = kPeriods[shiftedNote];
	const uint index = channel * 2;
	setPeriod(index, period);

	if (_voices[channel].tremolo) {
		// MUSICLIB scales a pitch effect by a quarter of the preceding semitone interval.
		const uint16 previous = shiftedNote ? kPeriods[shiftedNote - 1] : 0;
		const uint16 interval = previous - period;
		_effects[index].scale = interval ? MAX<uint16>(1, interval >> 2) : 0;
		loadEffect(index, 0);
	}
}

void StosMusicSequence::controlVoice(uint channel, byte command, byte value) {
	Voice &voice = _voices[channel];
	switch (command) {
	case 0xa0:
		voice.noiseOnly = false;
		_score[7] &= ~(1 << channel);
		_score[7] |= 8 << channel;
		break;
	case 0xa1:
		voice.noiseOnly = true;
		_score[7] |= 1 << channel;
		_score[7] &= ~(8 << channel);
		break;
	case 0xa2:
		_score[7] |= 8 << channel;
		break;
	case 0xa3:
		_score[7] &= ~(8 << channel);
		setNoise(value & 63);
		break;
	case 0xa4:
		// Native STOP NTREMULO indexes beyond the seven effects on channels B/C.
		if (channel)
			_valid = false;
		else
			_effects[6].speed = 0;
		return;
	case 0xa5:
		voice.envelope = false;
		_effects[channel * 2 + 1].speed = 0;
		return;
	case 0xa6:
		voice.tremolo = false;
		_effects[channel * 2].speed = 0;
		return;
	case 0xa7:
		voice.volume = value & 15;
		return;
	default:
		_valid = false;
		return;
	}
	if (!_presetTicks)
		_output[7] = _score[7] | (_output[7] & 0xc0);
}

void StosMusicSequence::startEffect(uint channel, byte command, int16 offset) {
	uint index;
	switch (command) {
	case 0xc0:
		index = 6;
		_effects[index].scale = 1;
		break;
	case 0xc1:
		_voices[channel].envelope = true;
		index = channel * 2 + 1;
		_effects[index].scale = 1;
		break;
	case 0xc2:
		_voices[channel].tremolo = true;
		index = channel * 2;
		break;
	default:
		_valid = false;
		return;
	}
	_effects[index].start = offset;
	loadEffect(index, 0);
}

void StosMusicSequence::loadEffect(uint index, byte offset) {
	Effect &effect = _effects[index];
	const int32 position = effect.start + offset;
	if (position < 0 || !containsSpan(_tune.size(), position, 4)) {
		_valid = false;
		return;
	}
	effect.speed = _tune[position];
	effect.count = _tune[position + 1];
	effect.delta = static_cast<int16>(READ_BE_UINT16(&_tune[position + 2]) * effect.scale);
	effect.next = offset + 4;
	effect.accumulator = 0;
}

void StosMusicSequence::tickEffect(uint index) {
	Effect &effect = _effects[index];
	if (!effect.speed)
		return;
	const bool advance = effect.accumulator < effect.speed;
	effect.accumulator -= effect.speed;
	if (!advance)
		return;
	effect.accumulator += 100;
	if (index == 6) {
		// Global noise modulation runs even during the PSG preset.
		const int16 noise = _score[6] + effect.delta;
		_output[6] = _score[6] = CLIP<int>(noise, 0, 31);
	} else if (index & 1) {
		const uint channel = index / 2;
		Voice &voice = _voices[channel];
		const int16 volume = _score[8 + channel] + effect.delta;
		_score[8 + channel] = volume < 0 ? 0 : MIN<byte>(volume, voice.volume);
		if (!_presetTicks)
			_output[8 + channel] = _score[8 + channel];
	} else {
		setPeriod(index, READ_LE_UINT16(&_score[index]) - effect.delta);
	}
	if (--effect.count)
		return;
	const int32 position = effect.start + effect.next;
	if (position < 0 || !containsSpan(_tune.size(), position, 1)) {
		_valid = false;
		return;
	}
	const byte speed = _tune[position];
	if (!(speed & 0x80))
		loadEffect(index, effect.next);
	else if (speed & 0x7f)
		loadEffect(index, 0);
	else
		effect.speed = 0;
}

void StosMusicSequence::tick() {
	if (!_valid || _tune.empty())
		return;
	if (_presetTicks)
		--_presetTicks;
	// MUSICLIB uses subtraction/borrow, with an initially zero accumulator.
	// The first note and its first envelope step therefore occur on VBL one.
	if (_tempo) {
		const bool advance = _tempoAccumulator < _tempo;
		_tempoAccumulator -= _tempo;
		if (advance) {
			_tempoAccumulator += 100;
			// Only a tempo step restores the voices. The shared noise
			// period and the PSG's I/O port bits survive the handover.
			if (_restoreVoices && !_presetTicks) {
				memcpy(_output, _score, 6);
				_output[7] = _score[7] | (_output[7] & 0xc0);
				memcpy(_output + 8, _score + 8, 3);
			}
			_restoreVoices = _presetTicks != 0;
			for (int channel = 2; channel >= 0 && _valid; --channel) {
				Voice &voice = _voices[channel];
				if (voice.ticks && --voice.ticks == 0)
					nextNote(channel);
			}
		}
	}
	for (int effect = 6; effect >= 0 && _valid; --effect)
		tickEffect(effect);
}

bool StosMusicSequence::notesEnded() const {
	return !_voices[0].ticks && !_voices[1].ticks && !_voices[2].ticks;
}

bool StosMusicSequence::silent() const {
	if (_presetTicks || !notesEnded())
		return false;
	for (uint i = 0; i < 3; ++i) {
		if (_output[8 + i] || _effects[i * 2 + 1].speed)
			return false;
	}
	return true;
}

} // namespace Stos
