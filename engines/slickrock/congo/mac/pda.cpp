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

#include "slickrock/congo/mac/game.h"

#include "common/system.h"

namespace SlickRock {
namespace CongoMac {

void Game::addPhoto(int image) {
	for (uint i = 0; i < ARRAYSIZE(_state.photos); ++i) {
		if (!_state.photos[i]) {
			_state.photos[i] = image;
			return;
		}
	}
	memmove(_state.photos, _state.photos + 1, sizeof(_state.photos) - sizeof(_state.photos[0]));
	_state.photos[ARRAYSIZE(_state.photos) - 1] = image;
}

void Game::pdaMovie(int number) {
	if (number < 1 || number > 20)
		return;
	palette(4800 + *_res.data(0xd19c + number));
	const Common::String name = number == 1 ? "JACKNTRO.SMK" : Common::String::format("GMOV%02d.SMK", number);
	movie("PDA", name, 32, 72);
	if (number == 7) {
		palette(4801);
		movie("PDA", "GMOV08.SMK", 32, 72);
	}
}

void Game::transmit(int number) {
	Screen pda;
	if (!pda.add(_res, 4300))
		return;
	const int old = _palette;
	palette(4300);
	_sound.play(10236);
	pda.show(4331, true, _state.has(5017) ? 1 : 0);
	pda.draw(_canvas);
	drawInventory();
	_system->copyRectToScreen(_canvas.getPixels(), _canvas.pitch, 0, 0, 640, 480);
	_system->updateScreen();
	_state.transmission = number;
	_state.set(5125 + number);
	pdaMovie(number);

	// ShowTransMovie has side effects. Replaying a recording does not.
	switch (number) {
	case 4:
		addPhoto(31200);
		break;
	case 7:
		_state.set(5133);
		_state.set(5013);
		_state.set(5036);
		_sound.play(_state.has(5017) ? 10504 : 10505, Sound::kVoice);
		break;
	case 13:
		_state.set(5013, false);
		break;
	case 14:
		_state.set(5015);
		break;
	}
	palette(old);
	_dirty = true;
}

} // End of namespace CongoMac
} // End of namespace SlickRock
