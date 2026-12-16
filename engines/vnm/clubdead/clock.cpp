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
#include "common/events.h"
#include "common/system.h"
#include "common/util.h"

namespace VNM {

namespace ClubDead {

uint ClubDeadEngine::roomInput(const Common::Event &event) {
	uint action;
	// Mac buttons match the translated character and Shift, Control
	// and Command. Option still lets Return and the arrows through.
	if (_mac && event.type == Common::EVENT_KEYDOWN && (event.kbd.flags & Common::KBD_ALT)) {
		Common::Event key = event;
		key.kbd.flags &= ~Common::KBD_ALT;
		action = _screen.input(key);
	} else {
		action = _screen.input(event);
	}
	if (action != kWait)
		return action;

	// Clicking the spiral again finishes the previous quarter hour.
	if (_waitStep >= 0)
		finishWait();
	_waitTarget = _scenario.minutes + 15;
	_waitStart = getTotalPlayTime();
	_waitStep = 0;
	if (!playEffect(_clock[14]))
		warning("Could not play the clock sound");
	return kNone;
}

void ClubDeadEngine::finishWait() {
	const bool empty = _scenario.messages.empty();
	_scenario.advanceTo(_waitTarget);
	_promptSave = true;
	_waitStep = -1;
	if (empty && !_scenario.messages.empty())
		_screen.enableButton(kMail, true);
}

bool ClubDeadEngine::updateClock() {
	if (_waitStep < 0)
		return true;

	// Only the display advances each tick. Deliver scheduled messages
	// and change floor access together on the last tick.
	const int step = MIN<uint32>(15, (getTotalPlayTime() - _waitStart) * 60 / 1000);
	if (step == _waitStep)
		return true;
	_waitStep = step;
	if (step == 15)
		finishWait();
	return drawClock();
}

bool ClubDeadEngine::drawClock() {
	_screen.canvas().copyRectToSurface(_clockBack.rawSurface(), 0, 0, Common::Rect(104, 84));
	const uint32 minutes = _waitStep < 0 ? _scenario.minutes : _waitTarget - 15 + _waitStep;
	const TimeDate date = Common::DateTime::int64ToTimeDate(minutes * 60);
	// The twelve pictures start at noon and each covers two hours.
	const uint period = ((date.tm_hour + 12) % 24) / 2;
	if (!_screen.still(_clock[12] + period, true))
		return false;

	const int hour = date.tm_hour % 12;
	const Common::String digits = Common::String::format("%02d%02d%02d%02d",
			hour ? hour : 12, date.tm_min, date.tm_mon + 1, date.tm_mday);
	return drawFields(_clock + 4, 8, digits);
}

} // End of namespace ClubDead

} // End of namespace VNM
