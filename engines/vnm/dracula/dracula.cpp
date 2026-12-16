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

#include "vnm/dracula/dracula.h"

namespace VNM {

namespace Dracula {

GameState::GameState() : minutes(520260), pendingScene(-1), inSlot(0), pendingJournal(-1) {
	memset(flags, 0, sizeof(flags));
}

void GameState::enterHome() {
	// DOS 1.0, location zero. The pen commits the journal entry later.
	if (minutes >= 520260 && !flags[0]) {
		flags[0] = true;
		pendingScene = 0;
		inSlot = 5;
		pendingJournal = 4;
	}
}

} // End of namespace Dracula

} // End of namespace VNM
