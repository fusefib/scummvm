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

#include "vnm/indian/movie.h"
#include "vnm/clock.h"
#include "vnm/graphics.h"
#include "vnm/resource.h"
#include "vnm/sound.h"
#include "common/substream.h"

namespace VNM {

namespace Indian {

struct MoviePlayer::Movie {
	uint32 address;
	MovieSettings settings;
	Common::ScopedPtr<Common::SeekableReadStream> stream;
	uint32 firstFrame;
	uint32 deadline;
	uint frame;
	uint nextSound;
	bool paused;
};

MoviePlayer::MoviePlayer(ResourceFile &resources, Scene &scene, Sound &sound, Clock &clock)
	: _resources(resources), _scene(scene), _sound(sound), _clock(clock) {
}

MoviePlayer::~MoviePlayer() {
	clear();
}

bool MoviePlayer::fail(const char *message) {
	_error = message;
	return false;
}

MoviePlayer::Movie *MoviePlayer::find(uint32 address) const {
	for (uint i = 0; i < _movies.size(); ++i) {
		if (_movies[i]->address == address)
			return _movies[i];
	}
	return nullptr;
}

bool MoviePlayer::playing(uint32 address) const {
	const Movie *movie = find(address);
	return movie && !movie->paused;
}

bool MoviePlayer::open(uint32 address, uint16 resource, const MovieSettings &settings, bool streamed) {
	if (!resource)
		return true;
	remove(address);
	Common::ScopedPtr<Movie> movie(new Movie());
	movie->stream.reset(_resources.readResource(resource));
	if (!movie->stream)
		return fail(_resources.getError().c_str());
	Common::SeekableReadStream &stream = *movie->stream;
	Graphic header;
	uint16 flags;
	if (!_scene.readGraphicHeader(stream, header, flags))
		return fail(_scene.getError().c_str());
	if (!(flags & 4) || stream.size() - stream.pos() < 18)
		return fail("Invalid movie header");
	// The global canvas bounds precede the frames. Each frame supplies
	// its own position and extent within that canvas.
	stream.skip(14);
	movie->address = address;
	movie->settings = settings;
	movie->firstFrame = stream.pos();
	movie->deadline = _clock.ticks();
	const uint32 size = stream.readUint32BE();
	if (!size)
		return fail("Empty movie");
	// Windows reads the palette once at open. Streamed movies leave it
	// pending so the background can supply its colors when the frame is drawn.
	_scene.stagePalette(header, !streamed);
	if (!readFrame(*movie, size))
		return false;
	_movies.push_back(movie.release());
	return true;
}

bool MoviePlayer::readFrame(Movie &movie, uint32 size) {
	Common::SeekableReadStream &stream = *movie.stream;
	if (stream.size() - stream.pos() < int64(size) + 26)
		return fail("Truncated movie frame");
	uint cues = 0;
	for (uint i = 0; i < 4; ++i) {
		const uint32 marker = stream.readUint32BE();
		if (i == cues && marker)
			++cues;
	}
	const uint16 ticks = stream.readUint16BE();
	GraphicPart part;
	part.x = movie.settings.x + stream.readSint16BE();
	part.y = movie.settings.y + stream.readSint16BE();
	const uint16 width = stream.readUint16BE();
	const uint16 height = stream.readUint16BE();
	Common::SeekableSubReadStream pixels(&stream, stream.pos(), stream.pos() + size);
	Common::ScopedPtr<Graphic> graphic(new Graphic());
	if (!_scene.readRaster(pixels, *graphic, true))
		return fail(_scene.getError().c_str());
	if (graphic->width != width || graphic->height != height)
		return fail("Movie frame bounds do not match its raster");
	// Markers consume successive entries in the GNC descriptor's soundtrack.
	// Their values are not DTA sound IDs.
	for (uint i = 0; i < cues; ++i) {
		const uint slot = movie.nextSound;
		const uint16 sound = movie.settings.sounds[slot];
		if (sound && !_sound.play(sound, slot == 0 ? 3 : 2, movie.address))
			return fail(_sound.getError().c_str());
		movie.nextSound = (slot + 1) % ARRAYSIZE(movie.settings.sounds);
	}
	graphic->references = 0;
	part.graphic = graphic.release();
	Common::Array<GraphicPart> parts;
	parts.push_back(part);
	_scene.putWindow(movie.address, movie.settings.layer, parts);
	movie.deadline = (cues ? _clock.ticks() : movie.deadline) + ticks;
	++movie.frame;
	for (uint i = 0; i < ARRAYSIZE(movie.settings.stops); ++i) {
		if (movie.settings.stops[i] == movie.frame)
			movie.paused = true;
	}
	return true;
}

bool MoviePlayer::update() {
	for (uint i = _movies.size(); i > 0; --i) {
		Movie &movie = *_movies[i - 1];
		if (movie.paused || int32(_clock.ticks() - movie.deadline) < 0)
			continue;
		Common::SeekableReadStream &stream = *movie.stream;
		if (stream.size() - stream.pos() < 4)
			return fail("Missing movie terminator");
		const uint32 next = stream.pos();
		uint32 size = stream.readUint32BE();
		if (!size) {
			if (movie.settings.repeats && --movie.settings.repeats == 0) {
				stream.seek(next);
				skip(movie.address);
				continue;
			}
			stream.seek(movie.firstFrame);
			size = stream.readUint32BE();
			movie.frame = movie.nextSound = 0;
		}
		if (!readFrame(movie, size))
			return false;
	}
	return true;
}

void MoviePlayer::pause(uint32 address, bool paused) {
	Movie *movie = find(address);
	if (movie) {
		movie->paused = paused;
		if (!paused)
			movie->deadline = _clock.ticks();
	}
}

void MoviePlayer::skip(uint32 address) {
	Movie *movie = find(address);
	if (!movie)
		return;
	// A zero stop keeps the current frame on screen when playback ends.
	for (uint i = 0; i < ARRAYSIZE(movie->settings.stops); ++i) {
		if (!movie->settings.stops[i]) {
			movie->paused = true;
			_sound.stopMovie(address);
			return;
		}
	}
	remove(address);
}

void MoviePlayer::remove(uint32 address) {
	_scene.closeWindow(address);
	for (uint i = 0; i < _movies.size(); ++i) {
		if (_movies[i]->address == address) {
			_sound.stopMovie(address);
			delete _movies[i];
			_movies.remove_at(i);
			return;
		}
	}
}

void MoviePlayer::clear() {
	// The view owns the displayed windows and releases them together.
	for (uint i = 0; i < _movies.size(); ++i) {
		_sound.stopMovie(_movies[i]->address);
		delete _movies[i];
	}
	_movies.clear();
}

} // End of namespace Indian

} // End of namespace VNM
