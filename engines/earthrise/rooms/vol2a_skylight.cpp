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

#include "earthrise/earthrise.h"
#include "earthrise/random.h"
#include "common/util.h"

// ROOM21 skylight inspection and breaking the glass with the hammer.

namespace Earthrise {

bool Route::skylightCommand(const ParsedCommand &parsed) {
	const bool broken = _state.flags[kFlagSkylightBroken];
	if (parsed.matchesExactly("LOOK")) {
		const GameTextId detail = broken ? kTextRoom21LookBrokenFourth : kTextRoom21LookIntactFourth;
		return _host.readRoomPassage(kTextRoom21LookPrefixFirst, 3) &&
				_host.appendRoomPassage(detail, broken ? 3 : 2) &&
				_host.appendRoomPassage(kTextRoom21LookSuffixFirst, 4) && waitOverRoomWork(0, false);
	}
	const bool glass = parsed.matches("SKYLIGHT");
	if (glass && parsed.matches("LOOK"))
		return broken ? sayOverRoomWork(kTextRoom21SkylightBrokenFirst, 6) : sayOverRoomWork(kTextRoom21SkylightIntactFirst, 5);
	if (glass && parsed.matches("BREAK")) {
		if (!parsed.matches("HAMMER"))
			return sayOverRoomWork(kTextRoom21HammerNotNamedFirst, 4);
		if (broken)
			return sayOverRoomWork(kTextRoom21AlreadyBrokenFirst, 3);
		if (!_state.inventory[kInventoryHammer])
			return sayOverRoomWork(kTextRoom21HammerMissing);
		if (_state.character.y < 100)
			return sayOverRoomWork(kTextRoom21TooFar);
		return smashSkylight();
	}
	if (parsed.matches("LOOK GARDEN"))
		return broken ? sayOverRoomWork(kTextRoom21GardenBrokenFirst, 4) : sayOverRoomWork(kTextRoom21GardenIntactFirst, 3);
	return commonCommand(parsed);
}

bool Route::showSkylightCrack(const IconData &frame, uint delay) {
	copy(_room.pixels, _work, 48, 85, 34, 45);
	if (!draw(_work, frame, 57, 102))
		return false;
	copy(_work, _live, 48, 85, 34, 45);
	return _host.roomHold(delay);
}

bool Route::smashSkylight() {
	const int x = _state.character.x, y = _state.character.y;
	if (x >= 160 || y >= 200)
		return false;
	if (!walkManually(x < 57 ? kDirectionRight : kDirectionLeft, MAX(1, ABS(x - 57))) ||
			!walkManually(kDirectionUp, MAX(1, y - 100)))
		return false;
	{
		const char *archive = roomResourceArchive(21);
		IconData cracks[10];
		IconData collapse[5];
		if (!loadFrames(archive, "R21X", cracks, ARRAYSIZE(cracks)) ||
				!loadFrames(archive, "R21C", collapse, 2))
			return false;
		if (!sayOverRoomWork(kTextRoom21IntroFirst, 4, 1))
			return false;
		for (uint i = 0; i < 5; ++i)
			if (!showSkylightCrack(cracks[i], 200))
				return false;
		for (uint cycle = 1; cycle <= 5; ++cycle) {
			for (uint i = 5; i < 10; ++i) {
				if (i == 9 && cycle == 3 && !draw(_room.pixels, collapse[0], 61, 112))
					return false;
				if (i == 9 && cycle == 5 && !draw(_room.pixels, collapse[1], 56, 105))
					return false;
				if (!showSkylightCrack(cracks[i], 80))
					return false;
			}
			for (int i = 8; i >= 5; --i)
				if (!showSkylightCrack(cracks[i], 80))
					return false;
		}
		if (!sayOverRoomWork(kTextRoom21CrackedFirst, 2, 1))
			return false;
		if (!loadFrames(archive, "R21C", collapse + 2, ARRAYSIZE(collapse) - 2, 3))
			return false;
		for (int i = 4; i >= 0; --i)
			if (!showSkylightCrack(cracks[i], 150))
				return false;
		if (!walkManually(kDirectionDown, 21) || !draw(_live, collapse[2], 53, 94) ||
				!walkManually(kDirectionLeft, 24) || !draw(_live, collapse[3], 43, 93) ||
				!walkManually(kDirectionLeft, 24) || !walkManually(kDirectionRight, 1) || !draw(_live, collapse[4], 35, 94))
			return false;
	}
	return scatterSkylightGlass();
}

namespace {

const int64 kUnit = INT64_C(1) << 48;
const int64 kShardDX[] = {
	INT64_C(-250199979298304), INT64_C(-218924981885952), INT64_C(-187649984473600),
	INT64_C(-156374987061504), INT64_C(-125099989649152), INT64_C(-93824992236800),
	INT64_C(-62549994824704), INT64_C(-31274997412352), 0,
	INT64_C(31274997412352), INT64_C(62549994824704), INT64_C(93824992237056),
	INT64_C(125099989649408), INT64_C(156374987061248), INT64_C(187649984473600),
	INT64_C(218924981885952), INT64_C(250199979298304), INT64_C(281474976710656)
};
const byte kShardStarts[][2] = {
	{49, 100}, {52, 98}, {52, 103}, {56, 100}, {59, 99}, {60, 104}, {63, 99}, {63, 104}, {66, 104},
	{67, 98}, {69, 107}, {71, 99}, {75, 98}, {76, 102}, {79, 102}, {82, 101}, {85, 100}, {88, 101}
};

// Shard positions have 48 fractional bits. Each Pascal Real store rounds
// the result to a 40-bit significand, which affects the next drawn pixel.
int64 roundShardValue(int64 value) {
	const uint64 magnitude = value < 0 ? (uint64)-value : (uint64)value;
	uint shift = 0;
	for (uint64 high = magnitude >> 40; high; high >>= 1)
		++shift;
	if (!shift)
		return value;
	uint64 rounded = magnitude >> shift;
	const uint64 half = UINT64_C(1) << (shift - 1);
	const uint64 remainder = magnitude & (2 * half - 1);
	if (remainder > half || (remainder == half && (rounded & 1)))
		++rounded;
	return value < 0 ? -(int64)(rounded << shift) : (int64)(rounded << shift);
}

struct GlassShard {
	int64 x, y;
	int64 dy;
	int64 phase, spin;
};

} // End of anonymous namespace

bool Route::scatterSkylightGlass() {
	const char *archive = roomResourceArchive(21);
	IconData sprites[12];
	IconData hole;
	for (uint i = 0; i < ARRAYSIZE(sprites); ++i) {
		const Common::String name = Common::String::format("SHAT%c%u", 'A' + (int)i / 4, i % 4 + 1);
		if (!_resources.loadIcon(archive, name, sprites[i]))
			return false;
	}
	GlassShard shards[ARRAYSIZE(kShardStarts)];
	uint32 &seed = _state.randomSeed;
	seed = _host.sampleSeed();
	for (uint i = 0; i < ARRAYSIZE(shards); ++i) {
		GlassShard &s = shards[i];
		s.x = kShardStarts[i][0] * kUnit;
		s.y = kShardStarts[i][1] * kUnit;
		seed = turboRandomStep(seed);
		s.dy = roundShardValue(((int64)seed << 16) - 3 * kUnit);
		s.phase = turboRandomRealScaled(seed, 4) * kUnit;
		seed = turboRandomStep(seed);
		s.spin = roundShardValue(((int64)seed << 16) + INT64_C(56294995342144)); // Real 0.2
	}
	if (!_resources.loadIcon(archive, "R21O1", hole) || !draw(_room.pixels, hole, 31, 90))
		return false;
	copy(_room.pixels, _work, 30, 89, 81, 46);
	for (uint i = 0; i < ARRAYSIZE(shards); ++i) {
		const int sprite = 4 * ((i + 1) % 3) + shards[i].phase / kUnit;
		if (!draw(_work, sprites[sprite], kShardStarts[i][0], kShardStarts[i][1]))
			return false;
	}
	copy(_work, _live, 30, 89, 81, 46);
	copy(_room.pixels, _work, 30, 89, 81, 46);
	bool active;
	do {
		_host.present();
		if (!_host.collectRoomKeys())
			return false;
		active = false;
		for (uint i = 0; i < ARRAYSIZE(shards); ++i) {
			GlassShard &s = shards[i];
			if (s.y <= 0)
				continue;
			copy(_work, _live, s.x / kUnit, s.y / kUnit, 6, 12);
			s.x = roundShardValue(s.x + kShardDX[i]);
			s.y = roundShardValue(s.y + s.dy);
			s.phase = roundShardValue(s.phase + s.spin);
			if (s.phase >= 4 * kUnit)
				s.phase = roundShardValue(s.phase - 4 * kUnit);
			if (s.x < 0 || s.x > 172 * kUnit)
				s.y = -kUnit;
			if (s.y > 0) {
				const int sprite = 4 * ((i + 1) % 3) + s.phase / kUnit;
				if (!draw(_live, sprites[sprite], s.x / kUnit, s.y / kUnit))
					return false;
				active = true;
			}
		}
	} while (active);
	_state.flags[kFlagSkylightBroken] = true;
	scoreOnce(20, kScoreBreakSkylight);
	return true;
}

} // End of namespace Earthrise
