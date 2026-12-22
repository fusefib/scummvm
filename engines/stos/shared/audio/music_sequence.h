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

#ifndef STOS_SHARED_AUDIO_MUSIC_SEQUENCE_H
#define STOS_SHARED_AUDIO_MUSIC_SEQUENCE_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/span.h"

namespace YM2149 {
class YM2149;
}

namespace Stos {

// Each tick advances one VBL. Envelopes can outlast their notes.
class StosMusicSequence {
public:
	StosMusicSequence();
	bool load(Common::Span<const byte> bank, uint tune);
	void restart();
	// Transpose applies to the next note and leaves the current envelope alone.
	bool setTempo(uint tempo);
	bool setTranspose(int semitones);
	void playPsgPreset();
	void setEnvelope(byte shape, uint16 period);
	void writeRegisters(YM2149::YM2149 &chip);
	void tick();
	bool valid() const { return _valid; }
	bool notesEnded() const;
	bool silent() const;
	const byte *registers() const { return _output; }

private:
	struct Voice {
		uint16 position;
		uint16 ticks;
		uint16 repeatTarget;
		uint16 repeats;
		byte volume;
		bool noiseOnly;
		bool envelope;
		bool tremolo;
	};
	struct Effect {
		int32 start;
		byte next;
		byte speed;
		byte accumulator;
		byte count;
		int16 scale;
		int16 delta;
	};

	Common::Array<byte> _tune;
	Voice _voices[3];
	Effect _effects[7];
	// The score keeps advancing while a PSG sound borrows all three voices.
	byte _score[11];
	byte _output[14];
	byte _presetTicks;
	bool _restoreVoices;
	bool _envelopePending;
	uint16 _tempo;
	uint16 _tempoAccumulator;
	int _transpose;
	bool _valid;

	bool readWord(Voice &voice, uint16 &value);
	void nextNote(uint channel);
	void startNote(uint channel, byte duration, byte note);
	void setPeriod(uint index, uint16 period);
	void setNoise(byte period);
	void setPitch(uint channel, byte note);
	void controlVoice(uint channel, byte command, byte value);
	void startEffect(uint channel, byte command, int16 offset);
	void loadEffect(uint index, byte offset);
	void tickEffect(uint index);
};

} // namespace Stos

#endif // STOS_SHARED_AUDIO_MUSIC_SEQUENCE_H
