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

#ifndef STOS_SHARED_AUDIO_MUSIC_H
#define STOS_SHARED_AUDIO_MUSIC_H

#include "stos/shared/audio/music_sequence.h"

#include "audio/mixer.h"
#include "common/ptr.h"
#include "common/scummsys.h"

#ifdef ATARI
namespace YM2149 {

class YM2149;

} // namespace YM2149
#endif

namespace Stos {

class StosMusicStream;

class StosMusicPlayer {
public:
	explicit StosMusicPlayer(Audio::Mixer *mixer);
	~StosMusicPlayer();

	// A rejected bank leaves playback unchanged.
	bool loadBank(const byte *data, uint32 size);
	void play();
	// Tune numbers start at one.
	void playTune(const Common::Array<byte> &bank, uint tune);
	void playPsgPreset();
	void setEnvelope(byte shape, uint16 period);
	void stop();
	// Host pause is independent of the game's MUSIC FREEZE.
	void pause(bool paused);
	bool setTempo(uint tempo);
	bool setTranspose(int semitones);
	void freeze();
	void resume();
	bool frozen() const { return _state == kFrozen; }

private:
	enum Playback { kStopped, kPlaying, kFrozen };
	Audio::Mixer *const _mixer;
	StosMusicSequence _sequence;
	Playback _state;
	bool _paused;
	bool prepareOutput();
	void startOutput();
	void startScore(StosMusicSequence *next);
	void closeOutput();
	void applySuspension();

#ifdef ATARI
	Common::ScopedPtr<YM2149::YM2149> _chip;
	void tickNative();
#else
	Audio::SoundHandle _handle;
	Common::ScopedPtr<StosMusicStream> _stream;
	bool _outputPaused;
#endif
};

} // namespace Stos

#endif // STOS_SHARED_AUDIO_MUSIC_H
