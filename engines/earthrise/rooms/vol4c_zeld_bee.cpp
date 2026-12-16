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

#include "earthrise/audio_stream.h"
#include "earthrise/earthrise.h"
#include "common/util.h"

// ROOM70 bee attack on the Zeld.

namespace Earthrise {

namespace {

// The bee interpolates using Turbo Pascal Real48, with a 40-bit mantissa.
// A 48-bit fractional grid contains every stored increment between the
// reached screen coordinates. Round both division and each subsequent add.
const int64 kOne = (int64)1 << 48;

uint64 beeQuantum(uint64 value) {
	uint64 quantum = 1;
	while (value >> 40) {
		value >>= 1;
		quantum <<= 1;
	}
	return quantum;
}

uint64 nearestEven(uint64 numerator, uint64 divisor) {
	const uint64 q = numerator / divisor, remainder = numerator % divisor;
	return q + (remainder * 2 > divisor || (remainder * 2 == divisor && (q & 1)));
}

int64 beeIncrement(int delta, uint steps) {
	const uint64 numerator = (uint64)ABS(delta) * kOne;
	const uint64 quantum = beeQuantum(numerator / steps);
	const int64 value = nearestEven(numerator, steps * quantum) * quantum;
	return delta < 0 ? -value : value;
}

int64 beeAdd(int64 a, int64 b) {
	const int64 sum = a + b;
	const uint64 magnitude = sum < 0 ? (uint64)-sum : (uint64)sum;
	const uint64 quantum = beeQuantum(magnitude);
	const int64 value = nearestEven(magnitude, quantum) * quantum;
	return sum < 0 ? -value : value;
}

} // End of anonymous namespace

class Route::BeeFlight {
public:
	BeeFlight(Route &route) : _route(route), _x(route._state.character.x), _y(route._state.character.y + 14),
			_previousX(10), _previousY(10) {}
	bool run();

private:
	bool point(int x, int y);
	bool line(int x, int y);
	bool chase(int destX, uint delay, int baselineY, bool leaving);
	bool swarm(int originX, int originY);
	bool drawCreature(uint frame);
	Route &_route;
	int _x, _y;
	int _previousX, _previousY;
	IconData _bee;
	IconData _sting;
	IconData _death[6];
};

bool Route::BeeFlight::point(int x, int y) {
	_x = x;
	_y = y;
	if (!_route.draw(_route._live, _bee, x, y))
		return false;
	_route.copy(_route._work, _route._live, _previousX, _previousY, 1, 1);
	_previousX = x;
	_previousY = y;
	EarthriseEngine &host = _route._host;
	const uint32 now = host.gameTime();
	// Several flight points fit between physical refreshes on a fast backend.
	if ((int32)(now - host._screenDeadline) >= 0) {
		host.advanceScreenDeadline(now);
		host.present();
	}
	if (_route._state.soundOn) {
		if (host._stream)
			host._stream->sound(100, now);
		if (!host.waitRoomDeadline(now + 1))
			return false;
		if (host._stream)
			host._stream->noSound(host.gameTime());
	}
	return true;
}

bool Route::BeeFlight::line(int x, int y) {
	const int dx = x - _x, dy = y - _y;
	const uint steps = MAX(ABS(dx), ABS(dy));
	if (!steps)
		return false;
	int64 px = _x * kOne, py = _y * kOne;
	const int64 incX = beeIncrement(dx, steps), incY = beeIncrement(dy, steps);
	if (!point(_x, _y))
		return false;
	for (uint i = 1; i <= steps; ++i) {
		if (!_route._host.waitRoomDeadline(_route._host.gameTime() + 2))
			return false;
		px = beeAdd(px, incX);
		py = beeAdd(py, incY);
		if (!point(i == steps ? x : (int)(px / kOne), i == steps ? y : (int)(py / kOne)))
			return false;
	}
	return true;
}

bool Route::BeeFlight::drawCreature(uint frame) {
	const int x = _route._zeldX, y = _route._zeldY;
	_route.copy(_route._room.pixels, _route._work, x, y, 28, 34);
	if (!_route.draw(_route._work, _death[frame - 1], x, y, 7))
		return false;
	_route.copy(_route._work, _route._live, x, y, 28, 34);
	return true;
}

bool Route::BeeFlight::chase(int destX, uint delay, int baselineY, bool leaving) {
	const int midpoint = (_x + destX) / 2;
	while (leaving ? _x > destX : _x < destX) {
		const int x = leaving ? _x - 1 : _x + 1;
		int delta = turboRandomRealBelowHalf(_route._state.randomSeed) ? 1 : -1;
		if (ABS(_y + delta - baselineY) > 10)
			delta = -delta;
		if (leaving && x == midpoint && !drawCreature(2))
			return false;
		if (!point(x, _y + delta) || !_route._host.waitRoomDeadline(_route._host.gameTime() + delay))
			return false;
	}
	return true;
}

bool Route::BeeFlight::swarm(int originX, int originY) {
	for (uint i = 0; i < 30; ++i) {
		int x, y;
		do {
			x = originX + (int)turboRandomRealScaled(_route._state.randomSeed, 10) - 5;
		} while (x == _x);
		do {
			y = originY + (int)turboRandomRealScaled(_route._state.randomSeed, 8) - 4;
		} while (y == _y);
		if (!line(x, y))
			return false;
	}
	return true;
}

bool Route::BeeFlight::run() {
	EarthriseEngine &host = _route._host;
	CharacterState &actor = _route._state.character;
	const char *archive = roomResourceArchive(70);
	IconData jar;
	IconData mask;
	host.clearTunes(host.gameTime());
	if (!_route._resources.loadIcon(archive, _route._state.flags[kFlagHelmetWorn] ? "R70WJARH" : "R70WJAR", jar) ||
			!_route._resources.loadIcon(archive, "R70BEE", _bee))
		return false;
	for (uint i = 0; i < ARRAYSIZE(_death); ++i) {
		if (i == 3 && !_route._resources.loadIcon(archive, "R70STING", _sting))
			return false;
		if (!_route._resources.loadIcon(archive, numberedResourceName("R70DT", i + 1), _death[i]))
			return false;
	}
	if (!_route._resources.loadIcon(archive, "R70ATRD", mask))
		return false;
	_route.copy(_route._room.pixels, _route._work, actor.x, actor.y, 10, 33);
	if (!_route.draw(_route._work, jar, actor.x, actor.y, 7))
		return false;
	_route.copy(_route._work, _route._live, actor.x, actor.y, 10, 33);
	if (!_route.sayOverRoomWork(kTextRoom70BeeRelease, 1, 2))
		return false;
	for (uint i = 0; i < 16; ++i) {
		if (!point(_x - 1, _y - 1) || !host.waitRoomDeadline(host.gameTime() + 30))
			return false;
	}
	if (!drawCreature(1) || !_route.sayOverRoomWork(kTextRoom70BeeChaseFirst, 3, 2))
		return false;
	const int baselineY = _y;
	if (!chase(_route._zeldX + 10, 20, baselineY, true) || !drawCreature(3))
		return false;
	static const byte kStingOffsets[][2] = {
		{8, 10}, {19, 5}, {3, 16}, {14, 14}, {5, 24}, {19, 10}, {6, 14}, {4, 9},
		{11, 10}, {16, 10}, {16, 23}, {6, 11}, {14, 9}, {17, 17}, {19, 22}, {3, 12}
	};
	for (uint i = 0; i < ARRAYSIZE(kStingOffsets); ++i) {
		if (!line(_route._zeldX + kStingOffsets[i][0], _route._zeldY + kStingOffsets[i][1]) ||
				!_route.draw(_route._work, _sting, _x, _y) || !_route.draw(_route._live, _sting, _x, _y))
			return false;
		const int x = _route._zeldX + turboRandom(_route._state.randomSeed, 30);
		if (!line(x, baselineY - 8))
			return false;
	}
	const int originX = _x, originY = _y;
	for (uint frame = 4; frame <= 6; ++frame) {
		if (!swarm(originX, originY) || !drawCreature(frame))
			return false;
	}
	actor.zeldCorpsePosition = (_route._zeldY - 80) * 170 + _route._zeldX;
	if (!_route.sayOverRoomWork(kTextRoom70BeeDeathFirst, 3, 2))
		return false;
	_route._state.flags[kFlagZeldAlive] = false;
	if (!chase(actor.x, 20, _y, false) || !line(actor.x, actor.y + 14))
		return false;
	_route.copy(_route._work, _route._live, _x, _y, 1, 1);
	host._lines.resize(2);
	if (!host.text(kTextRoom70BeeReturnFirst, host._lines[0]))
		return false;
	_route.scoreOnce(20, kScoreDefeatZeldWithBee);
	if (!host.text(kTextRoom70BeeReturnSecond, host._lines[1]) || !host.publishRoomEffects() ||
			!_route.waitOverRoomWork(2, false))
		return false;
	actor.beeIn = kBeeInJar0;
	return true;
}

bool Route::releaseBee() {
	BeeFlight flight(*this);
	return flight.run();
}

} // End of namespace Earthrise
