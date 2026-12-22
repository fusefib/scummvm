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

#ifndef STOS_GRANDAD1_MAZE_DATA_H
#define STOS_GRANDAD1_MAZE_DATA_H

#include "stos/grandad1/data.h"
#include "stos/grandad1/text.h"

namespace Stos {

namespace Grandad1 {

enum MazeOpening {
	kMazeOpenLeft  = 1,
	kMazeOpenRight = 2,
	kMazeOpenUp    = 4,
	kMazeOpenDown  = 8
};

extern const byte kMazeVariants[kMazeHeight][kMazeWidth];

struct Barrel {
	byte x, y;
	byte item;
	TextId description;
};

bool mazeVariantOpens(byte variant, byte opening);
const Barrel *findBarrel(int x, int y);

} // namespace Grandad1

} // namespace Stos

#endif // STOS_GRANDAD1_MAZE_DATA_H
