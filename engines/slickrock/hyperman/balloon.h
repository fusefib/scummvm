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

#ifndef SLICKROCK_BALLOON_H
#define SLICKROCK_BALLOON_H

#include "common/str.h"

namespace SlickRock {

class SlickRockEngine;

class Balloon {
public:
	Balloon();
	bool handle(SlickRockEngine &engine, const Common::String &command);
	double gas() const { return _gas; }
	void setGas(double gas) { _gas = gas; }

private:
	int16 _wind[6][8];
	bool _loaded;
	uint32 _lastUpdate;
	double _gas, _temperature, _x, _height, _speed;

	bool initialize();
	int windSpeed() const;
	const char *advance(uint32 now, int fuel, bool vent);
};

} // End of namespace SlickRock

#endif // SLICKROCK_BALLOON_H
