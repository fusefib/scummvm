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

#include "vnm/clubdead/clubdead.h"
#include "common/system.h"
#include "common/util.h"

namespace VNM {

namespace ClubDead {

bool ClubDeadEngine::drawClock(uint16 id, bool canWait) {
	const TimeDate date = Common::DateTime::int64ToTimeDate(_scenario.minutes * 60);
	// The twelve pictures start at noon and each covers two hours.
	const uint period = ((date.tm_hour + 12) % 24) / 2;
	uint16 clock[13];
	if (!readWords(_catalog, id, clock, ARRAYSIZE(clock)) || !_screen.button(clock[3], canWait ? kWait : kNone) ||
			!_screen.still(clock[12] + period, true))
		return false;

	const int hour = date.tm_hour % 12;
	const Common::String digits = Common::String::format("%02d%02d%02d%02d",
			hour ? hour : 12, date.tm_min, date.tm_mon + 1, date.tm_mday);
	return drawFields(clock + 4, 8, digits);
}

} // End of namespace ClubDead

} // End of namespace VNM
