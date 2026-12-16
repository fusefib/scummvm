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

namespace VNM {

namespace ClubDead {

enum LiftAction { kDoor = 1, kPanel, kFloor };

uint ClubDeadEngine::liftInput(bool selecting) {
	while (!shouldQuit()) {
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			const uint action = _screen.input(event);
			if (!action)
				continue;
			// The lowered readouts cover all but the foot of the door.
			if (!selecting || action >= kFloor || (action == kDoor && event.mouse.y >= 364))
				return action;
		}
		_screen.present();
		_system->delayMillis(10);
	}
	return kNone;
}

bool ClubDeadEngine::elevator() {
	uint16 lift[32], floors[15], names[42], numbers[42];
	if (!readWords(_catalog, _nav[2], lift, ARRAYSIZE(lift)) ||
			!readWords(_catalog, lift[20], floors, ARRAYSIZE(floors)) || floors[0] != ARRAYSIZE(floors) - 1 ||
			!readWords(_catalog, lift[21], names, ARRAYSIZE(names)) ||
			!readWords(_catalog, lift[22], numbers, ARRAYSIZE(numbers)))
		return false;

	_screen.clear();
	if (!_screen.still(lift[3]) || !drawTools())
		return false;
	Graphics::ManagedSurface cabin;
	cabin.copyFrom(_screen.canvas());

	bool open = false;
	while (!shouldQuit()) {
		_screen.clear();
		if (!_screen.button(lift[4], kDoor) || !_screen.button(lift[5], kPanel) ||
				!animate(lift[26], !open, cabin.rawSurface()))
			return false;
		if (liftInput(false) == kDoor || shouldQuit())
			return true;
		if (open && !animate(lift[26], true, cabin.rawSurface()))
			return false;

		Graphics::ManagedSurface closed;
		closed.copyFrom(_screen.canvas());
		if (!animate(lift[23], false, closed.rawSurface()))
			return false;
		for (uint i = 0; i < floors[0]; ++i) {
			const uint16 floor = floors[i + 1];
			if (floor >= ARRAYSIZE(_scenario.available))
				return false;
			if (_scenario.available[floor] && !_screen.button(lift[6 + i], kFloor + floor))
				return false;
		}

		const uint16 from = _scenario.location;
		if (!_screen.still(numbers[from + 1]) || !_screen.still(names[from + 1]))
			return false;
		const uint action = liftInput(true);
		if (action == kDoor || shouldQuit())
			return true;

		const uint16 to = action - kFloor;
		// Mac updates the clock before the panel rises, DOS afterwards.
		if (_mac && from != to) {
			_scenario.changeFloor(to);
			_screen.canvas().copyRectToSurface(closed.rawSurface(), 0, 0, Common::Rect(closed.w, closed.h));
			if (!drawClock(_root[5]))
				return false;
			closed.copyFrom(_screen.canvas());
		}
		if (!animate(lift[23], true, closed.rawSurface()))
			return false;
		if (from != to) {
			if (!_mac)
				_scenario.changeFloor(to);
			_screen.canvas().copyRectToSurface(cabin.rawSurface(), 0, 0, Common::Rect(cabin.w, cabin.h));
			if (!drawClock(_root[5]))
				return false;
			cabin.copyFrom(_screen.canvas());
			if (!animate(lift[25], false, cabin.rawSurface()))
				return false;
			cabin.copyFrom(_screen.canvas());
		}
		open = true;
	}
	return true;
}

} // End of namespace ClubDead

} // End of namespace VNM
