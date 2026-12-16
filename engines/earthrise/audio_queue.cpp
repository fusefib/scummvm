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

#include "earthrise/audio.h"

#include "common/textconsole.h"
#include "common/util.h"

namespace Earthrise {

namespace {

const uint32 kInterruptInterval = 65536000;
const uint32 kPITClock = 1193180;

void emit(SoundTimeline *timeline, uint32 tick, byte voice,
		SoundEventKind kind, uint16 divisor = 0,
		byte attenuation = 0xFF, uint32 cpuClock = 0) {
	if (!timeline)
		return;
	SoundEvent event;
	event.tick = tick;
	event.cpuClock = cpuClock;
	event.voice = voice;
	event.kind = kind;
	event.divisor = divisor;
	event.attenuation = attenuation;
	timeline->events.push_back(event);
}

// SOUNDX's PC path uses the 80286 real-mode instruction counts. Direct CALL,
// RET and JMP include the known target-instruction length. INT1C entry is the
// reference timer boundary: ROM BIOS work, bus wait states and prefetch stalls
// are outside this deterministic reference. Memory operands are aligned; no
// base+index+displacement addressing occurs in these paths.
struct SpeakerTiming {
	uint32 cpuClock;
	SpeakerTiming(uint32 start) : cpuClock(start) {}
	uint32 gate(bool enabled, uint returnBytes) {
		// CALL; CMP/JZ; IN; OR/AND; OUT at SOUNDX:0D0A or 0D4D.
		const uint32 port = cpuClock + 12 + 6 + 3 + 5 + 3 + 3;
		cpuClock = port + (enabled ? 3 : 0) + 11 + returnBytes;
		return port;
	}
	uint32 program(uint returnBytes) {
		// 0E1C..0E31: B6, low and high OUTs are five clocks apart.
		const uint32 port = cpuClock + 12 + 6 + 3 + 3 + 2 + 3;
		cpuClock = port + 10 + 5 + 11 + returnBytes;
		return port;
	}
};

void recordInterrupt(SoundTimeline *timeline, uint32 tick, uint32 clocks) {
	if (!timeline || !timeline->pcSpeakerTiming)
		return;
	if (!timeline->interrupts.empty()) {
		SoundInterruptSpan &last = timeline->interrupts.back();
		if (last.lastTick + 1 == tick && last.clocks == clocks) {
			last.lastTick = tick;
			return;
		}
	}
	SoundInterruptSpan span;
	span.firstTick = span.lastTick = tick;
	span.clocks = clocks;
	timeline->interrupts.push_back(span);
}

} // End of anonymous namespace

SoundSequencer::SoundXState::SoundXState()
	: amplitude(4), flip3(0), firstRun(false) {
	for (uint voice = 0; voice < 3; ++voice)
		attenuation[voice] = 4;
	clear();
}

void SoundSequencer::SoundXState::clear() {
	// SOUNDX:0000..008A touches no amplitude, FIRSTRUN or timer state.
	for (uint voice = 0; voice < 3; ++voice) {
		active[voice] = false;
		count[voice] = 0;
		for (uint record = 0; record < 40; ++record)
			records[voice][record] = VoiceRecord();
	}
}

bool SoundSequencer::SoundXState::playing() const {
	return active[0] || active[1] || active[2];
}

void SoundSequencer::SoundXState::start(byte voices,
		SoundOutputMode mode, SoundTimeline &timeline) {
	// SOUNDX:0D90..0E1C starts the reached head without resetting duration,
	// population or unselected voices. A zero initial head is programmed too.
	const uint selected = MIN<uint>(voices, mode == kSoundTandy ? 3 : 1);
	timeline.pcSpeakerTiming = mode == kSoundPCSpeaker;
	// START1/2/3:0DED..0E1C mask interrupts through the following far return.
	// The reference uses a two-byte caller instruction after that return.
	SpeakerTiming timing(3 + 18 + 6 + 3 + 2 + 3);
	for (uint voice = 0; voice < selected; ++voice) {
		active[voice] = true;
		firstRun = true;
		if (mode == kSoundTandy)
			attenuation[voice] = amplitude;
		emit(&timeline, 0, voice + 1, kSoundVoiceOn, 0,
				mode == kSoundTandy ? attenuation[voice] : 0xFF,
				timeline.pcSpeakerTiming ? timing.gate(true, 4) : 0);
		const VoiceRecord &head = records[voice][0];
		timing.cpuClock += 5 + 5 + 5; // ES, SI, ES:[SI+2].
		emit(&timeline, 0, voice + 1, kSoundProgram, head.divisor,
				0xFF, timeline.pcSpeakerTiming ? timing.program(1) : 0);
	}
	if (timeline.pcSpeakerTiming)
		// START2/3 return to a five-byte CMP, then skip their Tandy calls.
		timeline.startClocks = timing.cpuClock + (voices > 1 ? 20 + 6 + 7 : 16) + 2 + 17;
}

void SoundSequencer::SoundXState::tick(SoundOutputMode mode,
		uint32 tick, SoundTimeline *timeline) {
	// SOUNDX:0E83..107D: one interpreter serves both the reached queue and
	// the immutable forecast. FIRSTRUN is shared across voices in this order.
	const uint voices = mode == kSoundTandy ? 3 : 1;
	const bool speaker = mode == kSoundPCSpeaker;
	// 1036..1051 saves seven registers, loads DS through 0000:00B0 and
	// enters the active voice. The inactive branch reaches the same tail.
	SpeakerTiming timing(active[0] ? 54 : 47);
	for (uint voice = 0; voice < voices; ++voice) {
		if (!active[voice])
			continue;
		VoiceRecord *queue = records[voice];
		if (speaker)
			timing.cpuClock += 5 + 5 + 6 + (firstRun ? 3 : 7);
		if (firstRun) {
			if (speaker)
				timing.cpuClock += 5;
			emit(timeline, tick, voice + 1, kSoundReprogram,
					queue[0].divisor, 0xFF,
					speaker ? timing.program(3) : 0);
		}
		--queue[0].duration; // Native unsigned word: zero wraps to 65535.
		if (speaker)
			timing.cpuClock += 5 + 2 + 3 + 6;
		// 0EA0..0EB4 also runs for PC voice1. Its portC0 write is inaudible
		// there, but its branch and memory updates affect the interrupt time.
		if ((speaker && attenuation[voice] != 15) ||
				(mode == kSoundTandy && attenuation[voice] < 15)) {
			if (voice != 2 || (++flip3 & 0xFE)) {
				++attenuation[voice];
				if (speaker)
					timing.cpuClock += 3 + 7 + 3 + 5 + 3 + 3 + 5;
				else
					emit(timeline, tick, voice + 1, kSoundAttenuation,
							0, attenuation[voice]);
			}
		} else if (speaker) {
			timing.cpuClock += 7;
		}
		if (speaker)
			timing.cpuClock += 3 + (queue[0].duration ? 7 : 3);
		if (queue[0].duration) {
			if (speaker)
				timing.cpuClock += 16;
			continue;
		}
		// 0EB9..0ECB shifts 39 records and clears only the last divisor.
		// SETVOICE's append count does not shrink when playback consumes a note.
		if (speaker)
			timing.cpuClock += 3 + 2 + 156 * (5 + 3 + 2 + 8) - 4 + 5 + 2 + 3 + 2 + 3 + 5;
		for (uint record = 0; record < 39; ++record)
			queue[record] = queue[record + 1];
		queue[39].divisor = 0;
		attenuation[voice] = 15;
		if (voice == 2)
			flip3 = 0;
		const VoiceRecord &head = queue[0];
		if (!head.divisor) {
			if (speaker)
				timing.cpuClock += 10 + 3;
			active[voice] = false;
			emit(timeline, tick, voice + 1, kSoundVoiceOff,
					0, mode == kSoundTandy ? 15 : 0xFF,
					speaker ? timing.gate(false, 1) : 0);
		} else if (head.divisor == 0xFFFF) {
			if (speaker)
				timing.cpuClock += 16;
			emit(timeline, tick, voice + 1, kSoundRest,
					head.divisor, mode == kSoundTandy ? 15 : 0xFF,
					speaker ? timing.gate(false, 1) : 0);
		} else {
			if (speaker)
				timing.cpuClock += 22 + 2;
			if (voice == 0)
				emit(timeline, tick, voice + 1, kSoundVoiceOff,
						0, mode == kSoundTandy ? 15 : 0xFF,
						speaker ? timing.gate(false, 3) : 0);
			if (mode == kSoundTandy)
				attenuation[voice] = amplitude;
			firstRun = true;
			emit(timeline, tick, voice + 1, kSoundVoiceOn,
					0, mode == kSoundTandy ? amplitude : 0xFF,
					speaker ? timing.gate(true, 3) : 0);
			emit(timeline, tick, voice + 1, kSoundProgram, head.divisor,
					0xFF, speaker ? timing.program(3) : 0);
			if (speaker)
				timing.cpuClock += 8;
		}
		if (speaker)
			timing.cpuClock += 16;
	}
	// 1054..107D: PC branch, FIRSTRUN reset, seven POPs, STI/IRET.
	// The resumed reference instruction is two bytes long.
	if (speaker)
		recordInterrupt(timeline, tick, timing.cpuClock + 6 + 7 + 3 + 35 + 2 + 19);
	firstRun = false; // The interrupt clears it even when no voice was active.
}

SoundSequencer::SoundSequencer()
	: _usingSoundX(false), _interruptPhase(0) {
}

bool SoundSequencer::start(const SoundCueLibrary &cues, SoundCueCode code,
		SoundOutputMode mode, uint32 seed) {
	if (code <= kSoundCueNone || (uint)code > cues._cues.size() ||
			!cues._cues[code - 1].name || (_usingSoundX && _timeline.mode != mode)) {
		clearTunes();
		return false;
	}
	const SoundCueLibrary::Cue &cue = cues._cues[code - 1];
	if (cue.laser || cue.notationDialect == SoundCueLibrary::kSound2Notation) {
		// Laser clears SOUNDX before CRT output. Intro SOUND2 owns its separate,
		// longer fresh program and never appends into these 40-record queues.
		clearTunes();
		if (!cues.compileIsolatedTimeline(cue, mode, _timeline))
			return false;
		// CRT laser output clears the queues, not the resident INT1C clock.
		// SOUND2 belongs to the separate intro executable and fresh schedule.
		if (cue.laser)
			_timeline.interruptPhase = _interruptPhase;
		return true;
	}
	SoundCueLibrary::Cue proceduralCue;
	const SoundCueLibrary::Cue *effective = &cue;
	if (code == kSoundCueComputer) {
		Common::String notation;
		cues.generateComputerNotes(seed, &notation);
		proceduralCue = cue;
		proceduralCue.voices = cues.makeSingleVoice(notation);
		effective = &proceduralCue;
	}
	Common::Array<SoundCueLibrary::VoiceProgram> programs;
	if (!cues.compilePrograms(*effective, mode, programs)) {
		clearTunes();
		return false;
	}
	// An overflow discards all voices, including any records appended here.
	if (cue.clearTunes)
		_soundX.clear();
	for (uint program = 0; program < programs.size(); ++program) {
		const SoundCueLibrary::VoiceProgram &source = programs[program];
		const uint voice = source.voice - 1;
		if (voice >= 3 || source.records.size() > 40 - _soundX.count[voice]) {
			warning("Earthrise: cue '%s' exceeds retained queue capacity", cue.name);
			clearTunes();
			return false;
		}
		for (uint recordIndex = 0; recordIndex < source.records.size(); ++recordIndex)
			_soundX.records[voice][_soundX.count[voice]++] = source.records[recordIndex];
	}
	_timeline = SoundTimeline();
	_usingSoundX = true;
	_timeline.mode = mode;
	_timeline.interruptPhase = _interruptPhase;
	_timeline.clearTunes = cue.clearTunes;
	_soundX.start(cue.startVoiceCount, mode, _timeline);
	forecastSoundX();
	return true;
}

void SoundSequencer::forecastSoundX() {
	SoundXState forecast = _soundX;
	uint32 tick = 0;
	while (forecast.playing())
		forecast.tick(_timeline.mode, ++tick, &_timeline);
	_timeline.durationTicks = tick;
}

bool SoundSequencer::setTandyAttenuation(byte attenuation) {
	if (_soundX.amplitude == attenuation)
		return false;
	_soundX.amplitude = attenuation;
	if (!_soundX.playing())
		return false;
	// VOLUME changes the next note's level. Keep the playing voices and
	// their current envelope until the next SOUNDX interrupt reaches it.
	_timeline.events.clear();
	_timeline.clearTunes = false;
	_timeline.interruptPhase = _interruptPhase;
	forecastSoundX();
	return true;
}

void SoundSequencer::clearTimeline() {
	_timeline = SoundTimeline();
	_usingSoundX = false;
}

void SoundSequencer::clearTunes() {
	_soundX.clear();
	clearTimeline();
}

void SoundSequencer::stop() {
	_soundX = SoundXState();
	_interruptPhase = 0;
	clearTimeline();
}

void SoundSequencer::advance(uint32 elapsedMilliseconds) {
	const uint64 elapsed = _interruptPhase + (uint64)elapsedMilliseconds * kPITClock;
	uint32 ticks = (uint32)(elapsed / kInterruptInterval);
	_interruptPhase = (uint32)(elapsed % kInterruptInterval);
	while (ticks && _soundX.playing()) {
		_soundX.tick(_timeline.mode, 0, nullptr);
		--ticks;
	}
	if (ticks)
		_soundX.firstRun = false;
}

bool SoundSequencer::voiceActive(byte voice) const {
	return voice >= 1 && voice <= 3 && _soundX.active[voice - 1];
}

} // End of namespace Earthrise
