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

namespace Stos {

namespace Grandad2 {

void Grandad2Game::loseCamera(TextId message) {
	captureSceneBackdrop();
	_state.inventory.remove(kItemCamera);
	_state.cameraExposures = 20;
	_state.score -= 5;

	// Only the tourist's cells change until both messages are dismissed.
	for (int x = 0; x < State::kGridWidth; ++x) {
		for (int y = 0; y < State::kGridHeight; ++y) {
			if (_state.roomHotspotGrid[kRoomPagoda][x][y] == 3) {
				_state.roomHotspotGrid[kRoomPagoda][x][y] = 2;
				_state.currentHotspotGrid[x][y] = 2;
			}
		}
	}

	rewindTo(message, kRoomPagoda, 9, 6, Grandad::kDirLeft);
}

void Grandad2Game::rewindTo(TextId message, RoomId room, int x, int y, Grandad::Direction facing) {
	_state.currentRoom = room;
	_state.cursorGridX = x;
	_state.cursorGridY = y;
	_state.wheelchairFrame = Grandad::frameFor(facing, y);

	clearMovementInput();
	_panel = kFatalMessage;
	_modalPresented = false;
	_awaitConfirmRelease = false;
	_message = _text[message];
	_sceneDirty = true;
}

void Grandad2Game::advanceRecovery() {
	if (_panel == kFatalMessage) {
		_panel = kRewindMessage;
		_message = _text[kTextRewind];
	} else {
		_panel = kWalking;
		_awaitConfirmRelease = true;
		_message.clear();
		enterCurrentRoom();
	}
}

} // namespace Grandad2

} // namespace Stos
