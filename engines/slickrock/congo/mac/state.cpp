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

#include "slickrock/congo/mac/state.h"

#include "common/serializer.h"

namespace SlickRock {
namespace CongoMac {

void State::set(int flag, bool on) {
	if ((uint)flag >= sizeof(flags) * 8)
		return;
	if (on)
		flags[flag / 8] |= 1 << (flag & 7);
	else
		flags[flag / 8] &= ~(1 << (flag & 7));
}

int State::slot(int id) const {
	for (uint i = 0; i < ARRAYSIZE(slots); ++i)
		if (slots[i] == id)
			return i;
	return -1;
}

bool State::give(int id) {
	const int freeSlot = slot(0);
	if (id < kRaft || id > kGreyHand || slot(id) >= 0 || freeSlot < 0)
		return false;
	slots[freeSlot] = id;
	return true;
}

void State::remove(int id) {
	const int index = slot(id);
	if (index >= 0)
		slots[index] = 0;
}

bool State::sync(Common::Serializer &s) {
	uint32 tag = MKTAG('C', 'N', 'G', 'M');
	s.syncAsUint32BE(tag);
	if (tag != MKTAG('C', 'N', 'G', 'M') || !s.syncVersion(1) || s.getVersion() != 1)
		return false;
	s.syncAsSint16LE(place.area);
	s.syncAsSint16LE(place.room);
	s.syncAsSint16LE(place.dir);
	s.syncAsUint16LE(amy);
	if (amy > 17)
		return false;
	s.syncAsByte(transmission);
	s.syncAsByte(nextPhoto);
	if (transmission > 20 || nextPhoto >= ARRAYSIZE(photos))
		return false;
	s.syncAsUint16LE(recording);
	if (recording && (recording < 10000 || recording > 11000))
		return false;
	for (uint i = 0; i < ARRAYSIZE(photos); ++i) {
		uint16 &image = photos[i];
		s.syncAsUint16LE(image);
		if (image && !((image >= 31101 && image <= 31149 && image != 31143) || (image >= 31200 && image <= 31215)))
			return false;
	}
	s.syncBytes(flags, sizeof(flags));
	s.syncBytes(traps, sizeof(traps));
	for (uint i = 0; i < ARRAYSIZE(traps); ++i)
		if (traps[i] > 3)
			return false;
	for (uint i = 0; i < ARRAYSIZE(slots); ++i) {
		uint16 &id = slots[i];
		s.syncAsUint16LE(id);
		if (id && (id < kRaft || id > kGreyHand || slot(id) != (int)i))
			return false;
	}
	return !s.err();
}

} // End of namespace CongoMac
} // End of namespace SlickRock
