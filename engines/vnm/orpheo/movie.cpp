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

#include "vnm/orpheo/movie.h"
#include "vnm/clock.h"
#include "vnm/sound.h"
#include "audio/audiostream.h"
#include "audio/decoders/raw.h"
#include "common/archive.h"
#include "common/macresman.h"
#include "common/substream.h"

namespace VNM {

namespace Orpheo {

Movie::Movie(Scene &scene, Sound &sound, Clock &clock)
	: _scene(scene), _sound(sound), _clock(clock), _audio(nullptr),
	_started(0), _frames(0), _x(0), _y(0), _enlarged(false), _mac(false),
	_holdTicks(0), _replaying(false), _animationMode(0), _frameTick(0), _frameSize(0) {
}

Movie::~Movie() {
	close();
}

void Movie::close() {
	if (_audio) {
		_audio->finish();
		_audio = nullptr;
		_sound.stop(3);
	}
	_file.reset();
	_frame.pixels.clear();
	_frame.coverage.clear();
	_backdrop.free();
	_lastSprite = Common::Rect();
	_animationMode = 0;
}

bool Movie::openAnimation(Common::SeekableReadStream *stream, int16 x, int16 y) {
	close();
	_file.reset(stream);
	uint16 flags;
	if (!_file || !_scene.readGraphicHeader(*_file, _frame, flags) || !(flags & 4) ||
			_file->size() - _file->pos() < 18)
		return false;
	_animationMode = _file->readUint16BE();
	if (_animationMode != 1 && _animationMode != 3)
		return false;
	_file->skip(12); // Canvas dimensions and the union of the sprite bounds.
	_frameSize = _file->readUint32BE();
	_frameTick = _clock.ticks() + 1;
	_scene.stagePalette(_frame, true);
	_x = x;
	_y = y;
	_frames = 0;
	_enlarged = false;
	return true;
}

bool Movie::updateAnimation() {
	if (!_frameSize) {
		close();
		return true;
	}
	if (int32(_clock.ticks() - _frameTick) < 0)
		return true;
	if (_file->size() - _file->pos() < int64(_frameSize) + 14)
		return false;
	_frameTick += _file->readUint16BE();
	const int16 x = _file->readSint16BE();
	const int16 y = _file->readSint16BE();
	const uint16 width = _file->readUint16BE();
	const uint16 height = _file->readUint16BE();
	Common::SeekableSubReadStream raster(_file.get(), _file->pos(), _file->pos() + _frameSize);
	if (!_scene.readRaster(raster, _frame, true) || _frame.width != width || _frame.height != height)
		return false;
	_scene.drawOrpheoSprite(_frame, _x + x, _y + y, _animationMode == 3 ? &_backdrop : nullptr, _lastSprite);
	++_frames;
	_frameSize = _file->readUint32BE();
	return !_file->err();
}

bool Movie::open(const Common::Path &path, int16 x, int16 y, bool enlarged, bool mac) {
	close();
	_file.reset(mac ? Common::MacResManager::openFileOrDataFork(path) : SearchMan.createReadStreamForMember(path));
	if (!_file || !_umv.open(*_file, _frame))
		return false;
	_frames = 0;
	_started = _clock.animationTime();
	_x = x;
	_y = y;
	_enlarged = enlarged;
	_mac = mac;
	_replay = _exit = Common::Rect();
	_replaying = false;
	return true;
}

void Movie::setControls(const Common::Rect &replay, const Common::Rect &exit, uint32 holdTicks) {
	_replay = replay;
	_exit = exit;
	_holdTicks = holdTicks;
}

void Movie::click(const Common::Point &point) {
	if (isAnimation())
		return;
	if (_replay.contains(point)) {
		if (_audio) {
			_sound.stop(3);
			_audio = nullptr;
		}
		_umv.rewind();
		_frames = 0;
		_started = _clock.animationTime();
		_replaying = true;
	} else if (_exit.contains(point)) {
		_umv.finish();
		_frames = 0;
		_replaying = false;
	}
}

bool Movie::queueSound(uint32 offset) {
	if (!offset)
		return true;
	const uint bytes = _umv.rate() / _umv.fps();
	if (!_file->seek(offset))
		return false;
	byte *pcm = (byte *)malloc(bytes);
	if (!pcm || _file->read(pcm, bytes) != bytes) {
		free(pcm);
		return false;
	}
	if (!_audio) {
		_sound.stop(3);
		_audio = Audio::makeQueuingAudioStream(_umv.rate(), false);
		_sound.start(_audio, 3);
		// The mixer disposes of a stream it cannot assign a channel.
		if (!_sound.isActive(3)) {
			_audio = nullptr;
			free(pcm);
			return true;
		}
	}
	_audio->queueBuffer(pcm, bytes, DisposeAfterUse::YES, _mac ? Audio::FLAG_UNSIGNED : 0);
	return true;
}

bool Movie::update() {
	if (isAnimation())
		return updateAnimation();
	if (!_file || uint64(_clock.animationTime() - _started) * _umv.fps() < uint64(_frames) * 1000)
		return true;
	uint32 audio;
	const UMVReader::Result result = _umv.nextFrame(*_file, _frame, audio, false);
	if (result == UMVReader::kError)
		return false;
	if (result == UMVReader::kFrame) {
		if (!queueSound(audio))
			return false;
		_scene.drawOrpheoFrame(_frame, _x, _y, _enlarged);
		++_frames;
		return true;
	}
	if (_replaying && (!_holdTicks || uint64(_clock.animationTime() - _started) * _umv.fps() <
			uint64(_frames) * 1000 + uint64(_holdTicks) * 1000 * _umv.fps() / 60))
		return true;
	if (_enlarged && _scene.paintArea(_x, _y, 2 * _frame.width, 2 * _frame.height, 255))
		_scene.present();
	close();
	return true;
}

} // End of namespace Orpheo

} // End of namespace VNM
