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

#ifndef VNM_CLOCK_H
#define VNM_CLOCK_H

#include "common/system.h"

namespace VNM {

class Clock {
public:
	explicit Clock(OSystem &system)
		: _system(system), _pausedMillis(0), _pauseStarted(0), _paused(false), _tickMillis(0), _eventOffset(0),
		_eventPausedAt(0), _start(ticks()) {}

	uint32 millis() const { return (_paused ? _pauseStarted : _system.getMillis()) - _pausedMillis; }
	uint32 ticks() const {
		// Accumulate unsigned millisecond deltas so backend rollover preserves
		// both the current GNC tick and the fraction leading into the next one.
		_tickMillis += millis() - uint32(_tickMillis);
		return (_tickMillis << 8) / 4266;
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
	uint32 animationTime() const { return ticksToMillis(ticks()); }
	uint32 elapsedTime() const { return ticksToMillis(ticks() - _start); }
	uint32 eventTime() const {
		const uint32 time = (_eventPausedAt ? _eventPausedAt : ticks()) + _eventOffset;
		return int32(time) < 0 ? 0 : time;
	}
	uint32 eventMillis() const { return ticksToMillis(eventTime()); }
	void setEventTime(uint32 time) {
		_eventPausedAt = 0;
		_eventOffset = time - ticks();
	}

	// Direct drawing and loading exclude time from script timers, not animation.
	void exclude(uint32 started) {
		if (!_eventPausedAt)
			_eventOffset -= ticks() - started;
	}
	void pauseEventClock(bool pause) {
		if (pause && !_eventPausedAt) {
			_eventPausedAt = ticks();
		} else if (!pause && _eventPausedAt) {
			_eventOffset -= ticks() - _eventPausedAt;
			_eventPausedAt = 0;
		}
	}

private:
	static uint32 ticksToMillis(uint32 ticks) {
		return ticks / 60 * 1000 + ticks % 60 * 1000 / 60;
	}

	OSystem &_system;
	uint32 _pausedMillis;
	uint32 _pauseStarted;
	bool _paused;
	mutable uint64 _tickMillis;
	uint32 _eventOffset;
	uint32 _eventPausedAt;
	uint32 _start;
};

} // End of namespace VNM

#endif // VNM_CLOCK_H
