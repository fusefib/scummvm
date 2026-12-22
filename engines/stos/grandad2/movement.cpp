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

#include "common/util.h"

namespace Stos {

namespace Grandad2 {

using Grandad::kStickDown;
using Grandad::kStickLeft;
using Grandad::kStickRight;
using Grandad::kStickUp;

Common::Point Grandad2Game::project(int x, int y) {
	return Common::Point(80 - y * 10 + x * (y + 8), y * 5 + 80);
}

void Grandad2Game::startRoomPresentation() {
	_ambient.enterRoom(_state.currentRoom);
	_animation.enterRoom(_state.currentRoom);
	_animationVbl = 0;
	const Common::Point pos = project(_state.cursorGridX, _state.cursorGridY);
	_spriteX = pos.x;
	_spriteY = pos.y;
	_spriteFrame = _state.wheelchairFrame;
	_spriteDepth = _state.cursorGridY;
}

void Grandad2Game::faceDirection(byte stick) {
	const int y = _state.cursorGridY;
	if (!_keepArrivalFrame) {
		// Down precedes up here, unlike the movement order below.
		if (stick & kStickRight)
			_state.wheelchairFrame = Grandad::frameFor(Grandad::kDirRight, y);
		if (stick & kStickLeft)
			_state.wheelchairFrame = Grandad::frameFor(Grandad::kDirLeft, y);
		if (stick & kStickDown)
			_state.wheelchairFrame = Grandad::frameFor(Grandad::kDirDown, y);
		if (stick & kStickUp)
			_state.wheelchairFrame = Grandad::frameFor(Grandad::kDirUp, y);
	}
	_keepArrivalFrame = false;
	if (((stick & kStickUp) && !_state.hotspotAt(_state.cursorGridX, y - 1)) ||
	    ((stick & kStickDown) && !_state.hotspotAt(_state.cursorGridX, y + 1))) {
		if (stick & kStickRight)
			_state.wheelchairFrame = Grandad::frameFor(Grandad::kDirRight, y);
		if (stick & kStickLeft)
			_state.wheelchairFrame = Grandad::frameFor(Grandad::kDirLeft, y);
	}
}

struct Step {
	Grandad::Direction direction;
	byte bit, portal;
	int dx, dy;
};

static const Step kSteps[] = {
	{Grandad::kDirRight, kStickRight, 61,  1,  0},
	{Grandad::kDirLeft,  kStickLeft,  63, -1,  0},
	{Grandad::kDirUp,    kStickUp,    60,  0, -1},
	{Grandad::kDirDown,  kStickDown,  62,  0,  1}
};

bool Grandad2Game::pollMovement() {
	const byte stick = heldDirections();
	Common::Point pos = project(_state.cursorGridX, _state.cursorGridY);
	if (_spriteX > 0) {
		// Halving the distance keeps the original one-pixel remainder.
		pos.x = _spriteX + (pos.x - _spriteX) / 2;
		pos.y = _spriteY + (pos.y - _spriteY) / 2;
	}
	faceDirection(stick);

	// Depth and chair position are displayed before the grid advances.
	_sceneDirty = _spriteX != pos.x || _spriteY != pos.y || _spriteFrame != _state.wheelchairFrame ||
	              _spriteDepth != _state.cursorGridY;
	_spriteX = pos.x;
	_spriteY = pos.y;
	_spriteFrame = _state.wheelchairFrame;
	_spriteDepth = _state.cursorGridY;

	for (uint i = 0; i < ARRAYSIZE(kSteps); ++i) {
		const Step &step = kSteps[i];
		if (!(stick & step.bit))
			continue;
		const int facing = _state.wheelchairFrame - Grandad::frameFor(step.direction, 0);
		if (stick == step.bit && facing >= 0 && facing < State::kGridHeight &&
		    _state.hotspotAt(_state.cursorGridX, _state.cursorGridY) == step.portal) {
			_state.syncTargetCode();
			_keepArrivalFrame = true;
			dispatchExit(step.direction);
			return false;
		}
		const int x = _state.cursorGridX + step.dx;
		const int y = _state.cursorGridY + step.dy;
		if (!_state.hotspotAt(x, y))
			continue;
		_state.cursorGridX = x;
		_state.cursorGridY = y;
		_state.wheelchairFrame = Grandad::frameFor(step.direction, y);
		_sceneDirty = true;
		if (_state.engineOn) {
			_samples.play(4);
			_ambient.movementSample();
		}
	}
	_state.syncTargetCode();
	return true;
}

} // namespace Grandad2

} // namespace Stos
