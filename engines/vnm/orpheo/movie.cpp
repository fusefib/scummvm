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
	: _scene(scene), _sound(sound), _clock(clock), _audio(nullptr), _group(0), _groupEnd(0),
	_next(0), _end(0), _fps(0), _rate(0), _started(0), _frames(0), _x(0), _y(0), _enlarged(false), _mac(false),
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
	if (!_file || _file->size() < 116 || _file->size() > 0xffffffffU)
		return false;
	_file->seek(8);
	if (_file->readUint32BE() != 2)
		return false;
	_file->seek(72);
	if (_file->readUint32BE() != 1)
		return false;
	_file->seek(84);
	const uint32 width = _file->readUint32BE();
	const uint32 height = _file->readUint32BE();
	_fps = _file->readUint32BE();
	_rate = _file->readUint32BE();
	if (!width || width > 640 || !height || height > 480 || !_fps || _fps > 60 || _rate > 48000)
		return false;
	_file->seek(108);
	_end = _file->readUint32BE();
	if (!_end)
		_end = _file->size();
	if (_end < 116 || _end > _file->size())
		return false;
	_frame.width = width;
	_frame.height = height;
	_frame.pixels.resize(width * height);
	_frame.coverage.resize(width * height);
	memset(_frame.palette, 0, sizeof(_frame.palette));
	memset(_frame.paletteWrites, 0, sizeof(_frame.paletteWrites));
	_frame.hasPalette = false;
	_group = _next = _frames = 0;
	_groupEnd = _end;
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
		_next = _group = _frames = 0;
		_groupEnd = _end;
		_started = _clock.animationTime();
		_replaying = true;
	} else if (_exit.contains(point)) {
		_next = _end;
		_frames = 0;
		_replaying = false;
	}
}

bool Movie::palette(Common::SeekableReadStream &chunk) {
	const uint32 first = chunk.readUint32BE();
	const uint32 count = chunk.readUint32BE();
	if (chunk.eos() || first > 256 || count > 256 - first)
		return false;
	if (count) {
		if (chunk.read(_frame.palette + 3 * first, 3 * count) != 3 * count)
			return false;
		for (uint i = first; i < first + count; ++i)
			_frame.paletteWrites[i] = true;
		_frame.hasPalette = true;
	}
	return true;
}

bool Movie::decode(Common::SeekableReadStream &chunk, uint32 kind) {
	const uint size = _frame.pixels.size();
	if (kind != 4) {
		const uint32 paletteOffset = kind == 32 ? chunk.readUint32BE() : 0;
		if (chunk.read(_frame.pixels.data(), size) != size)
			return false;
		memset(_frame.coverage.data(), 1, size);
		// Offsets in a key frame include the twelve-byte packet header.
		return kind != 32 || (paletteOffset >= 24 + size && chunk.seek(paletteOffset - 12) && palette(chunk));
	}
	// A zero bit leaves the destination untouched, even in frame zero.
	// Five is escaped because it also introduces a run of skipped blocks.
	memset(_frame.coverage.data(), 0, size);
	uint pos = 0;
	while (pos < size) {
		const byte mask = chunk.readByte();
		if (mask == 5 && chunk.readByte()) {
			const uint skip = chunk.readUint16BE() * 8;
			if (!skip || skip > size - pos || chunk.eos())
				return false;
			pos += skip;
		} else {
			for (uint bit = 0x80; bit && pos < size; bit >>= 1, ++pos) {
				if (mask & bit) {
					_frame.pixels[pos] = chunk.readByte();
					_frame.coverage[pos] = 1;
				}
			}
			if (chunk.eos())
				return false;
		}
	}
	return true;
}

bool Movie::queueSound(uint32 offset) {
	if (!offset)
		return true;
	const uint bytes = _rate / _fps;
	if (!bytes || offset > _groupEnd - _group || bytes > _groupEnd - _group - offset)
		return false;
	_file->seek(_group + offset);
	byte *pcm = (byte *)malloc(bytes);
	if (!pcm || _file->read(pcm, bytes) != bytes) {
		free(pcm);
		return false;
	}
	if (!_audio) {
		_sound.stop(3);
		_audio = Audio::makeQueuingAudioStream(_rate, false);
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
	if (!_file || uint64(_clock.animationTime() - _started) * _fps < uint64(_frames) * 1000)
		return true;
	while (_next < _end) {
		const uint32 start = _next;
		if (_end - start < 12 || !_file->seek(start))
			return false;
		const uint32 size = _file->readUint32BE();
		_file->skip(4);
		const uint32 kind = _file->readUint32BE();
		if (kind == 2) {
			_group = start;
			_groupEnd = _file->readUint32BE();
			if (!_groupEnd)
				_groupEnd = _end;
			if (_groupEnd > _end || _groupEnd <= start)
				return false;
		}
		if (start >= _groupEnd || _groupEnd - start < 12 || (size && (size < 12 || size > _groupEnd - start)))
			return false;
		_next = size ? start + size : _groupEnd;
		Common::SeekableSubReadStream chunk(_file.get(), start + 12, _next);
		switch (kind) {
		case 0:
		case 1:
		case 2:
		case 128:
			break;
		case 64:
			if (!palette(chunk))
				return false;
			break;
		case 4:
		case 8:
		case 32: {
			chunk.readUint32BE(); // Frame number
			const uint32 audio = chunk.readUint32BE();
			if (!decode(chunk, kind) || !queueSound(audio))
				return false;
			_scene.drawOrpheoFrame(_frame, _x, _y, _enlarged);
			_frame.hasPalette = false;
			memset(_frame.paletteWrites, 0, sizeof(_frame.paletteWrites));
			++_frames;
			return true;
		}
		default:
			return false;
		}
	}
	if (_replaying && (!_holdTicks || uint64(_clock.animationTime() - _started) * _fps <
			uint64(_frames) * 1000 + uint64(_holdTicks) * 1000 * _fps / 60))
		return true;
	if (_enlarged && _scene.paintArea(_x, _y, 2 * _frame.width, 2 * _frame.height, 255))
		_scene.present();
	close();
	return true;
}

} // End of namespace Orpheo

} // End of namespace VNM
