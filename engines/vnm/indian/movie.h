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

#ifndef VNM_INDIAN_MOVIE_H
#define VNM_INDIAN_MOVIE_H

#include "common/array.h"
#include "common/str.h"

namespace VNM {

class ResourceFile;

namespace Wiener {
class Clock;
class Scene;
class Sound;
}

namespace Indian {

struct MovieSettings {
	uint16 layer;
	int16 x, y;
	uint16 repeats; // Zero loops indefinitely.
	uint16 stops[4];
	uint16 sounds[6];
};

class MoviePlayer {
public:
	MoviePlayer(ResourceFile &resources, Wiener::Scene &scene, Wiener::Sound &sound, Wiener::Clock &clock);
	~MoviePlayer();

	bool open(uint32 address, uint16 resource, const MovieSettings &settings);
	bool update();
	bool playing(uint32 address) const;
	void pause(uint32 address, bool paused);
	void skip(uint32 address);
	void remove(uint32 address);
	void clear();
	const Common::String &getError() const { return _error; }

private:
	struct Movie;
	ResourceFile &_resources;
	Wiener::Scene &_scene;
	Wiener::Sound &_sound;
	Wiener::Clock &_clock;
	Common::Array<Movie *> _movies;
	Common::String _error;

	Movie *find(uint32 address) const;
	bool readFrame(Movie &movie, uint32 size);
	bool fail(const char *message);
};

} // End of namespace Indian

} // End of namespace VNM

#endif // VNM_INDIAN_MOVIE_H
