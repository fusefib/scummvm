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

#include "stos/grandad2/ambient.h"
#include "stos/grandad2/data.h"
#include "stos/grandad2/maestro.h"
#include "common/random.h"
#include "common/util.h"

namespace Stos {

namespace Grandad2 {

struct AmbientProfile {
	int16 sampleA, sampleB, chanceA, chanceB, restartThreshold;
};

// -1 keeps the previous setting.
static const AmbientProfile kProfiles[] = {
	{  7,  8,   1,  4,    -1 }, // RM00
	{  5,  6,   5,  5,    -1 }, // RM01
	{  5,  6,   5,  5,    -1 }, // RM02
	{  5,  6,   5,  5,    -1 }, // RM03
	{  5,  6,   5,  5,    -1 }, // RM04
	{  5,  6,   5,  5,    -1 }, // RM05
	{ 10,  6,   2,  5,    -1 }, // RM06
	{  5,  6,   5,  5,    -1 }, // RM07
	{  5,  6,   5,  5,    -1 }, // RM08
	{  6, 12,   5,  1,    -1 }, // RM09
	{  5,  6,   5,  5,    -1 }, // RM10
	{  5,  6,   5,  5,    -1 }, // RM11
	{  8,  8,   2,  2,    -1 }, // RM12
	{  0,  0,  -1, -1,    -1 }, // RM13
	{  0,  0,  -1, -1,    -1 }, // RM14
	{  5,  6,   5,  5,    -1 }, // RM15
	{  5,  6,   5,  5,    -1 }, // RM16
	{  0,  0,  -1, -1,    -1 }, // RM17
	{  0,  0,  -1, -1,    -1 }, // RM18
	{  0,  0,  -1, -1,    -1 }, // RM19
	{ 14, 15,   3,  3,    -1 }, // RM20
	{  5,  6,   5,  5,    -1 }, // RM21
	{  5,  6,   5,  5,    -1 }, // RM22
	{  0,  0,  -1, -1,    -1 }, // RM23
	{ 17,  0, 100, -1, 10000 }, // RM24
	{  0,  0,  -1, -1,    -1 }, // RM25
	{  0,  0,  -1, -1,    -1 }, // RM26
	{ 18,  0, 100, -1, 10200 }, // RM27
	{  0,  0,  -1, -1,    -1 }, // RM28
	{  5,  6,   5,  5,    -1 }, // RM29
	{  5,  6,   5,  5,    -1 }, // RM30
	{  0,  0,  -1, -1,    -1 }, // RM31
	{  0,  0,  -1, -1,    -1 }, // RM32
	{  5,  6,   5,  5,    -1 }, // RM33
	{ 14,  0,   3, -1,    -1 }, // RM34
	{  0,  0,  -1, -1,    -1 }, // RM35
	{  8,  0,   4, -1,    -1 }, // RM36
	{  0,  0,  -1, -1,    -1 }, // RM37
};

void Ambient::reset() {
	_sampleA = _sampleB = _chanceA = _chanceB = 0;
	_restartThreshold = 0;
	_enabled = true;
	_previousPosition = 1;
}

void Ambient::enterRoom(int room) {
	if (room < 0 || room >= (int)ARRAYSIZE(kProfiles))
		return;
	const AmbientProfile &p = kProfiles[room];
	_sampleA = p.sampleA;
	_sampleB = p.sampleB;
	if (p.chanceA >= 0)
		_chanceA = p.chanceA;
	if (p.chanceB >= 0)
		_chanceB = p.chanceB;
	if (p.restartThreshold >= 0)
		_restartThreshold = p.restartThreshold;
}

void Ambient::poll(int room, MaestroSampleBank &samples, Common::RandomSource &random) {
	if (samples.position() == 2400)
		_enabled = true;
	if (_enabled) {
		const int32 position24 = samples.position();
		if (room == kRoomForest && _chanceA == 100 && position24 > _restartThreshold) {
			samples.play(_sampleA);
			_restartThreshold = random.getRandomNumber(8000) + 2000;
		} else {
			const int32 position27 = samples.position();
			if (room == kRoomTank && _chanceA == 100 && position27 > _restartThreshold) {
				samples.play(_sampleA);
				_restartThreshold = random.getRandomNumber(4000) + 6300;
			} else if (_previousPosition == samples.position()) {
				// Both rolls include 100. Sample B can replace A on the same tick.
				if (_sampleA > 0 && (int)random.getRandomNumber(100) < _chanceA)
					samples.play(_sampleA);
				if (_sampleB > 0 && (int)random.getRandomNumber(100) < _chanceB)
					samples.play(_sampleB);
			}
		}
	}
	_previousPosition = samples.position();
}

} // namespace Grandad2

} // namespace Stos
