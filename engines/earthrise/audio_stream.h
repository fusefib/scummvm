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

#ifndef EARTHRISE_AUDIO_STREAM_H
#define EARTHRISE_AUDIO_STREAM_H

#include "earthrise/audio.h"
#include "audio/audiostream.h"

namespace Common {
class Mutex;
}

namespace Earthrise {

// A continuous host stream owns the shared speaker, independently of SOUNDX
// queue activity. CRT writes preserve its forecast; only a new cue replaces
// future events. Controls and mixer reads share a mutex. Finite
// streams are single-threaded snapshots and need no host system or mutex.
class SoundStream : public Audio::AudioStream {
public:
	SoundStream(const SoundTimeline &timeline, uint32 sampleRate, bool continuous = false);
	~SoundStream() override;
	int readBuffer(int16 *buffer, int numSamples) override;
	bool isStereo() const override { return false; }
	int getRate() const override { return _sampleRate; }
	bool endOfData() const override { return _sample >= _sampleCount; }

	// Only the continuous gameplay stream receives controls.
	void replaceTimeline(const SoundTimeline &timeline, uint32 milliseconds = 0);
	void sound(uint16 frequency, uint32 milliseconds = 0);
	void noSound(uint32 milliseconds = 0);
	// Native CLEARTUNES silences the selected music device. In Tandy mode,
	// an independent direct CRT tone continues until NOSOUND.
	void clearTunes(uint32 milliseconds = 0);
	// Host-wide silence for teardown, disabled output and failed preparation.
	void clear(uint32 milliseconds = 0);

private:
	SoundStream(const SoundStream &);
	SoundStream &operator=(const SoundStream &);

	enum ControlKind { kReplaceTimeline, kSound, kNoSound, kClearTunes, kClear };
	struct Control {
		ControlKind kind;
		uint64 cpuClock;
		uint16 frequency;
		SoundTimeline timeline;
		Control(ControlKind operation) : kind(operation), cpuClock(0), frequency(0) {}
	};
	void submitControl(Control &control, uint32 milliseconds);
	void applyControl(Control &control);
	Common::Array<Control> _controls;
	uint _controlIndex;
	uint64 _controlOriginClock;
	uint32 _controlOriginMilliseconds;
	bool _controlClockStarted;

	struct Oscillator {
		uint16 period, remaining;
		bool high;
		byte attenuation;
	};
	void advanceTandy(uint64 cpuClock);
	void advanceTandyEdges(uint64 edge);
	void muteTandy();
	void applyDueEvents();
	void applyEvent(const SoundEvent &event);
	void advanceSpeaker(uint64 targetCpuClock);
	void advancePit(uint64 cpuClock);
	void advancePitEdges(uint64 edge);
	void writeGate(bool enabled);
	void writeMode();
	void writeCount(byte value);
	void beginCrt(bool sound, uint16 divisor);
	void finishCrtInstruction();
	void beginInterrupt();
	uint64 interruptClock(uint32 tick) const;
	uint64 serviceEventClock() const;
	uint64 tickEventClock() const;
	void applyServiceEvent();
	void installTimeline(SoundTimeline &timeline);
	uint32 interruptDuration(uint32 tick);

	// Only the speaker-visible CRT instructions are stepped. The registers
	// cached by IN/MOV survive INT1C, as they do in SOUNDX:1036..107D.
	enum CrtStep {
		kCrtIdle, kCrtRead, kCrtTest, kCrtBranch, kCrtOr,
		kCrtGate, kCrtModeMove, kCrtMode, kCrtLowMove, kCrtLow,
		kCrtHighMove, kCrtHigh, kCrtAnd, kCrtOff
	};
	CrtStep _crtStep;
	bool _crtSound;
	bool _crtGate;
	uint16 _crtDivisor;
	uint64 _clock;
	uint64 _crtNext;
	bool _serviceActive;
	uint64 _serviceStart;
	uint64 _serviceEnd;
	uint32 _serviceTick;
	uint32 _nextTick;
	uint _interruptSpan;
	uint _programPhase;

	// The PIT's count-write latch belongs to the device, not to a caller.
	// A lone byte survives an IRQ, NOSOUND, CLEARTUNES and later CRT calls.
	bool _pitGate;
	bool _pitHigh;
	bool _pitExpectHigh;
	bool _pitWaiting;
	bool _pitLoading;
	bool _pitPending;
	byte _pitLow;
	uint16 _pitCount;
	uint16 _pitDivisor;
	uint64 _pitNext;

	SoundTimeline _timeline;
	uint32 _sampleRate;
	uint64 _sample;
	uint64 _sampleCount;
	uint64 _timelineStart;
	uint _eventIndex;
	Common::Mutex *_mutex;
	uint64 _tandyEdge;
	Oscillator _voices[4];
};

} // End of namespace Earthrise

#endif // EARTHRISE_AUDIO_STREAM_H
