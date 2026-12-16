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

#include "earthrise/random.h"
#include "earthrise/winter_score.h"

#include "common/endian.h"
#include "common/file.h"
#include "common/path.h"
#include "common/textconsole.h"
#include "common/util.h"

namespace Earthrise {

namespace {

static const uint16 kMusicSegment = 0x149D;
static const uint kMusicLength = 2759;
static const uint kSoundXQueueRecords = 40;
static const double kPITClock = 1193180.0;
// Native notation conversion, independent of the PSG's oscillator clock.
static const double kTandyDivisorClock = 94886.24;

bool appendMusicPhrase(const Common::Array<byte> &music, uint offset, Common::String &notation) {
	if (offset >= music.size() || offset + 1 + music[offset] > music.size())
		return false;
	const char *start = (const char *)music.begin() + offset + 1;
	notation.append(start, start + music[offset]);
	return true;
}

bool readMusicPhrases(const Common::Array<byte> &music, const uint16 *offsets, uint count,
		Common::String &notation) {
	notation.clear();
	for (uint i = 0; i < count; ++i) {
		if (!appendMusicPhrase(music, offsets[i], notation))
			return false;
	}
	return true;
}

int durationTicks(const Common::String &value) {
	if (value.empty() || value.size() > 2)
		return -1;
	if (value.size() == 1 && ((value[0] >= 'A' && value[0] <= 'Z') ||
							  (value[0] >= 'a' && value[0] <= 'z'))) {
		const int code = (value[0] & ~0x20) - '@';
		return code >= 1 && code <= 26 ? code << 4 : -1;
	}
	int number = 0;
	for (uint i = 0; i < value.size(); ++i) {
		const char c = value[i];
		if (c < '0' || c > '9')
			return -1;
		number = number * 10 + (c - '0');
	}
	return number >= 1 && number <= 16 ? 16 / number : -1;
}

int noteIndex(const Common::String &upperNote) {
	static const char *const kNoteNames[33] = {
		"A3", "A#3", "A4", "A#4", "A5", "A#5", "B3", "B4", "B5", "C4", "C#4",
		"C5", "C#5", "C6", "D4", "D#4", "D5", "D#5", "E3", "E4", "E5", "F3",
		"F#3", "F4", "F#4", "F5", "F#5", "G3", "G#3", "G4", "G#4", "G5", "G#5"
	};
	for (uint index = 0; index < ARRAYSIZE(kNoteNames); ++index)
		if (upperNote == kNoteNames[index])
			return (int)index;
	return -1;
}

uint16 noteFrequency(const Common::String &upperNote, bool allowSound2E3) {
	static const uint16 kNoteFrequenciesHz[33] = {
		220, 233, 440, 466, 880, 932, 247, 494, 988, 262, 277,
		523, 554, 1047, 294, 311, 587, 622, 165, 330, 659, 175,
		185, 349, 370, 698, 740, 196, 208, 392, 415, 784, 831
	};
	const int index = noteIndex(upperNote);
	return index < 0 || (index == 18 && !allowSound2E3) ? 0 : kNoteFrequenciesHz[index];
}

uint16 roundedFrequencyDivisor(uint16 frequency, SoundOutputMode mode) {
	if (!frequency)
		return 0xFFFF;
	const double clock = mode == kSoundTandy ? kTandyDivisorClock : kPITClock;
	const long value = (long)(clock / frequency + 0.5);
	return (uint16)CLIP<long>(value, 1, 65535);
}

uint16 namedNoteDivisor(uint16 frequency, SoundOutputMode mode) {
	if (!frequency)
		return 0xFFFF;
	const double clock = mode == kSoundTandy ? kTandyDivisorClock : kPITClock;
	const long value = (long)(clock / frequency);
	return (uint16)CLIP<long>(value, 1, 65535);
}

bool readSoundData(const char *filename, uint16 segment, uint32 length, Common::Array<byte> &data) {
	Common::File file;
	if (!file.open(Common::Path(filename))) {
		warning("Earthrise: could not open %s for sound cue data", filename);
		return false;
	}
	byte header[10];
	if (file.read(header, sizeof(header)) != sizeof(header) || header[0] != 'M' || header[1] != 'Z')
		return false;
	const uint32 offset = (READ_LE_UINT16(&header[8]) + (uint32)segment) * 16;
	if (offset + length > file.size() || !file.seek(offset))
		return false;
	data.resize(length);
	return file.read(data.begin(), length) == length;
}

bool rejectNotation(const char *cue, const Common::String &token,
					const char *reason) {
	warning("Earthrise: invalid sound notation in cue '%s', token '%s': %s",
			cue, token.c_str(), reason);
	return false;
}

void addTimelineEvent(SoundTimeline &timeline, uint32 tick, byte voice,
		SoundEventKind kind, uint16 divisor = 0,
		byte attenuation = 0xFF) {
	SoundEvent event;
	event.tick = tick;
	event.voice = voice;
	event.kind = kind;
	event.divisor = divisor;
	event.attenuation = attenuation;
	timeline.events.push_back(event);
}

} // End of anonymous namespace

uint32 SoundCueLibrary::generateComputerNotes(uint32 seed, Common::String *notation) {
	const uint16 upper = turboRandom(seed, 20) + 1;
	const uint32 count = turboRandom(seed, upper) + 1;
	if (notation)
		notation->clear();
	for (uint32 index = 0; index < count; ++index) {
		const uint frequency = turboRandom(seed, 5000) + 400;
		if (notation)
			*notation += Common::String::format(index ? "/q%u.16" : "q%u.16", frequency);
	}
	return seed;
}

bool SoundCueLibrary::buildCues(const Common::Array<byte> &music) {
	_cues.clear();
	_cues.resize(kSoundCueWinter);

	// Recovered routine offsets for the cues registered below:
	// taps 0095, open_normal 018E, close_normal 01D4.
	// open_lock 022F, close_lock 028A, open_cabinet 02D2.
	// close_cabinet 031A, score 035B, audrey 03DF.
	// karik 04A2, laser 0504, brelt 055A.
	// brelt_fire 0595, forcefield 05DE, computer 0696.
	// room6_computer 1BB3, room48_console 20F7, alarm 0791.
	// zeld 08AF, tymak 0934, glitten 0A11.
	static const struct {
		SoundCueCode code;
		const char *name;
		uint16 offset;
		byte startVoiceCount;
	} kSinglePhraseCues[] = {
		{kSoundCueOpenNormal,    "open_normal",   0x0174, 2},
		{kSoundCueCloseNormal,   "close_normal",  0x01BA, 2},
		{kSoundCueOpenLock,      "open_lock",     0x0200, 2},
		{kSoundCueCloseLock,     "close_lock",    0x025B, 2},
		{kSoundCueOpenCabinet,   "open_cabinet",  0x02B6, 2},
		{kSoundCueCloseCabinet,  "close_cabinet", 0x02FE, 2},
		{kSoundCueScore,         "score",         0x0346, 2},
		{kSoundCueBrelt,         "brelt",         0x0546, 1},
		{kSoundCueBreltFire,     "brelt_fire",    0x0586, 1}
	};
	for (uint i = 0; i < ARRAYSIZE(kSinglePhraseCues); ++i) {
		Common::String notation;
		if (!appendMusicPhrase(music, kSinglePhraseCues[i].offset, notation))
			return false;
		addCue(kSinglePhraseCues[i].code, kSinglePhraseCues[i].name,
				kSinglePhraseCues[i].startVoiceCount, true, makeSingleVoice(notation));
	}

	static const uint16 kTaps[] = {0x0000, 0x002A, 0x002A, 0x003B, 0x004C, 0x0051, 0x0072};
	static const uint16 kAudrey[] = {0x0387, 0x03B8};
	static const uint16 kKarik[] = {0x0441, 0x047E};
	Common::String notation;
	if (!readMusicPhrases(music, kTaps, ARRAYSIZE(kTaps), notation))
		return false;
	addCue(kSoundCueTaps, "taps", 2, true, makeSingleVoice(notation));
	if (!readMusicPhrases(music, kAudrey, ARRAYSIZE(kAudrey), notation))
		return false;
	addCue(kSoundCueAudrey, "audrey", 2, true, makeSingleVoice(notation));
	if (!readMusicPhrases(music, kKarik, ARRAYSIZE(kKarik), notation))
		return false;
	addCue(kSoundCueKarik, "karik", 1, true, makeSingleVoice(notation));
	addCue(kSoundCueLaser, "laser", 0, true, Common::Array<VoiceSource>());

	Common::String forcefieldNotation;
	for (uint i = 0; i < 9; ++i) {
		if (!appendMusicPhrase(music, 0x05C1, forcefieldNotation))
			return false;
	}
	addCue(kSoundCueForcefield, "forcefield", 1, true, makeSingleVoice(forcefieldNotation));
	addCue(kSoundCueComputer, "computer", 1, true, Common::Array<VoiceSource>());
	addCue(kSoundCueRoom6Computer, "room6_computer", 1, true,
			makeSingleVoice("q1500.16/q1300.16"));
	addCue(kSoundCueRoom48Console, "room48_console", 1, true,
			makeSingleVoice("q1300.16/q1100.16"));
	Common::String alarmNotation;
	for (uint repeat = 0; repeat < 4; ++repeat) {
		for (uint value = 600; value <= 1000; value += 100)
			alarmNotation += "q" + Common::String::format("%u", (uint)value) + ".16/";
	}
	addCue(kSoundCueAlarm, "alarm", 1, true, makeSingleVoice(alarmNotation));
	// These cues append to the reached SOUNDX queues; their call sites do not
	// clear tunes. Resource notation describes additions, not replacements.
	static const uint16 kZeldVoices[] = {0x0855, 0x0864, 0x0873};
	Common::Array<VoiceSource> zeldVoices;
	zeldVoices.reserve(ARRAYSIZE(kZeldVoices));
	for (uint i = 0; i < ARRAYSIZE(kZeldVoices); ++i) {
		Common::String voice;
		if (!appendMusicPhrase(music, kZeldVoices[i], voice))
			return false;
		zeldVoices.push_back(makeVoice(3 - i, voice));
	}
	addCue(kSoundCueZeld, "zeld", 3, false, Common::move(zeldVoices));

	static const uint16 kTymak[] = {0x092B, 0x0906, 0x0906, 0x0906, 0x092E};
	if (!readMusicPhrases(music, kTymak, ARRAYSIZE(kTymak), notation))
		return false;
	addCue(kSoundCueTymak, "tymak", 2, false, makeSingleVoice(notation));

	static const uint16 kGlittenVoice1[] = {0x099C, 0x09B1, 0x099C, 0x09D7};
	Common::String glittenVoice2;
	if (!readMusicPhrases(music, kGlittenVoice1, ARRAYSIZE(kGlittenVoice1), notation) ||
			!appendMusicPhrase(music, 0x09E9, glittenVoice2))
		return false;
	Common::Array<VoiceSource> glittenVoices(2);
	glittenVoices[0] = makeVoice(1, notation);
	glittenVoices[1] = makeVoice(2, glittenVoice2);
	addCue(kSoundCueGlitten, "glitten", 2, false, Common::move(glittenVoices));
	return true;
}

void SoundCueLibrary::addCue(SoundCueCode code, const char *name, byte voiceCount, bool clearTunes,
		Common::Array<VoiceSource> voices) {
	Cue &cue = _cues[code - 1];
	cue.name = name;
	cue.startVoiceCount = voiceCount;
	cue.notationDialect = code == kSoundCueWinter ? kSound2Notation : kSoundXNotation;
	cue.clearTunes = clearTunes;
	cue.laser = code == kSoundCueLaser;
	cue.voices = Common::move(voices);
}

SoundCueLibrary::VoiceSource SoundCueLibrary::makeVoice(
		byte number, const Common::String &notation) {
	VoiceSource source;
	source.voice = number;
	source.notation = notation;
	return source;
}

Common::Array<SoundCueLibrary::VoiceSource> SoundCueLibrary::makeSingleVoice(
		const Common::String &notation) {
	return Common::Array<VoiceSource>(1, makeVoice(1, notation));
}

bool SoundCueLibrary::load(Common::Array<byte> &solCode) {
	Common::Array<byte> music;
	if (!readSoundData("SOLUS.EXE", kMusicSegment, kMusicLength, music) ||
			!readSoundData("SOL.EXE", 0, kWinterSolCodeLength, solCode) ||
			!loadMusicCues(music) || !loadWinterCue(solCode)) {
		_cues.clear();
		return false;
	}
	return true;
}

bool SoundCueLibrary::loadMusicCues(const Common::Array<byte> &music) {
	if (music.size() == kMusicLength && buildCues(music))
		return true;
	_cues.clear();
	return false;
}

bool SoundCueLibrary::loadWinterCue(const Common::Array<byte> &solCode) {
	if (_cues.empty() || _cues[kSoundCueWinter - 1].name)
		return false;
	Common::String notation[3];
	if (!buildWinterVoiceNotation(solCode, notation))
		return false;
	Common::Array<VoiceSource> voices;
	voices.reserve(ARRAYSIZE(notation));
	for (uint voice = 0; voice < ARRAYSIZE(notation); ++voice)
		voices.push_back(makeVoice((byte)(voice + 1), notation[voice]));
	// SOL:WINTER entry point 0720.
	addCue(kSoundCueWinter, "winter", 3, true, Common::move(voices));
	return true;
}

bool SoundCueLibrary::compilePrograms(const Cue &cue, SoundOutputMode mode,
		Common::Array<VoiceProgram> &programs) const {
	programs.clear();
	const VoiceRecord initialRest = {1, 0xFFFF, true};
	for (uint sourceIndex = 0; sourceIndex < cue.voices.size(); ++sourceIndex) {
		const VoiceSource &source = cue.voices[sourceIndex];
		if (mode == kSoundPCSpeaker && source.voice > 1)
			continue;
		const Common::String &notation = source.notation;
		const bool hasHarmonicPrefix = notation.size() >= 2 && notation[0] == 'H' && notation[1] == '*';
		const bool harmonic = hasHarmonicPrefix && source.voice != 3;
		VoiceProgram primary;
		primary.voice = source.voice;
		if (cue.notationDialect == kSoundXNotation)
			primary.records.push_back(initialRest);
		VoiceProgram harmonicProgram;
		const bool companion = harmonic &&
				(mode == kSoundTandy || cue.notationDialect == kSoundXNotation);
		if (companion) {
			harmonicProgram.voice = source.voice + 1;
			// SOUNDX:0C28..0C49 appends this rest even for PC Speaker.
			// Only the harmonic notes below are gated by POLYPHON.
			if (cue.notationDialect == kSoundXNotation)
				harmonicProgram.records.push_back(initialRest);
		}
		uint position = hasHarmonicPrefix ? 2 : 0;
		while (position <= notation.size()) {
			uint end = notation.find('/', position);
			if (end == Common::String::npos)
				end = notation.size();
			const Common::String raw = notation.substr(position, end - position);
			position = end + 1;
			if (raw.empty()) {
				if (end == notation.size())
					break;
				return rejectNotation(cue.name, raw,
					"missing note/duration separator");
			}
			if (cue.notationDialect == kSound2Notation &&
				(raw[0] == 'V' || raw[0] == 'v')) {
				if (raw.size() < 2)
					return false;
				uint value = 0;
				for (uint i = 1; i < raw.size(); ++i) {
					if (raw[i] < '0' || raw[i] > '9')
						return false;
					value = value * 10 + (raw[i] - '0');
					if (value > 15)
						return false;
				}
				const VoiceRecord amplitude = {(uint16)value, 0xFFFE, false};
				primary.records.push_back(amplitude);
				if (end == notation.size())
					break;
				continue;
			}
			const uint period = raw.find('.');
			if (period == Common::String::npos)
				return rejectNotation(cue.name, raw,
					"missing note/duration separator");
			const Common::String note = raw.substr(0, period);
			const Common::String durationText = raw.substr(period + 1);
			if (durationText.size() > 2)
				return rejectNotation(cue.name, raw,
					"duration field is longer than two characters");
			const int duration = durationTicks(durationText);
			if (duration < 0)
				return rejectNotation(cue.name, raw,
					"duration is outside the notation syntax");
			Common::String upper = note;
			upper.toUppercase();
			const bool rest = upper == "X";
			bool namedNote = false;
			uint16 frequency = 0;
			if (!rest && upper.size() > 1 && upper[0] == 'Q') {
				const Common::String digits = upper.substr(1);
				uint32 value = 0;
				if (digits.empty())
					return false;
				for (uint i = 0; i < digits.size(); ++i) {
					if (digits[i] < '0' || digits[i] > '9')
						return false;
					value = value * 10 + (digits[i] - '0');
					if (value > 65535)
						return false;
				}
				if (value == 0)
					return false;
				frequency = (uint16)value;
			} else if (!rest) {
				frequency = noteFrequency(upper,
					cue.notationDialect == kSound2Notation);
				if (!frequency)
					return false;
				namedNote = true;
			}
			const uint16 divisor = rest ? 0xFFFF :
				(namedNote ? namedNoteDivisor(frequency, mode) :
				 roundedFrequencyDivisor(frequency, mode));
			VoiceRecord record = {(uint16)duration, divisor, rest};
			primary.records.push_back(record);
			if (harmonic && mode == kSoundTandy) {
				if (!rest)
					record.divisor = (uint16)MAX<uint>(1, divisor / 2);
				harmonicProgram.records.push_back(record);
			}
			if (end == notation.size())
				break;
		}
		if (cue.notationDialect == kSoundXNotation &&
			(primary.records.size() > kSoundXQueueRecords ||
			 (companion &&
			  harmonicProgram.records.size() > kSoundXQueueRecords)))
			return rejectNotation(cue.name, Common::String(),
				"program exceeds the voice queue capacity");
		programs.push_back(Common::move(primary));
		if (companion)
			programs.push_back(Common::move(harmonicProgram));
	}
	return true;
}

bool SoundCueLibrary::compileIsolatedTimeline(const Cue &cue,
		SoundOutputMode mode, SoundTimeline &timeline) const {
	timeline.laser = cue.laser;
	timeline.mode = mode;
	timeline.clearTunes = true;
	if (cue.laser) {
		timeline.durationTicks = 15;
		for (uint index = 1; index <= 15; ++index) {
			const uint16 frequency = 2000 - index * 100;
			addTimelineEvent(timeline, index - 1, 1, kSoundLaserTone,
					(uint16)(1193181U / frequency));
		}
		addTimelineEvent(timeline, 15, 1, kSoundLaserOff);
		return true;
	}

	Common::Array<VoiceProgram> programs;
	if (!compilePrograms(cue, mode, programs))
		return false;
	if (programs.empty())
		return true;
	struct State {
		uint index;
		uint remaining;
		byte attenuation;
		byte flip;
		bool active;
	};
	Common::Array<State> states(programs.size());
	byte amplitude = 4;
	for (uint i = 0; i < programs.size(); ++i) {
		while (states[i].index < programs[i].records.size() &&
			   programs[i].records[states[i].index].isAmplitude()) {
			amplitude = (byte)programs[i].records[states[i].index].duration;
			for (uint stateIndex = 0; stateIndex < states.size(); ++stateIndex)
				states[stateIndex].attenuation = amplitude;
			addTimelineEvent(timeline, 0, programs[i].voice, kSoundAmplitude,
					0, amplitude);
			++states[i].index;
		}
		states[i].remaining = states[i].index < programs[i].records.size()
			? programs[i].records[states[i].index].duration : 0;
		states[i].attenuation = amplitude;
		states[i].flip = 0;
		states[i].active = states[i].index < programs[i].records.size();
		if (states[i].active) {
			const VoiceRecord &first = programs[i].records[states[i].index];
			addTimelineEvent(timeline, 0, programs[i].voice, kSoundVoiceOn, 0,
					mode == kSoundTandy ? amplitude : 0xFF);
			addTimelineEvent(timeline, 0, programs[i].voice, kSoundProgram,
					first.divisor);
		}
	}
	uint32 tick = 0;
	bool firstRun = true;
	for (;;) {
		bool any = false;
		for (uint index = 0; index < states.size(); ++index)
			any = any || states[index].active;
		if (!any)
			break;
		++tick;
		for (uint i = 0; i < states.size(); ++i) {
			State &state = states[i];
			if (!state.active)
				continue;
			if (firstRun) {
				const VoiceRecord &current = programs[i].records[state.index];
				addTimelineEvent(timeline, tick, programs[i].voice,
						kSoundReprogram,
						current.divisor);
			}
			if (state.remaining)
				--state.remaining;
			if (mode == kSoundTandy) {
				bool increment = true;
				if (programs[i].voice == 3) {
					state.flip = (byte)(state.flip + 1);
					increment = (state.flip & 0xFE) != 0;
				}
				if (increment && state.attenuation < 15) {
					++state.attenuation;
					addTimelineEvent(timeline, tick, programs[i].voice, kSoundAttenuation,
							0, state.attenuation);
				}
			}
			if (state.remaining)
				continue;
			++state.index;
			while (state.index < programs[i].records.size() &&
				   programs[i].records[state.index].isAmplitude()) {
				amplitude = (byte)programs[i].records[state.index].duration;
				for (uint stateIndex = 0; stateIndex < states.size(); ++stateIndex)
					states[stateIndex].attenuation = amplitude;
				addTimelineEvent(timeline, tick, programs[i].voice,
						kSoundAmplitude, 0, amplitude);
				++state.index;
			}
			if (state.index >= programs[i].records.size()) {
				state.active = false;
				addTimelineEvent(timeline, tick, programs[i].voice, kSoundVoiceOff,
						0, mode == kSoundTandy ? 15 : 0xFF);
				continue;
			}
			const VoiceRecord &next = programs[i].records[state.index];
			state.remaining = next.duration;
			state.attenuation = 15;
			state.flip = 0;
			if (next.rest) {
				addTimelineEvent(timeline, tick, programs[i].voice, kSoundRest,
						next.divisor, mode == kSoundTandy ? 15 : 0xFF);
			} else {
				state.attenuation = amplitude;
				firstRun = true;
				if (programs[i].voice == 1)
					addTimelineEvent(timeline, tick, programs[i].voice,
							kSoundVoiceOff, 0,
							mode == kSoundTandy ? 15 : 0xFF);
				addTimelineEvent(timeline, tick, programs[i].voice, kSoundVoiceOn,
						0, mode == kSoundTandy ? amplitude : 0xFF);
				addTimelineEvent(timeline, tick, programs[i].voice, kSoundProgram,
						next.divisor);
			}
		}
		firstRun = false;
	}
	timeline.durationTicks = tick;
	return true;
}

} // End of namespace Earthrise
