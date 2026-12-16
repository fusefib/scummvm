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

#ifndef EARTHRISE_WINTER_SCORE_H
#define EARTHRISE_WINTER_SCORE_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Earthrise {

// The initial rest is the last Pascal string needed from the SOL image.
static const uint16 kWinterRestOffset = 0x2B89;
static const byte kWinterRestLength = 4;
static const uint kWinterSolCodeLength = kWinterRestOffset + 1 + kWinterRestLength;

bool buildWinterVoiceNotation(const Common::Array<byte> &solCode,
		Common::String voices[3]);

} // End of namespace Earthrise

#endif // EARTHRISE_WINTER_SCORE_H
