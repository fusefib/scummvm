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

#ifndef STOS_SHARED_GRANDAD_INVENTORY_H
#define STOS_SHARED_GRANDAD_INVENTORY_H

#include "common/algorithm.h"

namespace Stos {

namespace Grandad {

struct Inventory {
	enum { kSlots = 21 };
	byte slots[kSlots];

	bool contains(byte item) const {
		return item && Common::find(slots, slots + kSlots, item) != slots + kSlots;
	}

	void sort() {
		Common::sort(slots, slots + kSlots);
	}

	void add(byte item) {
		if (!item || contains(item))
			return;
		slots[0] = item;
		sort();
	}

	void remove(byte item) {
		byte *slot = Common::find(slots, slots + kSlots, item);
		if (slot == slots + kSlots)
			return;
		*slot = 0;
		sort();
	}
};

} // namespace Grandad

} // namespace Stos

#endif
