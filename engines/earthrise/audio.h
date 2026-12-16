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

#ifndef EARTHRISE_AUDIO_H
#define EARTHRISE_AUDIO_H

#include "earthrise/game_state.h"
#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Audio {
class AudioStream;
}

namespace Earthrise {

enum SoundOutputMode {
	kSoundPCSpeaker = 0,
	kSoundTandy = 1
};

enum SoundEventKind {
	kSoundVoiceOn = 0,
	kSoundProgram,
	kSoundReprogram,
	kSoundRest,
	kSoundAmplitude,
	kSoundAttenuation,
	kSoundVoiceOff,
	kSoundLaserTone,
	kSoundLaserOff
};

struct SoundEvent {
	SoundEvent() : cpuClock(0) {}
	uint32 tick;
	// CPU clocks from START/INT1C entry in the 12MHz 80286 reference.
	// Program events name the B6 write; the two count writes follow it.
	uint32 cpuClock;
	SoundEventKind kind;
	uint16 divisor;
	byte voice;
	byte attenuation;
};

struct SoundInterruptSpan {
	uint32 firstTick, lastTick, clocks;
};

struct SoundTimeline {
	SoundTimeline() : mode(kSoundPCSpeaker), durationTicks(0), interruptPhase(0),
			pcSpeakerTiming(false), startClocks(0), clearTunes(false), laser(false) {}

	SoundOutputMode mode;
	uint32 durationTicks;
	// Phase at forecast creation, in 1/1000 PIT clocks since the last BIOS tick.
	// A restarted SOUNDX cue shares the running interrupt clock.
	uint32 interruptPhase;
	// Integer instruction timings, zero additional bus wait states, with the
	// service clock anchored at INT1C entry. This is a reproducible reference,
	// not a claim about an unknown BIOS, prefetch state or physical machine.
	bool pcSpeakerTiming;
	uint32 startClocks;
	// The cue called CLEARTUNES before START. Tandy clears PSG attenuation,
	// independently of direct CRT output on the PIT.
	bool clearTunes;
	bool laser;
	// Consecutive equal-duration interrupts share one entry; a wrapped native
	// duration therefore does not allocate one object per otherwise idle tick.
	Common::Array<SoundInterruptSpan> interrupts;
	Common::Array<SoundEvent> events;
};

// The stream owns a snapshot of the sequencer's timeline.
// The caller transfers the returned stream to the mixer or deletes it.
Audio::AudioStream *makeSoundStream(const SoundTimeline &timeline, uint32 sampleRate);

class SoundCueLibrary {
public:
	// The manual prompt and the WINTER score share the same SOL.EXE image.
	bool load(Common::Array<byte> &solCode);
	bool loadMusicCues(const Common::Array<byte> &music);
	bool loadWinterCue(const Common::Array<byte> &solCode);

	static uint32 generateComputerNotes(uint32 seed, Common::String *notation);

private:
	friend class SoundSequencer;

	enum NotationDialect {
		kSoundXNotation,
		kSound2Notation
	};
	struct VoiceSource {
		byte voice;
		Common::String notation;
	};
	struct Cue {
		const char *name;
		Common::Array<VoiceSource> voices;
		NotationDialect notationDialect;
		byte startVoiceCount;
		bool clearTunes;
		bool laser;
	};
	struct VoiceRecord {
		uint16 duration;
		uint16 divisor;
		bool rest;

		bool isAmplitude() const { return divisor == 0xFFFE; }
	};
	struct VoiceProgram {
		byte voice;
		Common::Array<VoiceRecord> records;
		VoiceProgram() : voice(0) {}
	};

	bool buildCues(const Common::Array<byte> &music);
	void addCue(SoundCueCode code, const char *name, byte voiceCount, bool clearTunes,
			Common::Array<VoiceSource> voices);
	static VoiceSource makeVoice(byte number, const Common::String &notation);
	static Common::Array<VoiceSource> makeSingleVoice(const Common::String &notation);
	bool compilePrograms(const Cue &cue, SoundOutputMode mode,
		Common::Array<VoiceProgram> &programs) const;
	bool compileIsolatedTimeline(const Cue &cue, SoundOutputMode mode,
		SoundTimeline &timeline) const;

	// IDs start at one. WINTER is the last slot and comes from SOL.EXE.
	Common::Array<Cue> _cues;
};

/** Host-neutral retained SOUNDX queues and prepared output events.
 *
 * The host thread owns queue mutation. The mixer consumes an immutable
 * forecast of voice/PIT/SN76489 events without touching gameplay or resources.
 */
class SoundSequencer {
public:
	SoundSequencer();

	bool start(const SoundCueLibrary &cues, SoundCueCode code, SoundOutputMode mode,
			uint32 seed = 0x45525448);
	// Native CLEARTUNES retains interrupt phase, FIRSTRUN and amplitudes.
	void clearTunes();
	// Full host reset, used when disposing of playback rather than by a cue.
	void stop();
	void advance(uint32 elapsedMilliseconds);
	// Gameplay waits on SOUNDX queues. The mixer alone plays WINTER and the laser.
	bool voiceActive(byte voice) const;
	bool setTandyAttenuation(byte attenuation);
	const SoundTimeline &timeline() const { return _timeline; }

private:
	typedef SoundCueLibrary::VoiceRecord VoiceRecord;
	struct SoundXState {
		SoundXState();
		void clear();
		bool playing() const;
		void start(byte voices, SoundOutputMode mode, SoundTimeline &timeline);
		void tick(SoundOutputMode mode, uint32 tick, SoundTimeline *timeline);

		VoiceRecord records[3][40];
		uint count[3];
		bool active[3];
		byte attenuation[3];
		byte amplitude;
		byte flip3;
		bool firstRun;
	};

	void clearTimeline();
	void forecastSoundX();

	SoundXState _soundX;
	bool _usingSoundX;
	uint32 _interruptPhase;
	SoundTimeline _timeline;
};

} // End of namespace Earthrise

#endif // EARTHRISE_AUDIO_H
