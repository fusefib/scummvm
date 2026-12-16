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

#ifndef EARTHRISE_RANDOM_H
#define EARTHRISE_RANDOM_H

#include "common/scummsys.h"

namespace Earthrise {

/** Pack the DOS system-time registers consumed by SYSTEM.RANDOMIZE. */
uint32 packDosRandomSeed(byte hour, byte minute, byte second, byte hundredths);

uint32 turboRandomStep(uint32 seed);
uint16 turboRandom(uint32 &seed, uint16 limit);

// Random-without-argument advances the same 32-bit stream and returns the
// fraction seed / 2^32. Integer scaling and truncation take its high product.
uint16 turboRandomRealScaled(uint32 &seed, uint16 scale);
uint16 turboRandomRealDecile(uint32 &seed);
bool turboRandomRealBelowHalf(uint32 &seed);

} // End of namespace Earthrise

#endif // EARTHRISE_RANDOM_H
