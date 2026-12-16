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

bool ClubDeadEngine::death(uint &action) {
	uint16 room[5], prompt[6];
	_screen.clear();
	if (!readWords(_catalog, _nav[5], room, ARRAYSIZE(room)) ||
			!_screen.still(room[3]) || !playFilm(_screen, readPath(_scenes, 173), kConversation, action))
		return false;

	// Restart goes straight to the opening visit in Sam's room.
	_screen.clear();
	if (!_screen.still(room[3]) || !readWords(_catalog, 756, prompt, ARRAYSIZE(prompt)) ||
			!_screen.still(prompt[2], true) || !_screen.button(prompt[3], kRestore) ||
			!_screen.button(prompt[4], kClose) || !_screen.button(prompt[5], kRestart))
		return false;
	_atCheckpoint = true;
	while (!shouldQuit() && !_restored) {
		Common::Event event;
		while (_eventMan->pollEvent(event) && !_restored) {
			action = _screen.input(event);
			if (action == kRestore)
				loadGameDialog();
			else if (action)
				return true;
		}
		_screen.present();
		_system->delayMillis(10);
	}
	return true;
}

bool ClubDeadEngine::victory() {
	uint16 room[7], credits[8];
	uint action = kNone;
	_screen.clear();
	if (!readWords(_catalog, _nav[4], room, ARRAYSIZE(room)) ||
			!_screen.still(room[3]) || !playFilm(_screen, readPath(_scenes, 174), kConversation, action))
		return false;
	if (shouldQuit())
		return true;

	// E1 uses the usual player. The credits have their own frame
	// and finish on their own if the player doesn't skip them.
	_screen.clear();
	return readWords(_catalog, room[6], credits, ARRAYSIZE(credits)) &&
			_screen.still(room[5]) && _screen.still(credits[7], true) &&
			playFilm(_screen, readPath(_scenes, 175), kCredits, action, Common::Point(credits[2], credits[3]));
}

} // End of namespace ClubDead

} // End of namespace VNM
