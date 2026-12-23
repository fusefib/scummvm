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

#include "slickrock/hyperman/balloon.h"

#include "common/endian.h"
#include "common/util.h"
#include "slickrock/script.h"
#include "slickrock/slickrock.h"

namespace SlickRock {

Balloon::Balloon() : _loaded(false), _lastUpdate(0), _gas(2.0), _temperature(0), _x(0), _height(0), _speed(0) {
}

bool Balloon::initialize() {
	// RKBALOON 1:5102 fills the tank only when the handler is created.
	// Retrying a flight resets the motion but keeps the remaining gas.
	_temperature = 332;
	_x = 100;
	_height = 350;
	_speed = 0;
	_lastUpdate = 0;

	if (_loaded)
		return true;

	// Each wind cell holds an angle in degrees and a speed. Only the
	// horizontal component is used in the flight calculation.
	byte field[6 * 8 * 4];
	if (!readModuleData("RKBALOON.ROC", 3, 0x72, field, sizeof(field)))
		return false;
	for (int y = 0; y < 6; ++y) {
		for (int x = 0; x < 8; ++x) {
			const byte *cell = field + (y * 8 + x) * 4;
			const double angle = READ_LE_INT16(cell) * 3.14159265 / 180;
			_wind[y][x] = (int16)(READ_LE_INT16(cell + 2) * cos(angle) * 5 / 60);
		}
	}
	_loaded = true;
	return true;
}

static int blendWind(int speed, int neighbor, double distance) {
	const double weight = exp(-0.6931 * fabs(distance) / 0.5);
	return (int)(speed * weight + neighbor * (1 - weight));
}

int Balloon::windSpeed() const {
	// RKBALOON 1:0ea0 blends across columns first, truncating to an
	// integer before blending with the adjacent row in the original column.
	const double x = _x * 8 / 2441;
	const double y = _height * 6 / 1801;
	const int col = (int)x;
	const int row = (int)y;
	const double dx = x - col - 0.5;
	const double dy = y - row - 0.5;
	const int nextCol = col + (dx < 0 ? -1 : 1);
	const int nextRow = row + (dy < 0 ? -1 : 1);
	int speed = _wind[row][col];
	if (nextCol >= 0 && nextCol < 8)
		speed = blendWind(speed, _wind[row][nextCol], dx);
	if (nextRow >= 0 && nextRow < 6)
		speed = blendWind(speed, _wind[nextRow][col], dy);
	return speed;
}

const char *Balloon::advance(uint32 now, int fuel, bool vent) {
	if (!_lastUpdate) {
		_lastUpdate = now;
		return nullptr;
	}

	// CalcTimer requests an update. RKBALOON 1:02c6 integrates the actual
	// elapsed time at 20x speed, but vents and burns gas once per update.
	const double dt = (int32)(now - _lastUpdate) / 1000.0 * 20;
	const double heat = _temperature + dt * fuel * 0.007 / 0.2067 - (vent ? 1 : 0);
	const double temperature = CLIP(heat - dt * (0.007 / 0.2067 / 5), 300.0, 400.0);
	const double ambient = 298 + _height * 0.0065;
	const double lift = ((1 / ambient - 2 / (temperature + _temperature)) * 352.9617 * 2100 - 220) * 9.8;
	const double acceleration = lift / (741219.57 / ambient + 220);
	const double speed = CLIP(acceleration, -0.1, 0.1) * 60;
	const double x = _x + dt * windSpeed();
	const double height = _height + dt * (speed + _speed) / 2;

	if (height <= 200)
		return "Crashed";
	if (height > 1800 || x <= 0)
		return "Splashed";
	if (x > 2440)
		return "Overshot";

	_x = x;
	_height = height;
	_speed = speed;
	_temperature = temperature;
	_lastUpdate = now;
	_gas -= fuel * 0.007;
	if (_gas < 0) {
		_gas = 0;
		return "NoGas";
	}
	if (x >= 2100 && x <= 2340 && height >= 380 && height <= 440)
		return "Landed";
	return nullptr;
}

bool Balloon::handle(SlickRockEngine &engine, const Common::String &command) {
	if (command == "initialize")
		return initialize();
	if (command != "update" || !_loaded)
		return false;

	const int fuel = engine.value("Displayed Fuel Layer");
	const bool vent = engine.value("Displayed Air Layer") == 0;
	const char *result = advance(engine.now(), fuel, vent);
	if (result) {
		Cue event("Balloon", result);
		engine.send(event);
	} else {
		Cue gas("$state", "set");
		gas.text += Common::String::format("\tResI\tDisplayed Gas Layer\tValL\t%d", (int)(_gas * 7 / 2));
		engine.send(gas);

		const int x = (int)(_x * 268 / 2440 + 129);
		const int y = (int)(200 - _height * 200 / 1800 + 133);
		Cue blip("$stage.actor", "animate");
		blip.text += Common::String::format("\tScoI\tFloating Balloon\tOrgX\t%d %d 50\tDstX\t%d %d 50", x, y, x, y);
		engine.send(blip);
	}
	return true;
}

} // End of namespace SlickRock
