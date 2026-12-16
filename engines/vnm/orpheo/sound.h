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

#ifndef VNM_ORPHEO_SOUND_H
#define VNM_ORPHEO_SOUND_H

#include "vnm/sound.h"
#include "audio/mixer.h"
#include "common/array.h"
#include "common/hashmap.h"
#include "common/path.h"
#include "common/ptr.h"

class MidiDriver;

namespace Common {
class SeekableReadStream;
}

namespace VNM {

class Clock;

namespace Orpheo {

class Song;

enum { kInstrumentCount = 16, kSoundSlots = 32 };

struct SoundState {
	Common::HashMap<uint16, bool> enabled;
	Common::Array<byte> recovery;

	bool validRecovery(bool mac) const;
};

struct SampleZone {
	byte lastNote;
	byte baseNote;
	Common::Path path;
	SoundSample sample;
};

struct Instrument {
	byte device;
	bool oneShot;
	bool sampleCell;
	Common::Path source;
	Common::Array<SampleZone> zones;
	Instrument() : device(0), oneShot(false), sampleCell(false) {}
	bool readSampleCell(Common::SeekableReadStream &file);
};

// MUSIC.BIN plays AIFFs on Macintosh. DOS sequences the music device
// and sampled instruments together from the same Standard MIDI Files.
class SoundEvents {
public:
	SoundEvents(Sound &sound, Audio::Mixer &mixer, Clock &clock, bool mac, Common::SeekableReadStream &bank);
	~SoundEvents();
	bool play(uint16 event);
	void update();
	void setMasterVolume(uint percent);
	void setMusicVolume(uint percent);
	uint masterVolume() const { return _mac ? _masterVolume : 2 * (_masterVolume - 50); }
	uint musicVolume() const { return _musicVolume; }
	Common::SharedPtr<const SoundState> checkpoint() const { return _checkpoint; }
	bool restoreCheckpoint(const Common::SharedPtr<const SoundState> &saved);

private:
	struct Level {
		uint from, to;
		uint32 start, duration;
		Level() : from(0), to(0), start(0), duration(0) {}
		uint at(uint32 now) const;
		void set(uint volume, uint seconds, uint32 now);
		Level forCheckpoint(uint32 now) const;
	};
	struct Effect {
		Common::Path path;
		Audio::SoundHandle handle;
		Level level;
	};
	struct Sequence {
		Common::Path path;
		Level level;
		bool loop;
		Song *song;
		Sequence() : loop(false), song(nullptr) {}
	};
	Sound &_sound;
	Audio::Mixer &_mixer;
	Clock &_clock;
	const bool _mac;
	uint _masterVolume, _musicVolume;
	Common::SeekableReadStream &_bank;
	Effect _effects[kSoundSlots];
	Sequence _sequences[kSoundSlots];
	Instrument _instruments[kInstrumentCount];
	Common::ScopedPtr<MidiDriver> _midi;
	Common::HashMap<uint16, bool> _enabled;
	Common::SharedPtr<const SoundState> _checkpoint;
	Common::Array<byte> _playlist;
	int _playlistIndex;
	int _segueIndex;
	bool _loopPlaylist;
	Level _playlistLevel;
	uint32 _lastTick;
	bool _paused;
	uint32 _pauseStart, _pauseTime;

	void reset();
	void clearPlaylist();
	int playlistSlot() const { return _playlistIndex >= 0 ? _playlist[_playlistIndex] : -1; }
	void stopPlaylistSong();
	void startPlaylistSong(uint index);
	void pause(bool paused);
	uint32 soundTime() const;
	bool startSong(uint slot);
	void startEffect(uint slot);
	uint musicLevel(uint level) const { return level * _masterVolume * _musicVolume / 10000; }
	bool playCue(uint16 event);
	enum EventResult { kEventError, kEventEnd, kNextHeader };
	EventResult readEvent(Common::SeekableReadStream &code);
};

} // End of namespace Orpheo

} // End of namespace VNM

#endif // VNM_ORPHEO_SOUND_H
