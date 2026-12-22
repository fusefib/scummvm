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

#ifndef STOS_GRANDAD2_ANIMATION_H
#define STOS_GRANDAD2_ANIMATION_H

#include "common/scummsys.h"

namespace Stos {

namespace Grandad2 {

// The cycle continues across rooms and is independent of saved puzzle state.
struct Animation {
	uint16 phase;
	uint16 period;

	Animation() : phase(0), period(8) {}
	void reset() { phase = 0; period = 8; }
	void enterRoom(int room);
	void advance();
};

} // namespace Grandad2

} // namespace Stos

#endif // STOS_GRANDAD2_ANIMATION_H
