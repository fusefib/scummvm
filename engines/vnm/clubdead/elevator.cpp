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

enum LiftAction { kPanel = 1, kFloor };

bool ClubDeadEngine::pickFloor(const uint16 *lift, uint &action) {
	uint16 floors[15], names[42], numbers[42];
	if (!readWords(_catalog, lift[20], floors, ARRAYSIZE(floors)) || floors[0] != ARRAYSIZE(floors) - 1 ||
			!readWords(_catalog, lift[21], names, ARRAYSIZE(names)) ||
			!readWords(_catalog, lift[22], numbers, ARRAYSIZE(numbers)))
		return false;
	for (uint i = 0; i < floors[0]; ++i) {
		const uint16 floor = floors[i + 1];
		if (floor >= ARRAYSIZE(_scenario.available))
			return false;
		if (_scenario.available[floor] && !_screen.button(lift[6 + i], kFloor + floor))
			return false;
	}

	uint16 shown = _scenario.location;
	if (!_screen.still(numbers[shown + 1]) || !_screen.still(names[shown + 1]))
		return false;
	while (!shouldQuit()) {
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			if (event.type == Common::EVENT_MOUSEMOVE) {
				const uint over = _screen.buttonAt(event.mouse);
				const uint16 floor = over >= kFloor && over < kWait ? over - kFloor : _scenario.location;
				if (floor != shown) {
					if (!_screen.still(numbers[floor + 1]) || !_screen.still(names[floor + 1]))
						return false;
					shown = floor;
				}
			}
			// The two opaque readouts cover part of the door. Its exposed
			// pixels still let the player step back onto the landing.
			const bool covered = (event.type == Common::EVENT_LBUTTONDOWN ||
					event.type == Common::EVENT_LBUTTONUP) &&
					(Common::Rect(265, 155, 382, 287).contains(event.mouse) ||
					Common::Rect(225, 309, 418, 364).contains(event.mouse));
			if (covered && event.type == Common::EVENT_LBUTTONDOWN)
				continue;
			if (!toolInput(event, action))
				return false;
			if (action && (action != kRoute || !covered))
				return true;
		}
		if (!updateRoom())
			return false;
		_screen.present();
		_system->delayMillis(10);
	}
	return true;
}

bool ClubDeadEngine::waitForLiftButton(uint16 id, uint &action) {
	Common::Array<Frame> lamp;
	Graphic images[5];
	if (!readFrames(id, lamp) || lamp.size() != ARRAYSIZE(images))
		return false;
	for (uint i = 0; i < lamp.size(); ++i) {
		if (!lamp[i].readImage(_art, images[i]))
			return false;
	}

	uint index = 0;
	uint32 next = getTotalPlayTime();
	while (!shouldQuit()) {
		if ((int32)(getTotalPlayTime() - next) >= 0) {
			if (!lamp[index].draw(_screen.canvas(), images[index]))
				return false;
			next += lamp[index].ticks * 1000 / 60;
			index = (index + 1) % lamp.size();
		}
		Common::Event event;
		while (_eventMan->pollEvent(event) && !_restored) {
			if (!handleShortcut(event))
				return false;
			action = roomInput(event);
			if (action)
				return true;
		}
		if (_restored)
			return true;
		if (!updateRoom())
			return false;
		_screen.present();
		_system->delayMillis(5);
	}
	return true;
}

bool ClubDeadEngine::liftFilm(uint16 still, uint &action) {
	_mixer->stopHandle(_ambience);
	_screen.clear();
	if (!_screen.still(still) || !drawTools(kNone, _scenario.dead))
		return false;
	if (!playFilm(_screen, readPath(_scenes, _scenario.clip), kConversation, action))
		return false;
	if (!_restored)
		_scenario.finishLiftFilm();
	return true;
}

bool ClubDeadEngine::cabinTools(const uint16 *lift, uint &action, Graphics::ManagedSurface &closed) {
	// Keep the last lamp picture, but only the exposed door responds
	// until the tool closes. Restore the clock face under the digits.
	uint16 still[3];
	if (!readWords(_catalog, lift[3], still, ARRAYSIZE(still)))
		return false;
	closed.blitFrom(_clockBack, Common::Point());
	while (!shouldQuit()) {
		_screen.clear();
		if (!_screen.palette(still[2]) || !_screen.button(lift[4], kRoute))
			return false;
		_screen.canvas().copyRectToSurface(closed.rawSurface(), 0, 0, Common::Rect(closed.w, closed.h));
		if (action == kClose)
			action = kNone;
		if (!drawTools(action))
			return false;
		if (action == kNone)
			return _screen.button(lift[5], kPanel);
		if (!useTool(action))
			return false;
		if (action == kRoute || _restored)
			break;
	}
	return true;
}

