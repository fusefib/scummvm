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

#ifndef STOS_GRANDAD2_TITLE_H
#define STOS_GRANDAD2_TITLE_H

#include "common/util.h"

namespace Stos {

namespace Grandad2 {

// Picture and music begin fading together but finish independently.
struct TitleSequence {
	enum { kFullVolume = 63 };

	int wait;
	int volume;
	int fadeTick;
	uint16 palette[16];

	TitleSequence() : wait(50), volume(-1), fadeTick(-1) {}

	void press(const uint16 *colors, bool playing) {
		if (fadeTick >= 0) {
			// A second fresh press skips both fades.
			fadeTick = 21;
			volume = -1;
			return;
		}
		fadeTick = 0;
		volume = playing ? kFullVolume : -1;
		for (uint i = 0; i < ARRAYSIZE(palette); ++i)
			palette[i] = colors[i] & 0x777;
	}
};

} // namespace Grandad2

} // namespace Stos

#endif
