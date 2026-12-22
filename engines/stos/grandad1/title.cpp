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

#include "stos/grandad1/game.h"

#include "stos/presenter.h"

namespace Stos {

namespace Grandad1 {

void Grandad1Game::beginTitle() {
	resetHeldInput();
	_titleMode = true;
	_titleFrame = 0;
	_titlePhase = kTitleWaitInput;
	_titleHoldTicks = 0;
	_titlePresented = false;
	_sceneDirty = false;
	// The first swap is blank. The title appears after the first restore.
	_screen.clear();
	_presenter->setPalette(_title.paletteWords());
	_presenter->submit(_screen.rawSurface());
}

void Grandad1Game::tickTitle() {
	// Restore the title one VBL after each displayed swap.
	switch (_titlePhase) {
	case kTitleWaitInput:
		if (_titleSpacePending || _fireButtons) {
			startNewGame();
			return;
		}
		_titlePhase = kTitleWaitSwap;
		break;
	case kTitleWaitSwap:
		_titlePresented = false;
		_sceneDirty = true;
		_titlePhase = kTitleWaitCopy;
		break;
	case kTitleWaitCopy:
		if (!_titlePresented)
			return;
		_screen.blitFrom(_title.surface());
		if (_titleFrame == 431) {
			_titleHoldTicks = 500;
			_titlePhase = kTitleHold;
		} else {
			_titleFrame = (_titleFrame + 1) % 521;
			_titlePhase = kTitleWaitInput;
		}
		break;
	case kTitleHold:
		if (--_titleHoldTicks == 0) {
			++_titleFrame;
			_titlePhase = kTitleWaitInput;
		}
		break;
	}
}

void Grandad1Game::renderTitle() {
	const Graphics::Surface &mask = _titleMask.surface();
	// The second block ends at the 16-pixel boundary at x = 304.
	if (_titleFrame < 130) {
		_screen.transBlitFrom(mask, Common::Rect(0, 0, 144, 200), Common::Point(160, 200 - _titleFrame));
	} else if (_titleFrame < 328) {
		_screen.transBlitFrom(mask, Common::Rect(0, _titleFrame - 130, 144, 200), Common::Point(160, 70));
		if (_titleFrame >= 200)
			_screen.transBlitFrom(mask, Common::Rect(144, 0, 304, 200), Common::Point(160, 398 - _titleFrame));
	} else {
		_screen.transBlitFrom(mask, Common::Rect(144, _titleFrame - 328, 304, 200), Common::Point(160, 70));
	}
	_titlePresented = true;
}

void Grandad1Game::startNewGame() {
	// Keep fire and Space held until their release, including through the plot.
	resetTransientUi();
	_introTick = -1;
	_music.playPsgPreset();
	_titleMode = false;
	_state.reset();
	_sceneDirty = true;
	enterRoom(true);
}

void Grandad1Game::returnToTitle() {
	resetTransientUi();
	_state.reset();
	beginTitle();
}

} // namespace Grandad1

} // namespace Stos