bool ClubDeadEngine::elevator() {
	uint16 lift[32], sounds[8];
	if (!readWords(_catalog, _nav[2], lift, ARRAYSIZE(lift)) ||
			!readWords(_catalog, lift[30], sounds, ARRAYSIZE(sounds)) || sounds[0] != 7 ||
			!readWords(_catalog, lift[31], _ambientSounds, 5) || _ambientSounds[0] != 4)
		return false;

	// The night encounter precedes the floor selector. Its jump to
	// morning can light new buttons.
	uint action = kNone;
	if (_scenario.clip >= 0) {
		if (!liftFilm(lift[3], action))
			return false;
		if (_restored || _scenario.dead || shouldQuit())
			return true;
	}
	_screen.clear();
	if (!_screen.still(lift[3]))
		return false;
	const Common::Rect clockRect(104, 84);
	if (!drawTools())
		return false;
	Graphics::ManagedSurface cabin;
	cabin.copyFrom(_screen.canvas());
	const uint tools = _screen.buttonCount();
	if (!_screen.button(lift[4], kRoute) || !_screen.button(lift[5], kPanel) ||
			!animate(lift[26], true, sounds[7], cabin.rawSurface()))
		return false;

	bool open = false;
	while (!shouldQuit()) {
		if (action < kBag) {
			_atCheckpoint = true;
			const bool ok = waitForLiftButton(lift[24], action);
			_atCheckpoint = false;
			if (!ok)
				return false;
		}
		if (action == kRoute || _restored || shouldQuit())
			return true;
		cabin.blitFrom(_screen.canvas(), clockRect, Common::Point());
		if (open && !animate(lift[26], true, sounds[7], cabin.rawSurface()))
			return false;

		Graphics::ManagedSurface closed;
		closed.copyFrom(_screen.canvas());
		if (action == kPanel) {
			// Floor 13 covers the lamp. The tools and exposed door stay live.
			_screen.clearButtons(tools + 1);
			if (!animate(lift[23], false, sounds[4], closed.rawSurface()) || !pickFloor(lift, action))
				return false;
			if (action == kRoute || _restored || shouldQuit())
				return true;
			closed.blitFrom(_screen.canvas(), clockRect, Common::Point());
			cabin.blitFrom(_screen.canvas(), clockRect, Common::Point());
			if (action >= kBag && !animate(lift[23], true, sounds[5], closed.rawSurface()))
				return false;
		}

		if (action >= kBag) {
			if (!cabinTools(lift, action, closed))
				return false;
			if (action == kRoute || _restored || shouldQuit())
				return true;
			open = false;
			continue;
		}

		// The floor button has its own switch. Motion cues also pass
		// through Game SFX in the animation player.
		if (_options[kLiftEffects] && !playSound(sounds[2], nullptr))
			return false;
		const uint16 from = _scenario.location;
		const uint16 to = action - kFloor;
		// Mac updates the clock before the panel rises, DOS afterwards.
		if (!_mac && !animate(lift[23], true, sounds[5], closed.rawSurface()))
			return false;
		const bool floorFilm = _scenario.changeFloor(to);
		if (from != to) {
			_promptSave = true;
			if (!drawClock())
				return false;
			cabin.blitFrom(_screen.canvas(), clockRect, Common::Point());
			if (_mac)
				closed.blitFrom(_screen.canvas(), clockRect, Common::Point());
		}
		if (_mac && !animate(lift[23], true, sounds[5], closed.rawSurface()))
			return false;
		if (floorFilm) {
			if (!liftFilm(lift[3], action))
				return false;
			if (_restored || _scenario.dead || shouldQuit())
				return true;
			_screen.clear();
			if (!_screen.still(lift[3]) || !drawTools())
				return false;
			cabin.copyFrom(_screen.canvas());
		} else if (from != to) {
			if (!animate(lift[25], false, sounds[6], cabin.rawSurface(), true))
				return false;
			cabin.copyFrom(_screen.canvas());
		}
		_screen.clearButtons(tools);
		if (!_screen.button(lift[4], kRoute) || !_screen.button(lift[5], kPanel) ||
				!animate(lift[26], false, sounds[3], cabin.rawSurface()))
			return false;
		open = true;
	}
	return true;
}

} // End of namespace ClubDead

} // End of namespace VNM
