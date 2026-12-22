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

#include "stos/grandad2/animation.h"
#include "stos/grandad2/data.h"

namespace Stos {

namespace Grandad2 {

void Animation::enterRoom(int room) {
	// Rooms without a new period inherit the previous animation clock.
	switch (room) {
	case kRoomGents: period = 70; break;
	case kRoomFlowerBeds: period = 8; break;
	case kRoomPark: period = 217; break;
	case kRoomParkEntrance: period = 42; break;
	case kRoomPagoda: period = 38; break;
	case kRoomTicketOffice: period = 3; break;
	case kRoomWoods: period = 64; break;
	case kRoomRoadworks: period = 3; break;
	case kRoomCircus: period = 8; break;
	case kRoomMainStreet: period = 8; break;
	case kRoomSpaceship: period = 3; break;
	case kRoomVolcano: period = 8; break;
	default: break;
	}
	advance();
}

void Animation::advance() {
	// Advance before testing the new room's possibly shorter period.
	if (++phase >= period)
		phase = 0;
}

} // namespace Grandad2

} // namespace Stos
