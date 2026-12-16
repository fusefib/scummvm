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

#include "vnm/dracula/movie.h"
#include "vnm/dracula/screen.h"
#include "audio/audiostream.h"
#include "audio/decoders/raw.h"

namespace VNM {

namespace Dracula {

Movie::Movie(Audio::Mixer &mixer) : _mixer(mixer), _audio(nullptr), _paused(false), _ended(true) {
}

Movie::~Movie() {
	close();
}

void Movie::stop() {
	if (_audio) {
		_mixer.stopHandle(_handle);
		delete _audio;
		_audio = nullptr;
	}
	_ended = true;
}

void Movie::close() {
	stop();
	_file.close();
}

bool Movie::open(const Common::String &name, const uint16 *placement, bool border, uint32 now) {
	close();
	if (name.empty() || !_file.open(Common::Path(name)) || !_reader.open(_file, _frame))
		return false;
	_x = placement[0];
	_y = placement[1];
	_doubled = placement[2] != 0;
	_border = border;
	// This value positions the progress thumb. Some movies have another
	// picture after it, so only the end of the main track ends playback.
	_file.seek(80);
	_lastFrame = _file.readUint32BE();
	return restart(now);
}

bool Movie::restart(uint32 now) {
	stop();
	_reader.rewind();
	_displayed = 0;
	_paused = _ended = false;
	_start = now;
	if (!readNext() || !_pending || !_audio)
		return false;
	_mixer.playStream(Audio::Mixer::kSpeechSoundType, &_handle, _audio, -1,
			Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
	return true;
}

bool Movie::readNext() {
	uint32 offset;
	const UMVReader::Result result = _reader.nextFrame(_file, _frame, offset, true);
	_pending = result == UMVReader::kFrame;
	if (!_pending)
		return result == UMVReader::kEnd;

	// Each DOS frame carries one interval of unsigned mono PCM.
	const uint size = _reader.rate() / _reader.fps();
	if (!offset || !_file.seek(offset))
		return false;
	byte *samples = (byte *)malloc(size);
	if (!samples || _file.read(samples, size) != size) {
		free(samples);
		return false;
	}
	if (!_audio)
		_audio = Audio::makeQueuingAudioStream(_reader.rate(), false);
	_audio->queueBuffer(samples, size, DisposeAfterUse::YES, Audio::FLAG_UNSIGNED);
	return true;
}

void Movie::pause(bool paused, uint32 now) {
	if (_paused == paused || _ended)
		return;
	_mixer.pauseHandle(_handle, paused);
	_paused = paused;
	if (paused)
		_pauseTime = now;
	else
		_start += now - _pauseTime;
}

bool Movie::update(Screen &screen, uint32 now) {
	if (_ended || _paused || (now - _start) * _reader.fps() < _displayed * 1000)
		return true;
	if (!_pending) {
		if (_mixer.isSoundHandleActive(_handle) && !_audio->endOfData())
			return true;
		stop();
		return true;
	}

	// Decode one picture ahead so the mixer always has the following
	// interval queued. The displayed picture stays on the game canvas.
	if (!screen.movieFrame(_frame, _x, _y, _doubled, _border && !_displayed))
		return false;
	++_displayed;
	return readNext();
}

} // End of namespace Dracula

} // End of namespace VNM
