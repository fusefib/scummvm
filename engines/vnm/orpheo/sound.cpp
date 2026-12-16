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

#include "vnm/orpheo/sound.h"
#include "vnm/clock.h"
#include "vnm/orpheo/resource.h"
#include "vnm/sound.h"
#include "audio/audiostream.h"
#include "audio/mididrv.h"
#include "audio/midiparser.h"
#include "common/archive.h"
#include "common/macresman.h"
#include "common/memstream.h"
#include "common/substream.h"

namespace VNM {

namespace Orpheo {

// A SampleCell instrument maps key ranges to the loose AIFFs named in
// FILP. DOS loads the upper key, file index and root key from each split.
static bool loadSampleCell(const Common::Path &path, Common::Array<SampleZone> &zones) {
	Common::ScopedPtr<Common::SeekableReadStream> file(SearchMan.createReadStreamForMember(path));
	if (!file || file->size() < 12 || file->readUint32BE() != MKTAG('F', 'O', 'R', 'M'))
		return false;
	const int64 end = 8 + int64(file->readUint32BE());
	if (end > file->size() || file->readUint32BE() != MKTAG('S', 'C', 'i', 'n'))
		return false;
	Common::Array<Common::Path> files;
	int64 splits = 0;
	uint32 splitSize = 0;
	while (file->pos() + 8 <= end) {
		const uint32 tag = file->readUint32BE();
		const uint32 size = file->readUint32BE();
		const int64 start = file->pos();
		if (size > end - start)
			return false;
		if (tag == MKTAG('F', 'I', 'L', 'P')) {
			const uint32 count = file->readUint32BE();
			const uint32 stride = file->readUint32BE();
			if (size < 8 || stride < 33 || count > (size - 8) / stride)
				return false;
			for (uint32 i = 0; i < count; ++i) {
				file->seek(start + 8 + i * stride + 32);
				const byte length = file->readByte();
				if (!length || length > stride - 33)
					return false;
				files.push_back(path.getParent().join(file->readString(0, length)));
			}
		} else if (tag == MKTAG('K', 'e', 'y', 'P')) {
			splits = start;
			splitSize = size;
		}
		file->seek(start + size + (size & 1));
	}
	if (splitSize < 6 || !file->seek(splits))
		return false;
	const uint16 count = file->readUint16BE();
	if (!count || count > (splitSize - 6) / 24)
		return false;
	zones.clear();
	for (uint i = 0; i < count; ++i) {
		file->seek(splits + 6 + i * 24);
		const uint high = file->readUint16BE();
		file->skip(6);
		const uint index = file->readUint16BE();
		file->skip(12);
		const uint root = file->readUint16BE();
		if (index >= files.size() || high > 127 || root > 127 || (i && high <= zones.back().lastNote))
			return false;
		SampleZone zone;
		zone.lastNote = high;
		zone.baseNote = root;
		zone.path = files[index];
		zones.push_back(zone);
	}
	return !file->err();
}

class Song : public MidiDriver_BASE {
public:
	Song(Sound &sound, Audio::Mixer &mixer, MidiDriver *midi, const Instrument *instruments)
		: _sound(sound), _mixer(mixer), _midi(midi), _instruments(instruments), _volume(0), _midiVolume(0) {
		for (uint i = 0; i < ARRAYSIZE(_voices); ++i) {
			_voices[i].volume = _voices[i].velocity = 127;
			_voices[i].note = -1;
			_voices[i].midi = nullptr;
		}
	}
	~Song() {
		_parser.reset();
		for (uint i = 0; i < ARRAYSIZE(_voices); ++i) {
			_mixer.stopHandle(_voices[i].handle);
			if (_voices[i].midi) {
				_voices[i].midi->sustain(false);
				_voices[i].midi->allNotesOff();
				_voices[i].midi->release();
			}
		}
	}
	bool open(const Common::Path &path, bool loop) {
		Common::ScopedPtr<Common::SeekableReadStream> file(SearchMan.createReadStreamForMember(path));
		if (!file || file->size() < 14 || file->size() > 0xffffffffU)
			return false;
		_data.resize(file->size());
		if (file->read(_data.data(), _data.size()) != _data.size())
			return false;
		_parser.reset(MidiParser::createParser_SMF());
		_parser->setMidiDriver(this);
		_parser->setTimerRate(10000);
		_parser->property(MidiParser::mpAutoLoop, loop);
		return _parser->loadMusic(_data.data(), _data.size());
	}
	void pause(bool paused) {
		for (uint i = 0; i < ARRAYSIZE(_voices); ++i) {
			_mixer.pauseHandle(_voices[i].handle, paused);
			if (_voices[i].midi)
				_voices[i].midi->volume(paused ? 0 : _voices[i].volume * _midiVolume / 127);
		}
	}
	bool tick(uint volume) {
		const uint master = _mixer.isSoundTypeMuted(Audio::Mixer::kMusicSoundType) ? 0 :
				_mixer.getVolumeForSoundType(Audio::Mixer::kMusicSoundType);
		const uint midiVolume = volume * master / Audio::Mixer::kMaxMixerVolume;
		if (_volume != volume || _midiVolume != midiVolume) {
			_volume = volume;
			_midiVolume = midiVolume;
			for (uint i = 0; i < ARRAYSIZE(_voices); ++i)
				setVolume(i);
		}
		_parser->onTimer();
		return _parser->isPlaying();
	}
	void send(uint32 message) override {
		const uint channel = message & 15;
		const byte command = message & 0xf0;
		const byte key = (message >> 8) & 127;
		const byte value = (message >> 16) & 127;
		Voice &voice = _voices[channel];
		if (command == MIDI_COMMAND_CONTROL_CHANGE && key == MIDI_CONTROLLER_VOLUME) {
			voice.volume = value;
			setVolume(channel);
			return;
		}
		// DOS bank command 2 routes device 1 to the synthesizer and
		// device 2 to the AIFF sampler. The interior score uses both.
		if (_instruments[channel].device == 1) {
			if (!voice.midi) {
				if (!_midi || command == MIDI_COMMAND_NOTE_OFF ||
						(command == MIDI_COMMAND_CONTROL_CHANGE &&
						 (key == MIDI_CONTROLLER_ALL_NOTES_OFF ||
						  (key == MIDI_CONTROLLER_SUSTAIN && !value))))
					return;
				voice.midi = channel == 9 ? _midi->getPercussionChannel() : _midi->allocateChannel();
				setVolume(channel);
			}
			if (voice.midi)
				voice.midi->send(message);
			return;
		}
		if (_instruments[channel].device != 2)
			return;
		switch (command) {
		case MIDI_COMMAND_CONTROL_CHANGE:
			if (key == MIDI_CONTROLLER_ALL_NOTES_OFF)
				_mixer.stopHandle(voice.handle);
			break;
		case MIDI_COMMAND_NOTE_ON:
			if (value) {
				const Common::Array<SampleZone> &zones = _instruments[channel].zones;
				uint i = 0;
				while (i < zones.size() && key > zones[i].lastNote)
					++i;
				if (i == zones.size())
					break;
				Audio::AudioStream *sample = _sound.loadStream(SearchMan.createReadStreamForMember(zones[i].path));
				if (!sample)
					break;
				_mixer.stopHandle(voice.handle);
				voice.note = key;
				voice.velocity = value;
				const uint rate = uint(sample->getRate() * pow(2.0, (int(key) - zones[i].baseNote) / 12.0) + 0.5);
				_mixer.playStream(Audio::Mixer::kMusicSoundType, &voice.handle, sample);
				_mixer.setChannelRate(voice.handle, rate);
				setVolume(channel);
				break;
			}
			// A note-on with zero velocity releases the same note.
			// fall through
		case MIDI_COMMAND_NOTE_OFF:
			if (voice.note == key && !_instruments[channel].oneShot) {
				_mixer.stopHandle(voice.handle);
				voice.note = -1;
			}
			break;
		}
	}

private:
	struct Voice {
		Audio::SoundHandle handle;
		MidiChannel *midi;
		uint volume, velocity;
		int note;
	};
	Sound &_sound;
	Audio::Mixer &_mixer;
	MidiDriver *_midi;
	const Instrument *_instruments;
	Common::Array<byte> _data;
	Common::ScopedPtr<MidiParser> _parser;
	Voice _voices[16];
	uint _volume, _midiVolume;

