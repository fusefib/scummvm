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

#ifndef STOS_GRANDAD2_AMBIENT_H
#define STOS_GRANDAD2_AMBIENT_H

#include "common/scummsys.h"

namespace Common {

class RandomSource;

} // namespace Common

namespace Stos {

namespace Grandad2 {

class MaestroSampleBank;

// Ambient sound follows playback position across room changes.
class Ambient {
public:
	Ambient() { reset(); }
	void reset();
	void enterRoom(int room);
	void movementSample() { _enabled = false; }
	void poll(int room, MaestroSampleBank &samples, Common::RandomSource &random);

private:
	int _sampleA, _sampleB, _chanceA, _chanceB;
	int32 _restartThreshold, _previousPosition;
	bool _enabled;
};

} // namespace Grandad2

} // namespace Stos

#endif // STOS_GRANDAD2_AMBIENT_H
