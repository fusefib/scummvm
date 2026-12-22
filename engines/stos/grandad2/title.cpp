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

#include "stos/grandad2/game.h"
#include "stos/presenter.h"

#include "common/util.h"

namespace Stos {

namespace Grandad2 {

void Grandad2Game::tickTitle() {
	if (_opening.fadeTick < 0) {
		if (_opening.wait && --_opening.wait == 0)
			_music.play(1);
		return;
	}
	if (_opening.fadeTick == 21 && _opening.volume < 0) {
		finishTitle();
		return;
	}

	// Each Atari color component falls one level every three ticks.
	if (_opening.fadeTick < 21 && ++_opening.fadeTick % 3 == 0) {
		for (uint i = 0; i < ARRAYSIZE(_opening.palette); ++i) {
			uint16 &color = _opening.palette[i];
			for (int shift = 0; shift <= 8; shift += 4)
				if (color & (7 << shift))
					color -= 1 << shift;
		}
		_presenter->setPalette(_opening.palette);
	}
	if (_opening.volume >= 0) {
		_music.setVolume(_opening.volume * Audio::Mixer::kMaxChannelVolume / TitleSequence::kFullVolume);
		--_opening.volume;
	}
}

void Grandad2Game::finishTitle() {
	// Keep the title press out of the verb menu until it is released.
	const byte held = _heldConfirmButtons;
	startNewGame();
	if (_fatalMode)
		_presenter->setPalette(_title.paletteWords());
	_heldConfirmButtons = held;
	_awaitConfirmRelease = held != 0;
}

void Grandad2Game::startNewGame() {
	if (_fatalMode) {
		_state.reset();
		_samples.stop();
		_ambient.reset();
		_animation.reset();
	}
	resetTransientUi();
	_titleMode = false;
	_music.stop();
	_keepArrivalFrame = true;
	_sceneDirty = true;
	enterCurrentRoom(true);
}

} // namespace Grandad2

} // namespace Stos
