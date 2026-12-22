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

#include "stos/grandad1/maze_data.h"

#include "common/util.h"

namespace Stos {

namespace Grandad1 {

const byte kMazeVariants[kMazeHeight][kMazeWidth] = {
	{  8,  4,  4,  4,  9,  8,  4,  4,  4,  9,  8,  9,  3},
	{  5,  2, 10,  0,  7,  6,  8,  4,  9,  1,  5,  5,  5},
	{ 13,  4, 11,  3,  2,  9,  5,  3,  5,  8, 12, 12, 11},
	{ 14,  4, 12, 12,  9, 13,  6,  5,  7, 12,  4,  9,  5},
	{ 13, 10, 10,  4,  6,  5,  2, 12, 10,  4,  9,  1,  5},
	{  5,  5,  7,  4,  9,  7,  4,  9,  7,  9,  7,  0,  5},
	{ 13,  6,  8,  9,  7,  4,  0,  7,  9,  5,  8,  4, 11},
	{ 13, 10, 12, 12,  4,  4,  0,  2, 12, 11,  5,  8, 11},
	{  5,  7, 10, 10,  0,  8, 10,  4,  4,  6,  5,  7,  6},
	{  7,  4,  6,  7,  4, 12,  6,  2,  4,  4, 12,  4,  0},
};

static const byte kMazeVariantOpenMask[] = {
	1, 4, 2, 8, 3, 12, 5, 6, 10, 9, 11, 13, 7, 14, 15
};

bool mazeVariantOpens(byte variant, byte opening) {
	return variant < ARRAYSIZE(kMazeVariantOpenMask) && (kMazeVariantOpenMask[variant] & opening) != 0;
}

static const Barrel kBarrels[] = {
	{ 9, 1, kItemTorch,     kTextTorchInBarrel},
	{11, 4, kItemKnife,     kTextKnifeInBarrel},
	{ 6, 6, kItemHandDrill, kTextDrillInBarrel},
	{ 7, 9, kItemPliers,    kTextPliersInBarrel},
	{11, 5, kItemBattery,   kTextBatteryInBarrel},
	{ 1, 1, kItemNone,      kTextEmptyBarrel},
	{ 3, 1, kItemNone,      kTextEmptyBarrel},
	{ 4, 2, kItemNone,      kTextEmptyBarrel},
	{ 6, 4, kItemNone,      kTextEmptyBarrel},
	{ 6, 7, kItemNone,      kTextEmptyBarrel},
	{ 7, 7, kItemNone,      kTextEmptyBarrel},
	{ 4, 8, kItemNone,      kTextEmptyBarrel},
	{12, 9, kItemNone,      kTextEmptyBarrel}
};

const Barrel *findBarrel(int x, int y) {
	for (uint i = 0; i < ARRAYSIZE(kBarrels); ++i) {
		if (kBarrels[i].x == x && kBarrels[i].y == y)
			return &kBarrels[i];
	}
	return nullptr;
}

} // namespace Grandad1

} // namespace Stos
