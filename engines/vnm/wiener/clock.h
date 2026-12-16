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

#ifndef VNM_WIENER_CLOCK_H
#define VNM_WIENER_CLOCK_H

#include "common/system.h"

namespace VNM {

namespace Wiener {

class Clock {
public:
	explicit Clock(OSystem &system)
		: _system(system), _pausedMillis(0), _pauseStarted(0), _paused(false), _eventOffset(0), _start(ticks()) {}

	uint32 ticks() const {
		const uint32 time = (_paused ? _pauseStarted : _system.getMillis()) - _pausedMillis;
		return (uint64(time) << 8) / 4266;
	}
	void pause(bool paused) {
		if (paused == _paused)
			return;
		if (paused)
			_pauseStarted = _system.getMillis();
		else
			_pausedMillis += _system.getMillis() - _pauseStarted;
		_paused = paused;
	}
	uint32 animationTime() const { return (ticks() * 1000U) / 60; }
	uint32 elapsedTime() const { return ((ticks() - _start) * 1000U) / 60; }
	uint32 eventTime() const {
		const uint32 time = ticks() + _eventOffset;
		return int32(time) < 0 ? 0 : time;
	}

	// Direct drawing and loading exclude time from script timers, not animation.
	void exclude(uint32 started) { _eventOffset -= ticks() - started; }
	void wait(uint32 duration) {
		const uint32 started = ticks();
		while (ticks() - started < duration)
			_system.delayMillis(1);
	}

private:
	OSystem &_system;
	uint32 _pausedMillis;
	uint32 _pauseStarted;
	bool _paused;
	uint32 _eventOffset;
	uint32 _start;
};

} // End of namespace Wiener

} // End of namespace VNM

#endif // VNM_WIENER_CLOCK_H
