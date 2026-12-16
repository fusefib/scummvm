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

#include "earthrise/audio_stream.h"

#include "common/mutex.h"
#include "common/util.h"

namespace Earthrise {

namespace {

const uint32 kSpeakerCPUClock = 12000000;
const uint32 kSpeakerPITClock = 1193180;
// PCjr/TI tone reference: nominal 3.579545MHz, divided by16 for the counters.
// This is independent of SOUNDX's 94886.24 notation-to-divisor conversion.
const uint32 kTandyChipClock = 3579545;
const uint64 kNever = ~(uint64)0;

uint64 scaleClock(uint64 value, uint32 numerator, uint32 denominator,
		bool roundUp = false) {
	return value / denominator * numerator +
			(value % denominator * numerator + (roundUp ? denominator - 1 : 0)) / denominator;
}

uint64 eventSample(const SoundTimeline &timeline, uint32 sampleRate,
		uint32 tick, bool roundUp = false) {
	const uint64 clocks = (uint64)tick * 65536000ULL;
	return scaleClock(clocks > timeline.interruptPhase ? clocks - timeline.interruptPhase : 0,
			sampleRate, 1193180000U, roundUp);
}

} // End of anonymous namespace

SoundStream::SoundStream(const SoundTimeline &timeline, uint32 sampleRate, bool continuous)
	: _controlIndex(0), _controlOriginClock(0), _controlOriginMilliseconds(0),
	  _controlClockStarted(false), _crtStep(kCrtIdle), _crtSound(false), _crtGate(false),
	  _crtDivisor(0), _clock(0), _crtNext(kNever), _serviceActive(false),
	  _serviceStart(0), _serviceEnd(0), _serviceTick(0), _nextTick(1),
	  _interruptSpan(0), _programPhase(0), _pitGate(false), _pitHigh(true),
	  _pitExpectHigh(false), _pitWaiting(true), _pitLoading(false), _pitPending(false),
	  _pitLow(0), _pitCount(0), _pitDivisor(0), _pitNext(kNever),
	  _sampleRate(sampleRate), _sample(0), _sampleCount(kNever), _timelineStart(0), _eventIndex(0),
	  _mutex(continuous ? new Common::Mutex() : nullptr), _tandyEdge(0) {
	for (uint index = 0; index < ARRAYSIZE(_voices); ++index) {
		_voices[index].period = 1024;
		// Explicit cold-stream phase reference: first divider edge toggles.
		// The physical power-on phase is not established by native evidence.
		_voices[index].remaining = 1;
		_voices[index].high = false;
		_voices[index].attenuation = 15;
	}
	SoundTimeline initial(timeline);
	// The resident INT1C hook also runs when its queues are empty. The
	// continuous host starts its reference clock here; a cue supplies the
	// running logical phase when it subsequently replaces the forecast.
	if (continuous && initial.mode == kSoundPCSpeaker && initial.events.empty())
		initial.pcSpeakerTiming = true;
	installTimeline(initial);
	if (continuous)
		return;

	// Only WINTER and the pod alarm play to a fixed end.
	uint64 end;
	if (_timeline.pcSpeakerTiming) {
		end = interruptClock(_timeline.durationTicks);
		if (!_timeline.interrupts.empty())
			end += _timeline.interrupts.back().clocks;
		end = MAX<uint64>(end, _timeline.startClocks);
	} else {
		end = scaleClock(eventSample(_timeline, _sampleRate, _timeline.durationTicks, true),
				kSpeakerCPUClock, _sampleRate);
	}
	_sampleCount = MAX<uint64>(1, scaleClock(end, _sampleRate, kSpeakerCPUClock, true));
}

SoundStream::~SoundStream() {
	delete _mutex;
}

void SoundStream::submitControl(Control &control, uint32 milliseconds) {
	assert(_mutex);
	Common::StackLock lock(*_mutex);
	const uint64 rendered = scaleClock(_sample, kSpeakerCPUClock, _sampleRate);
	// Preserve host-time spacing between calls received before the next
	// read, including the pulse in SOUND/DELAY1/NOSOUND.
	if (!_controlClockStarted) {
		_controlOriginClock = rendered;
		_controlOriginMilliseconds = milliseconds;
		_controlClockStarted = true;
	}
	control.cpuClock = _controlOriginClock +
			(uint64)(uint32)(milliseconds - _controlOriginMilliseconds) * (kSpeakerCPUClock / 1000);
	if (control.cpuClock < rendered) {
		_controlOriginClock += rendered - control.cpuClock;
		control.cpuClock = rendered;
	}
	_controls.push_back(Common::move(control));
}

void SoundStream::applyControl(Control &control) {
	switch (control.kind) {
	case kReplaceTimeline:
		installTimeline(control.timeline);
		break;
	case kSound:
		// CRT:02CC..02D8 divides this integer constant only for frequency > 18.
		if (control.frequency > 18)
			beginCrt(true, (uint16)(1193181U / control.frequency));
		break;
	case kNoSound:
		// CRT:02F3..02FA changes the gate alone. IRQ output remains scheduled.
		beginCrt(false, 0);
		break;
	case kClearTunes:
	case kClear:
		_timeline.events.clear();
		_timeline.interrupts.clear();
		_eventIndex = 0;
		if (control.kind == kClear || _timeline.mode == kSoundPCSpeaker)
			writeGate(false);
		muteTandy();
		break;
	}
}

void SoundStream::installTimeline(SoundTimeline &timeline) {
	_timeline = Common::move(timeline);
	if (_timeline.mode == kSoundTandy && _timeline.clearTunes)
		muteTandy();
	_timelineStart = _clock;
	_eventIndex = _interruptSpan = _programPhase = 0;
	_nextTick = 1;
	_serviceActive = _timeline.pcSpeakerTiming && _timeline.startClocks;
	_serviceStart = _clock;
	_serviceEnd = _clock + _timeline.startClocks;
	_serviceTick = 0;
}

void SoundStream::replaceTimeline(const SoundTimeline &timeline, uint32 milliseconds) {
	Control control(kReplaceTimeline);
	control.timeline = timeline;
	submitControl(control, milliseconds);
}

void SoundStream::sound(uint16 frequency, uint32 milliseconds) {
	Control control(kSound);
	control.frequency = frequency;
	submitControl(control, milliseconds);
}

void SoundStream::noSound(uint32 milliseconds) {
	Control control(kNoSound);
	submitControl(control, milliseconds);
}

void SoundStream::clear(uint32 milliseconds) {
	Control control(kClear);
	submitControl(control, milliseconds);
}

void SoundStream::clearTunes(uint32 milliseconds) {
	Control control(kClearTunes);
	submitControl(control, milliseconds);
}

void SoundStream::muteTandy() {
	for (uint index = 0; index < ARRAYSIZE(_voices); ++index)
		_voices[index].attenuation = 15;
}

void SoundStream::advanceTandy(uint64 cpuClock) {
	if (_timeline.mode == kSoundTandy)
		advanceTandyEdges(scaleClock(cpuClock, kTandyChipClock, kSpeakerCPUClock * 16));
}

void SoundStream::advanceTandyEdges(uint64 edge) {
	if (edge <= _tandyEdge)
		return;
	const uint64 elapsed = edge - _tandyEdge;
	for (uint index = 1; index < ARRAYSIZE(_voices); ++index) {
		Oscillator &voice = _voices[index];
		if (elapsed < voice.remaining) {
			voice.remaining -= (uint16)elapsed;
		} else {
			// Register writes replace only the reload period. The current
			// countdown and output survive, including while attenuated off.
			const uint64 afterBorrow = elapsed - voice.remaining;
			if (!(afterBorrow / voice.period & 1))
				voice.high = !voice.high;
			voice.remaining = (uint16)(voice.period - afterBorrow % voice.period);
		}
	}
	_tandyEdge = edge;
}

void SoundStream::advancePit(uint64 cpuClock) {
	advancePitEdges(scaleClock(cpuClock, kSpeakerPITClock, kSpeakerCPUClock));
}

void SoundStream::advancePitEdges(uint64 edge) {
	while (_pitNext <= edge) {
		if (_pitLoading) {
			_pitLoading = false;
			_pitDivisor = _pitCount;
			_pitHigh = true;
		} else {
			_pitHigh = !_pitHigh;
			if (_pitPending)
				_pitDivisor = _pitCount;
		}
		_pitPending = false;
		const uint32 divisor = _pitDivisor ? _pitDivisor : 65536;
		_pitNext += MAX<uint32>(1, _pitHigh ? (divisor + 1) / 2 : divisor / 2);
	}
}

void SoundStream::writeGate(bool enabled) {
	if (_pitGate == enabled)
		return;
	_pitGate = enabled;
	_pitHigh = true;
	_pitNext = kNever;
	_pitLoading = false;
	if (enabled && !_pitWaiting) {
		_pitLoading = true;
		_pitNext = scaleClock(_clock, kSpeakerPITClock, kSpeakerCPUClock) + 1;
	}
}

void SoundStream::writeMode() {
	// B6 resets the low/high write selector and drives OUT high immediately.
	// It does not change port61's gate or complete an unfinished count pair.
	_pitExpectHigh = false;
	_pitWaiting = true;
	_pitLoading = _pitPending = false;
	_pitHigh = true;
	_pitNext = kNever;
}

void SoundStream::writeCount(byte value) {
	if (!_pitExpectHigh) {
		_pitLow = value;
		_pitExpectHigh = true;
		return;
	}
	_pitExpectHigh = false;
	_pitCount = _pitLow | (value << 8);
	if (_pitWaiting || !_pitGate) {
		_pitWaiting = false;
		_pitPending = false;
		_pitLoading = _pitGate;
		if (_pitGate)
			_pitNext = scaleClock(_clock, kSpeakerPITClock, kSpeakerCPUClock) + 1;
	} else {
		// Mode3 transfers a complete replacement at the next half-cycle.
		_pitPending = true;
	}
}

void SoundStream::beginCrt(bool sound, uint16 divisor) {
	_crtSound = sound;
	_crtDivisor = divisor;
	_crtStep = kCrtRead;
	_crtNext = _clock + 5;
}

void SoundStream::finishCrtInstruction() {
	uint clocks = 0;
	switch (_crtStep) {
	case kCrtRead:
		_crtGate = _pitGate;
		_crtStep = _crtSound ? kCrtTest : kCrtAnd;
		clocks = 3;
		break;
	case kCrtTest:
		_crtStep = kCrtBranch;
		clocks = _crtGate ? 7 : 3;
		break;
	case kCrtBranch:
		_crtStep = _crtGate ? kCrtLowMove : kCrtOr;
		clocks = _crtGate ? 2 : 3;
		break;
	case kCrtOr:
		_crtStep = kCrtGate;
		clocks = 3;
		break;
	case kCrtGate:
		writeGate(true);
		_crtStep = kCrtModeMove;
		clocks = 2;
		break;
	case kCrtModeMove:
		_crtStep = kCrtMode;
		clocks = 3;
		break;
	case kCrtMode:
		writeMode();
		_crtStep = kCrtLowMove;
		clocks = 2;
		break;
	case kCrtLowMove:
		_crtStep = kCrtLow;
		clocks = 3;
		break;
	case kCrtLow:
		writeCount((byte)_crtDivisor);
		_crtStep = kCrtHighMove;
		clocks = 2;
		break;
	case kCrtHighMove:
		_crtStep = kCrtHigh;
		clocks = 3;
		break;
	case kCrtHigh:
		writeCount((byte)(_crtDivisor >> 8));
		_crtStep = kCrtIdle;
		break;
	case kCrtAnd:
		_crtStep = kCrtOff;
		clocks = 3;
		break;
	case kCrtOff:
		writeGate(false);
		_crtStep = kCrtIdle;
		break;
	case kCrtIdle:
		break;
	}
	_crtNext = _crtStep == kCrtIdle ? kNever : _clock + clocks;
}

uint64 SoundStream::interruptClock(uint32 tick) const {
	const uint64 pit = (uint64)tick * 65536000ULL;
	return _timelineStart + scaleClock(pit > _timeline.interruptPhase ? pit - _timeline.interruptPhase : 0,
			kSpeakerCPUClock, 1193180000U, true);
}

uint32 SoundStream::interruptDuration(uint32 tick) {
	while (_interruptSpan < _timeline.interrupts.size() &&
			_timeline.interrupts[_interruptSpan].lastTick < tick)
		++_interruptSpan;
	if (_interruptSpan < _timeline.interrupts.size() &&
			_timeline.interrupts[_interruptSpan].firstTick <= tick)
		return _timeline.interrupts[_interruptSpan].clocks;
	return 119; // SOUNDX:1036..107D with no active PC voice.
}

void SoundStream::beginInterrupt() {
	_serviceActive = true;
	_serviceStart = _clock;
	_serviceTick = _nextTick++;
	const uint32 duration = interruptDuration(_serviceTick);
	_serviceEnd = _clock + duration;
	if (_crtStep != kCrtIdle)
		_crtNext += duration;
}

uint64 SoundStream::serviceEventClock() const {
	// Laser records belong to its foreground 10ms clock, even while the
	// resident SOUNDX hook interrupts that foreground call with an empty queue.
	if (!_timeline.pcSpeakerTiming || _eventIndex >= _timeline.events.size() ||
			_timeline.events[_eventIndex].tick != _serviceTick)
		return kNever;
	return _serviceStart + _timeline.events[_eventIndex].cpuClock + _programPhase * 5;
}

void SoundStream::applyServiceEvent() {
	const SoundEvent &event = _timeline.events[_eventIndex];
	if (event.kind == kSoundProgram || event.kind == kSoundReprogram) {
		if (!_programPhase)
			writeMode();
		else
			writeCount(_programPhase == 1 ? (byte)event.divisor : (byte)(event.divisor >> 8));
		if (++_programPhase != 3)
			return;
		_programPhase = 0;
	} else {
		applyEvent(event);
	}
	++_eventIndex;
}

void SoundStream::advanceSpeaker(uint64 targetCpuClock) {
	for (;;) {
		const bool residentTimer = _timeline.pcSpeakerTiming ||
				(_timeline.laser && _timeline.mode == kSoundPCSpeaker);
		uint64 next = kNever;
		if (_serviceActive) {
			next = MIN(_serviceEnd, serviceEventClock());
		} else if (_crtStep != kCrtIdle) {
			next = _crtNext;
		} else {
			if (_controlIndex < _controls.size())
				next = MAX(_clock, _controls[_controlIndex].cpuClock);
			if (residentTimer)
				next = MIN(next, MAX(_clock, interruptClock(_nextTick)));
			if (!_timeline.pcSpeakerTiming && _eventIndex < _timeline.events.size())
				next = MIN(next, MAX(_clock, tickEventClock()));
		}
		if (next > targetCpuClock)
			break;
		advancePit(next);
		advanceTandy(next);
		_clock = next;
		if (_serviceActive) {
			if (serviceEventClock() == next)
				applyServiceEvent();
			else
				_serviceActive = false;
			continue;
		}
		if (_crtStep != kCrtIdle)
			finishCrtInstruction();
		applyDueEvents();
		// INT1C can interrupt only after the reached CRT instruction. The
		// already completed OUT survives; its cached registers remain intact.
		if (residentTimer && interruptClock(_nextTick) <= _clock) {
			beginInterrupt();
		} else if (_crtStep == kCrtIdle && _controlIndex < _controls.size() &&
				_controls[_controlIndex].cpuClock <= _clock) {
			applyControl(_controls[_controlIndex++]);
		}
	}
	// readBuffer advances the chips from the last event to the exact sample edge.
	_clock = targetCpuClock;
}

uint64 SoundStream::tickEventClock() const {
	if (_eventIndex >= _timeline.events.size())
		return kNever;
	const uint32 tick = _timeline.events[_eventIndex].tick;
	return _timelineStart + (_timeline.laser ? (uint64)tick * (kSpeakerCPUClock / 100) :
			scaleClock(eventSample(_timeline, _sampleRate, tick), kSpeakerCPUClock, _sampleRate));
}

void SoundStream::applyDueEvents() {
	if (_timeline.pcSpeakerTiming)
		return;
	while (tickEventClock() <= _clock) {
		const SoundEvent &event = _timeline.events[_eventIndex++];
		applyEvent(event);
	}
}

void SoundStream::applyEvent(const SoundEvent &event) {
	const bool speaker = _timeline.laser || _timeline.mode == kSoundPCSpeaker;
	const uint voiceIndex = event.voice < 4 ? event.voice : 0;
	Oscillator &voice = _voices[voiceIndex];
	switch (event.kind) {
	case kSoundProgram:
	case kSoundReprogram:
		// Isolated logical timelines have no SOUNDX instruction timeline. Their
		// complete programming event still uses the same device-owned latch.
		if (speaker) {
			writeMode();
			writeCount((byte)event.divisor);
			writeCount((byte)(event.divisor >> 8));
		} else {
			// SOUNDX writes four low bits then seven continuation bits. The
			// TI chip consumes ten bits; its zero register reloads 1024. START
			// programs initial 0000/FFFF/FFFE words without interpreting them.
			voice.period = event.divisor & 0x03FF;
			if (!voice.period)
				voice.period = 1024;
		}
		break;
	case kSoundLaserTone:
		beginCrt(true, event.divisor);
		break;
	case kSoundRest:
	case kSoundVoiceOff:
	case kSoundLaserOff:
		if (speaker) {
			if (event.kind == kSoundLaserOff)
				beginCrt(false, 0);
			else
				writeGate(false);
		} else {
			voice.attenuation = 15;
		}
		break;
	case kSoundAttenuation:
		voice.attenuation = event.attenuation;
		break;
	case kSoundAmplitude:
		break;
	case kSoundVoiceOn:
		if (speaker)
			writeGate(true);
		if (event.attenuation != 0xFF)
			voice.attenuation = event.attenuation;
		break;
	}
}

int SoundStream::readBuffer(int16 *buffer, const int numSamples) {
	if (numSamples <= 0)
		return 0;
	if (_mutex)
		_mutex->lock();
	int count = 0;
	static const int16 kTandyAmplitude[16] = {
		10000, 7943, 6310, 5012, 3981, 3162, 2512, 1995,
		1585, 1259, 1000, 794, 631, 501, 398, 0
	};
	while (count < numSamples && _sample < _sampleCount) {
		advanceSpeaker(scaleClock(_sample, kSpeakerCPUClock, _sampleRate));
		// CPU instruction boundaries and PIT edges have independent phases.
		// Do not round a PCM observation down to the preceding CPU clock.
		advancePitEdges(scaleClock(_sample, kSpeakerPITClock, _sampleRate));
		if (_timeline.mode == kSoundTandy)
			advanceTandyEdges(scaleClock(_sample, kTandyChipClock, _sampleRate * 16));
		// Represent concurrent internal PIT and external PSG output in one
		// mono stream. Gains are the existing host policy, not analogue calibration.
		int32 mixed = _pitGate ? (_pitHigh ? 7000 : -7000) : 0;
		for (uint voiceIndex = 1; _timeline.mode == kSoundTandy && voiceIndex <= 3; ++voiceIndex) {
			Oscillator &voice = _voices[voiceIndex];
			const int32 amplitude = kTandyAmplitude[MIN<uint>(15, voice.attenuation)];
			mixed += voice.high ? amplitude : -amplitude;
		}
		buffer[count++] = (int16)CLIP<int32>(mixed, -32768, 32767);
		++_sample;
	}
	if (_controlIndex == _controls.size()) {
		_controls.clear();
		_controlIndex = 0;
	}
	if (_mutex)
		_mutex->unlock();
	return count;
}

Audio::AudioStream *makeSoundStream(const SoundTimeline &timeline, uint32 sampleRate) {
	if (sampleRate < 8000 || sampleRate > 192000)
		return nullptr;
	return new SoundStream(timeline, sampleRate);
}

} // End of namespace Earthrise
