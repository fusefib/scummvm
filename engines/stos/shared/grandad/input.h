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

#ifndef STOS_SHARED_GRANDAD_INPUT_H
#define STOS_SHARED_GRANDAD_INPUT_H

#include "common/keyboard.h"

namespace Stos {

namespace Grandad {

enum Direction {
	kDirRight,
	kDirLeft,
	kDirUp,
	kDirDown
};

inline int frameFor(Direction direction, int gridY) {
	switch (direction) {
	case kDirDown:  return gridY + 1;
	case kDirUp:    return gridY + 10;
	case kDirRight: return gridY + 19;
	case kDirLeft:  return gridY + 28;
	}
	return 1;
}

enum Stick {
	kStickUp    = 1,
	kStickDown  = 2,
	kStickLeft  = 4,
	kStickRight = 8
};

inline uint16 keypadBit(Common::KeyCode key) {
	// Keep diagonals independent of separately held cardinal keys.
	if (key < Common::KEYCODE_KP1 || key > Common::KEYCODE_KP9 || key == Common::KEYCODE_KP5)
		return 0;
	return 1 << (key - Common::KEYCODE_KP1);
}

inline byte directions(uint16 keys, byte stick = 0) {
	if (keys & ((1 << 0) | (1 << 3) | (1 << 6)))
		stick |= kStickLeft;
	if (keys & ((1 << 2) | (1 << 5) | (1 << 8)))
		stick |= kStickRight;
	if (keys & ((1 << 6) | (1 << 7) | (1 << 8)))
		stick |= kStickUp;
	if (keys & ((1 << 0) | (1 << 1) | (1 << 2)))
		stick |= kStickDown;

	// Resolve opposite directions only after combining all held inputs.
	if ((stick & kStickLeft) && (stick & kStickRight))
		stick &= ~(kStickLeft | kStickRight);
	if ((stick & kStickUp) && (stick & kStickDown))
		stick &= ~(kStickUp | kStickDown);
	return stick;
}

} // namespace Grandad

} // namespace Stos

#endif
