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

// The operator interrupts the first confirmed verb, never a movement.
bool Grandad2Game::checkAdmission() {
	if (_state.currentRoom != kRoomControl)
		return true;
	if (!_state.inventory.contains(kItemStaffBadge)) {
		say(kTextNoBadge, kNoBadgeMessage);
		return false;
	}
	if (_state.roomHotspotGrid[kRoomControl][17][6] == 2) {
		// Keep the operator in the backdrop until the greeting is dismissed.
		say(kTextOperator);
		_state.replaceHotspotCode(2, 1);
		return false;
	}
	return true;
}

void Grandad2Game::resolveTextEntry(const Common::String &value) {
	if (_state.currentRoom != kRoomControl)
		return;

	if (_panel == kUserCode) {
		if (value != "4993")
			return shortMessage(kTextUnknownUser);
		_userCode = value;
		return beginTextEntry(kCommandCode);
	}

	if (value != "2971")
		return shortMessage(kTextUnknownCommand);

	// The command opens the adjacent tunnel and switches off this terminal.
	_state.fillRoomRect(kRoomPrehistoric, 20, 6, 20, 6, 61);
	_state.replaceHotspotCode(4, 5);
	_state.score += 20;
	shortMessage(kTextTunnelOpen);
}

} // namespace Grandad2

} // namespace Stos