	void setVolume(uint channel) {
		const Voice &v = _voices[channel];
		if (v.midi)
			v.midi->volume(v.volume * _midiVolume / 127);
		else
			_mixer.setChannelVolume(v.handle, v.volume * v.velocity * _volume * 255 / (127 * 127 * 127));
	}
};

uint SoundEvents::Level::at(uint32 now) const {
	if (int32(now - start) < 0)
		return from;
	const uint32 elapsed = now - start;
	if (elapsed >= duration)
		return to;
	return from + (int(to) - int(from)) * int(elapsed) / int(duration);
}

void SoundEvents::Level::set(uint volume, uint seconds, uint32 now) {
	from = at(now);
	to = MIN(volume, 127U);
	duration = seconds * 1000;
	start = now;
}

SoundEvents::Level SoundEvents::Level::forCheckpoint(uint32 now) const {
	Level saved;
	saved.from = at(now);
	saved.to = to;
	// Cue 9999 encodes the remaining fade in whole seconds. The slope
	// used by the native mixer is a 12-bit fraction per 120 Hz tick.
	const uint ticks = duration * 120 / 1000;
	if (saved.from != to && ticks) {
		const uint slope = ABS(int(to) - int(from)) * 4096U / (127 * ticks);
		if (slope)
			saved.duration = byte(ABS(int(to) - int(saved.from)) * 4096U / (127 * 120 * slope)) * 1000U;
	}
	return saved;
}

struct SoundState {
	Common::HashMap<uint16, bool> enabled;
	Common::Array<byte> recovery;
};

SoundEvents::SoundEvents(Sound &sound, Audio::Mixer &mixer, Clock &clock, bool mac)
	: _sound(sound), _mixer(mixer), _clock(clock), _mac(mac), _musicVolume(100), _nextSong(0), _segueIndex(-1), _playlistSong(-1),
	_loopPlaylist(false), _lastTick(clock.animationTime()), _paused(false), _pauseStart(0), _pauseTime(0) {
	setMasterVolume(_mac ? 90 : 80);
	_playlistLevel.set(127, 0, _lastTick);
}

void SoundEvents::setMasterVolume(uint percent) {
	// Both mixers start at 90%. DOS exposes only the top half of the
	// mixer range on the panel, in two-percent steps.
	_masterVolume = _mac ? percent : 50 + percent / 2;
	_sound.setOrpheoVolumes(_masterVolume, _mac ? _musicVolume : 100);
}

void SoundEvents::setMusicVolume(uint percent) {
	_musicVolume = percent;
	if (_mac)
		_sound.setOrpheoVolumes(_masterVolume, _musicVolume);
}

SoundEvents::~SoundEvents() {
	reset();
	if (_midi)
		_midi->close();
}

void SoundEvents::reset() {
	for (uint i = 0; i < ARRAYSIZE(_effects); ++i) {
		_mixer.stopHandle(_effects[i].handle);
		_effects[i].path.clear();
	}
	for (uint i = 0; i < ARRAYSIZE(_sequences); ++i) {
		delete _sequences[i].song;
		_sequences[i].song = nullptr;
		_sequences[i].path.clear();
	}
	for (uint i = 0; i < ARRAYSIZE(_instruments); ++i)
		_instruments[i] = Instrument();
	clearPlaylist();
}

void SoundEvents::clearPlaylist() {
	_playlist.clear();
	_nextSong = 0;
	_segueIndex = -1;
	_playlistSong = -1;
	_loopPlaylist = false;
	_playlistLevel.set(127, 0, soundTime());
}

bool SoundEvents::startPlaylistSong(uint index) {
	if (_playlistSong >= 0) {
		delete _sequences[_playlistSong].song;
		_sequences[_playlistSong].song = nullptr;
	}
	_playlistSong = -1;
	if (!startSong(_playlist[index]))
		return false;
	_playlistSong = _playlist[index];
	_nextSong = index + 1;
	return true;
}

bool SoundEvents::startSong(uint slot) {
	Sequence &sequence = _sequences[slot];
	delete sequence.song;
	if (!_mac && !_midi) {
		_midi.reset(MidiDriver::createMidi(MidiDriver::detectDevice(MDT_ADLIB | MDT_MIDI)));
		if (_midi && _midi->open() != 0)
			_midi.reset();
	}
	sequence.song = new Song(_sound, _mixer, _midi.get(), _instruments);
	if (sequence.song->open(sequence.path, sequence.loop))
		return true;
	delete sequence.song;
	sequence.song = nullptr;
	return false;
}

bool SoundEvents::startEffect(uint slot) {
	Effect &effect = _effects[slot];
	Common::SeekableReadStream *file = _mac ? Common::MacResManager::openFileOrDataFork(effect.path)
			: SearchMan.createReadStreamForMember(effect.path);
	Audio::AudioStream *sample = _sound.loadStream(file);
	if (!sample)
		return false;
	_mixer.stopHandle(effect.handle);
	_mixer.playStream(Audio::Mixer::kSFXSoundType, &effect.handle, sample, -1, musicLevel(effect.level.at(soundTime()) * 255 / 127));
	return true;
}

uint32 SoundEvents::soundTime() const {
	return (_paused ? _pauseStart : _clock.animationTime()) - _pauseTime;
}

void SoundEvents::pause(bool paused) {
	if (paused == _paused)
		return;
	_paused = paused;
	if (paused)
		_pauseStart = _clock.animationTime();
	else
		_pauseTime += _clock.animationTime() - _pauseStart;
	for (uint i = 0; i < ARRAYSIZE(_effects); ++i)
		_mixer.pauseHandle(_effects[i].handle, paused);
	for (uint i = 0; i < ARRAYSIZE(_sequences); ++i) {
		if (_sequences[i].song)
			_sequences[i].song->pause(paused);
	}
}

void SoundEvents::update() {
	const uint32 now = soundTime();
	if (now - _lastTick < 10)
		return;
	while (now - _lastTick >= 10) {
		_lastTick += 10;
		for (uint i = 0; i < ARRAYSIZE(_sequences); ++i) {
			Sequence &seq = _sequences[i];
			uint level = seq.level.at(_lastTick);
			if (int(i) == _playlistSong)
				level = level * _playlistLevel.at(_lastTick) / 127;
			if (seq.song && !seq.song->tick(musicLevel(level))) {
				delete seq.song;
				seq.song = nullptr;
			}
		}
		if (_playlistSong >= 0 && !_sequences[_playlistSong].song) {
			_playlistSong = -1;
			if (_segueIndex >= 0) {
				_nextSong = _segueIndex;
				_segueIndex = -1;
			}
			if (_nextSong == _playlist.size() && _loopPlaylist)
				_nextSong = 0;
			if (_nextSong < _playlist.size())
				startPlaylistSong(_nextSong);
		}
	}
	for (uint i = 0; i < ARRAYSIZE(_effects); ++i) {
		if (_mixer.isSoundHandleActive(_effects[i].handle))
			_mixer.setChannelVolume(_effects[i].handle, musicLevel(_effects[i].level.at(now) * 255 / 127));
	}
}

Common::Path SoundEvents::readPath(Common::SeekableReadStream &code) const {
	Common::String name = code.readString();
	name.replace(_mac ? ':' : '\\', '/');
	Common::Path path(name, '/');
	return _mac ? Common::Path("music").join(path) : path;
}

static void alignCommand(Common::SeekableWriteStream &out) {
	if (out.pos() & 1)
		out.writeByte(0);
}

static void writeSlotCommand(Common::SeekableWriteStream &out, uint16 op, byte slot) {
	out.writeUint16LE(op);
	out.writeByte(slot);
	alignCommand(out);
}

static void writeFade(Common::SeekableWriteStream &out, uint16 op, byte slot, uint level, uint duration) {
	if (!duration)
		return;
	out.writeUint16LE(op);
	if (op != 22)
		out.writeByte(slot);
	out.writeByte(level);
	out.writeByte(duration / 1000);
	alignCommand(out);
}

static void writeSoundPath(Common::WriteStream &out, const Common::Path &path, bool mac) {
	const Common::String name = mac ? path.relativeTo("music").toString(':') : path.toString('\\');
	out.write(name.c_str(), name.size() + 1);
}

bool SoundEvents::play(uint16 event) {
	if (!playCue(event))
		return false;

	// Both sound managers regenerate cue 9999 after each ordinary cue.
	// Disk saves and the ending-panel checkpoints use this same program.
	SoundState *state = new SoundState();
	_checkpoint.reset(state);
	state->enabled = _enabled;
	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
	out.writeUint16LE(0); // Reset the previous score.
	if (!_mac) {
		for (uint op = 1; op <= 2; ++op) {
			out.writeUint16LE(op);
			out.writeByte(ARRAYSIZE(_instruments));
			for (uint i = 0; i < ARRAYSIZE(_instruments); ++i)
				out.writeByte(op == 1 ? _instruments[i].oneShot : _instruments[i].device);
			alignCommand(out);
		}
		for (uint i = 0; i < ARRAYSIZE(_instruments); ++i) {
			const Instrument &instrument = _instruments[i];
			if (!instrument.source.empty()) {
				out.writeUint16LE(instrument.sampleCell ? 4 : 3);
				out.writeByte(i + 1);
				writeSoundPath(out, instrument.source, false);
				alignCommand(out);
			}
		}
	}
	const uint32 now = soundTime();
	for (uint i = 0; i < ARRAYSIZE(_effects); ++i) {
		const Effect &effect = _effects[i];
		if (effect.path.empty())
			continue;
		const Level level = effect.level.forCheckpoint(now);
		out.writeUint16LE(25);
		out.writeByte(i);
		writeSoundPath(out, effect.path, _mac);
		out.writeByte(level.duration ? level.from : level.to);
		alignCommand(out);
		if (_mixer.isSoundHandleActive(effect.handle)) {
			writeSlotCommand(out, 27, i);
			writeFade(out, 29, i, level.to, level.duration);
		}
	}
	for (uint i = 0; i < ARRAYSIZE(_sequences); ++i) {
		const Sequence &seq = _sequences[i];
		if (seq.path.empty())
			continue;
		const Level level = seq.level.forCheckpoint(now);
		out.writeUint16LE(6);
		out.writeByte(i);
		writeSoundPath(out, seq.path, false);
		out.writeByte(level.duration ? level.from : level.to);
		out.writeByte(seq.loop);
		alignCommand(out);
		if (seq.song && int(i) != _playlistSong)
			writeSlotCommand(out, 8, i);
		writeFade(out, 12, i, level.to, level.duration);
	}
	if (!_playlist.empty()) {
		for (uint i = 0; i < _playlist.size(); ++i)
			writeSlotCommand(out, 14, _playlist[i]);
		const Level level = _playlistLevel.forCheckpoint(now);
		writeSlotCommand(out, 23, level.duration ? level.from : level.to);
		if (_loopPlaylist)
			out.writeUint16LE(20);
		if (_playlistSong >= 0) {
			writeSlotCommand(out, 19, _playlistSong);
			writeFade(out, 22, 0, level.to, level.duration);
			if (_segueIndex >= 0)
				writeSlotCommand(out, 17, _playlist[_segueIndex]);
		}
	}
	out.writeUint16LE(40);
	state->recovery.assign(out.getData(), out.getData() + out.size());
	return true;
}

bool SoundEvents::restoreCheckpoint(const Common::SharedPtr<const SoundState> &saved) {
	// The first packet predates the sound bank. Both players run the
	// recovery cue from the current bank if the packet has none.
	if (saved)
		_checkpoint = saved;
	if (!_checkpoint)
		return true;
	const SoundState &state = *_checkpoint;
	_enabled = state.enabled;
	const bool panel = _paused;
	if (panel) {
		_enabled[4] = true;
		playCue(4);
	}
	Common::MemoryReadStream code(state.recovery.data(), state.recovery.size());
	if (readEvent(code) != kEventEnd)
		return false;
	if (panel) {
		SoundState *resumed = new SoundState(state);
		resumed->enabled = _enabled;
		_checkpoint.reset(resumed);
	}
	return true;
}

bool SoundEvents::openBank() {
	if (!_bank) {
		_bank.reset(_mac ? Common::MacResManager::openFileOrDataFork(Common::Path("music/music.bin"))
				: SearchMan.createReadStreamForMember("MUSIC.BIN"));
	}
	return _bank && _bank->seek(0) && _bank->readUint32BE() == MKTAG('S', 'B', 'I', 'N');
}

bool SoundEvents::playCue(uint16 event) {
	if (!openBank())
		return false;
	bool playing = false;
	while (_bank->pos() + 8 <= _bank->size()) {
		if (_bank->readUint16LE() != 0x27)
			return false;
		const uint16 id = _bank->readUint16LE();
		const int64 start = _bank->pos();
		const uint32 size = _bank->readUint32LE();
		const int64 end = size ? start + size : _bank->size();
		if (end < start + 6 || end > _bank->size() || end > UINT32_MAX || _bank->err() || _bank->eos())
			return false;
		if (id == event || playing) {
			Common::SeekableSubReadStream code(_bank.get(), start + 4, end);
			const bool enabled = code.readByte() != 0;
			code.readByte(); // Alignment before the first command.
			if (code.err() || code.eos())
				return false;
			if (!(_enabled.contains(id) ? _enabled[id] : enabled))
				return true;
			// The link locates the next header. Only command 0x28 ends
			// playback. The studio cue (601) runs straight into 604.
			const EventResult result = readEvent(code);
			if (result != kNextHeader)
				return result == kEventEnd;
			playing = true;
		} else if (!size) {
			// The Mac maintenance stairs request cue 1502, absent from
			// the bank. Ordinary cues still save the sound state. Cues
			// 3 and 4 and the alternate bank (10000+) return their status.
			return event != 3 && event != 4 && event < 10000;
		}
		if (!_bank->seek(end))
			return false;
	}
	return false;
}

// Native saves contain the retail bank with its current enable bytes and
// one extra cue. The last retail header links to the recovery commands.
bool SoundEvents::writeSavedBank(Common::WriteStream &out, const Common::SharedPtr<const SoundState> &state) {
	if (!state)
		return true;
	if (!openBank() || _bank->size() > UINT32_MAX)
		return false;
	Common::Array<byte> bank;
	bank.resize(_bank->size());
	if (!_bank->seek(0) || _bank->read(bank.data(), bank.size()) != bank.size())
		return false;
	uint32 pos = 4;
	while (pos <= bank.size() && bank.size() - pos >= 10) {
		byte *header = bank.data() + pos;
		if (READ_LE_UINT16(header) != 39)
			return false;
		const uint16 id = READ_LE_UINT16(header + 2);
		const uint32 size = READ_LE_UINT32(header + 4);
		if (state->enabled.contains(id))
			header[8] = state->enabled[id];
		if (!size) {
			WRITE_LE_UINT32(header + 4, bank.size() - pos - 4);
			out.write(bank.data(), bank.size());
			out.writeUint16LE(39);
			out.writeUint16LE(9999);
			out.writeUint32LE(0);
			out.writeUint16LE(1);
			out.write(state->recovery.data(), state->recovery.size());
			return !out.err();
		}
		if (size < 6 || size > bank.size() - pos - 4)
			return false;
		pos += 4 + size;
	}
	return false;
}

bool SoundEvents::readSavedBank(Common::SeekableReadStream &packed, uint32 size, Common::SharedPtr<const SoundState> &state) {
	// Both native sound managers reserve 1000 bytes after MUSIC.BIN
	// for the generated cue. Check the allocation against this disc.
	if (!openBank() || size < _bank->size() || size > _bank->size() + 1000)
		return false;
	Common::Array<byte> bank;
	bank.resize(size);
	if (!unpackBlock(packed, bank.data(), size) || READ_BE_UINT32(bank.data()) != MKTAG('S', 'B', 'I', 'N'))
		return false;
	const byte *data = bank.data();
	Common::ScopedPtr<SoundState> saved(new SoundState);
	uint32 pos = 4;
	while (size - pos >= 10) {
		const byte *header = data + pos;
		if (READ_LE_UINT16(header) != 39)
			return false;
		const uint16 id = READ_LE_UINT16(header + 2);
		const uint32 link = READ_LE_UINT32(header + 4);
		if (id == 9999) {
			if (link || size - pos < 14 || READ_LE_UINT16(header + 10) != 0 ||
					READ_LE_UINT16(data + size - 2) != 40)
				return false;
			saved->recovery.assign(header + 10, data + size);
			state.reset(saved.release());
			return true;
		}
		saved->enabled[id] = header[8] != 0;
		if (link < 6 || link > size - pos - 4)
			return false;
		pos += 4 + link;
	}
	return false;
}

SoundEvents::EventResult SoundEvents::readEvent(Common::SeekableReadStream &code) {
	const uint32 now = soundTime();
	while (code.pos() + 2 <= code.size()) {
		const uint op = code.readUint16LE();
		if (code.eos() || code.err())
			return kEventError;
		switch (op) {
		case 0:
			reset();
			break;
		case 1:
		case 2: {
			const uint count = code.readByte();
			if (count > ARRAYSIZE(_instruments) || count > code.size() - code.pos())
				return kEventError;
			for (uint i = 0; i < count; ++i) {
				if (op == 1)
					_instruments[i].oneShot = code.readByte() != 0;
				else
					_instruments[i].device = code.readByte();
			}
			break;
		}
		case 3:
		case 4:
		case 5: {
			const uint slot = code.readByte();
			if (!slot || slot > ARRAYSIZE(_instruments))
				return kEventError;
			Common::Array<SampleZone> &zones = _instruments[slot - 1].zones;
			zones.clear();
			Instrument &instrument = _instruments[slot - 1];
			instrument.source = op == 5 ? Common::Path() : readPath(code);
			instrument.sampleCell = op == 4;
			if (op == 3) {
				SampleZone zone;
				zone.lastNote = 127;
				zone.baseNote = 60;
				zone.path = instrument.source;
				zones.push_back(zone);
			} else if (op == 4 && !loadSampleCell(instrument.source, zones)) {
				return kEventError;
			}
			break;
		}
		case 6:
		case 7:
		case 8:
		case 9:
		case 12:
		case 14: {
			const uint slot = code.readByte();
			if (slot >= ARRAYSIZE(_sequences))
				return kEventError;
			Sequence &seq = _sequences[slot];
			if (op == 6) {
				seq.path = readPath(code);
				seq.level.set(code.readByte(), 0, now);
				seq.loop = code.readByte() != 0;
			} else if (op == 7 || op == 9) {
				delete seq.song;
				seq.song = nullptr;
				if (op == 7)
					seq.path.clear();
			} else if (op == 8) {
				if (!startSong(slot))
					return kEventError;
			} else if (op == 12) {
				const uint level = code.readByte();
				seq.level.set(level, code.readByte(), now);
			} else {
				_playlist.push_back(slot);
			}
			break;
		}
		case 15:
			if (_playlistSong < 0 && !_playlist.empty() && !startPlaylistSong(0))
				return kEventError;
			break;
		case 20:
			_loopPlaylist = true;
			break;
		case 16:
		case 24:
			_segueIndex = -1;
			if (_playlistSong >= 0) {
				delete _sequences[_playlistSong].song;
				_sequences[_playlistSong].song = nullptr;
				_playlistSong = -1;
			}
			if (op == 24)
				clearPlaylist();
			break;
		case 17:
		case 19: {
			const byte slot = code.readByte();
			if (_mac || slot >= ARRAYSIZE(_sequences) || _sequences[slot].path.empty())
				break;
			// The lobby queues a segue (17). Leaving the orchestra pit
			// immediately restarts the score at the first matching entry (19).
			for (uint i = 0; i < _playlist.size(); ++i) {
				if (_playlist[i] == slot) {
					if (op == 19) {
						if (!startPlaylistSong(i))
							return kEventError;
					} else if (_playlistSong >= 0 && i) {
						_segueIndex = i;
					}
					break;
				}
			}
			break;
		}
		case 22: {
			// The stage door fades the playlist independently of the
			// wind and traffic sequences, then releases all three.
			const uint level = code.readByte();
			const uint seconds = code.readByte();
			if (_playlistSong >= 0 && seconds)
				_playlistLevel.set(level, seconds, now);
			break;
		}
		case 23:
			_playlistLevel.set(code.readByte(), 0, now);
			break;
		case 25:
		case 26:
		case 27:
		case 28:
		case 29: {
			const uint slot = code.readByte();
			if (slot >= ARRAYSIZE(_effects))
				return kEventError;
			Effect &effect = _effects[slot];
			if (op == 25) {
				effect.path = readPath(code);
				effect.level.set(code.readByte(), 0, now);
			} else if (op == 29) {
				const uint level = code.readByte();
				effect.level.set(level, code.readByte(), now);
			} else if (op == 27) {
				// Advancing a story panel can unload the effect before its play cue.
				if (!effect.path.empty() && !startEffect(slot))
					return kEventError;
			} else {
				_mixer.stopHandle(effect.handle);
				if (op == 26)
					effect.path.clear();
			}
			break;
		}
		case 40:
			return kEventEnd;
		case 31:
		case 32:
			pause(op == 31);
			break;
		case 41:
		case 42:
			// The native bank changes the enable byte of the named cue.
			_enabled[code.readUint16LE()] = op == 42;
			break;
		default:
			return kEventError;
		}
		if (code.pos() & 1)
			code.readByte();
		if (code.eos() || code.err())
			return kEventError;
	}
	return code.pos() == code.size() ? kNextHeader : kEventError;
}

} // End of namespace Orpheo

} // End of namespace VNM
