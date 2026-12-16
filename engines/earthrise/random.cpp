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

#include "earthrise/random.h"

namespace Earthrise {

uint32 packDosRandomSeed(byte hour, byte minute, byte second, byte hundredths) {
	const uint16 cx = ((uint16)hour << 8) | minute;
	const uint16 dx = ((uint16)second << 8) | hundredths;
	return ((uint32)dx << 16) | cx;
}

uint32 turboRandomStep(uint32 seed) { return seed * 0x08088405U + 1U; }

// SYSTEM:1105 calls the 1154 seed step before testing the bound, even for zero.
uint16 turboRandom(uint32 &seed, uint16 limit) {
	seed = turboRandomStep(seed);
	if (!limit)
		return 0;
	return (uint16)(((seed >> 16) & 0xFFFFU) % limit);
}

uint16 turboRandomRealScaled(uint32 &seed, uint16 scale) {
	seed = turboRandomStep(seed);
	return (uint16)(((uint64)seed * scale) >> 32);
}

uint16 turboRandomRealDecile(uint32 &seed) {
	return turboRandomRealScaled(seed, 10);
}

bool turboRandomRealBelowHalf(uint32 &seed) {
	seed = turboRandomStep(seed);
	return seed < 0x80000000U;
}

} // End of namespace Earthrise
