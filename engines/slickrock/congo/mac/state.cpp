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

#include "slickrock/congo/mac/state.h"

#include "common/random.h"
#include "common/serializer.h"

namespace SlickRock {
namespace CongoMac {

void Gong::ring(uint32 now) {
	if (!expiresAt)
		expiresAt = now + 20000;
}

Gong::Result Gong::check(uint32 now, const Location &place, bool doorOpen) {
	// Entering 35 north during the pursuit triggers the attack early.
	const bool dock = place.room == 35 && place.dir == kNorth;
	if (!expiresAt || (!dock && (int32)(now - expiresAt) < 0))
		return kWaiting;
	expiresAt = 0;
	// CODE 6, cGreatHall message 1044. Grey follows the player
	// between rooms. Facing north in 32 gives Jack a chance to
	// close the door on him.
	if (dock)
		return kAmbush;
	if (place.room == 32 && doorOpen)
		return place.dir == kNorth ? kDoor : kAmbush;
	if (place.room == 34)
		return place.dir == kEast ? kAtGong : kAmbush;
	return kGone;
}

void Analyzer::open(uint32 now) {
	sample = 0;
	verified = warned = false;
	remindAt = now + 60000;
}

void Analyzer::insert(int item, uint32 now) {
	sample = item;
	if (item == kDiamond) {
		verified = true;
		// CODE 7 starts the next reminder when the secure light
		// starts blinking, half a second after the test.
		closeAt = now + 15000;
		remindAt = now + 500 + 60000;
	}
}

void Flight::start(int sample, uint32 now) {
	outcome = kAiming;
	leftDiamond = sample == kDiamond;
	// The helicopter approach runs inside this limit (CODE 7, 57 west).
	expiresAt = now + (leftDiamond ? 90000 : 60000);
}

bool Flight::shoot(int target, int weapon) {
	if (outcome != kAiming)
		return false;
	if (target == 5713 && (weapon == kLaserDiamond || weapon == kLaserReady))
		outcome = kHitHelicopter;
	else if (target == 5712 && weapon == kLaserReady)
		outcome = kHitSatellite;
	else
		return false;
	return true;
}

bool Flight::expire(uint32 now) {
	if (outcome != kAiming || (int32)(now - expiresAt) < 0)
		return false;
	outcome = leftDiamond ? kLostDiamond : kTooLate;
	return true;
}

void State::set(int flag, bool on) {
	if ((uint)flag >= sizeof(flags) * 8)
		return;
	if (on)
		flags[flag / 8] |= 1 << (flag & 7);
	else
		flags[flag / 8] &= ~(1 << (flag & 7));
}

int State::slot(int id) const {
	for (uint i = 0; i < ARRAYSIZE(slots); ++i)
		if (slots[i] == id)
			return i;
	return -1;
}

bool State::give(int id) {
	const int freeSlot = slot(0);
	if (id < kRaft || id > kGreyHand || slot(id) >= 0 || freeSlot < 0)
		return false;
	slots[freeSlot] = id;
	return true;
}

void State::remove(int id) {
	const int index = slot(id);
	if (index >= 0)
		slots[index] = 0;
}

// CODE 2, PlayRandomHelpMovie and MinesMovies. The first draw chooses
// whether to try a clue. If that fails the second draw is independent.
int State::selectHint(Common::RandomSource &random) {
	if (place.area == kEnd || (place.area == kHall && has(5019)) ||
			(place.area == kZinj && has(5132) && !has(2017) && has(5036)))
		return 80;

	if (++helpRequests < 3) {
		int movie;
		do {
			movie = random.getRandomNumberRng(20, 33);
		} while (movie == 29);
		return movie;
	}
	if (helpRequests >= 6)
		return 80;

	const int roll = random.getRandomNumberRng(1, 100);
	if (place.area == kJungle)
		return roll <= 10 ? random.getRandomNumberRng(50, 55) : random.getRandomNumberRng(35, 50);

	if (place.area == kZinj) {
		if (roll < 35) {
			if (zinjClues >= 3)
				return random.getRandomNumberRng(50, 55);
			const int movie = random.getRandomNumberRng(64, 66);
			// The disc has no GHMOV64. An inapplicable clue gets
			// the same no-host reply without consuming a clue.
			if ((movie == 65 && has(2)) || (movie == 66 && has(5039))) {
				++zinjClues;
				return movie;
			}
			return 80;
		}
		if (random.getRandomNumberRng(1, 100) < 75)
			return random.getRandomNumberRng(35, 50);
		const int movie = random.getRandomNumberRng(61, 62);
		return movie == 61 && has(5132) ? 80 : movie;
	}

	if (roll < 30) {
		if (mineClues >= 4)
			return random.getRandomNumberRng(50, 55);
		const int movie = random.getRandomNumberRng(70, 74);
		if ((movie == 70 && (place.area == kMaze || !has(5045))) ||
				(movie == 71 && !has(5088) && has(5111)) ||
				(movie == 72 && has(5070) && !has(5116)) ||
				(movie == 73 && has(5050) && !has(5085)) ||
				(movie == 74 && has(5052) && has(5053) && !has(5044))) {
			++mineClues;
			return movie;
		}
		return 80;
	}
	if (random.getRandomNumberRng(1, 100) < 75)
		return random.getRandomNumberRng(35, 50);
	const int movie = random.getRandomNumberRng(68, 69);
	return !has(5053) && (movie == 69) == has(5045) ? movie : 80;
}

bool State::sync(Common::Serializer &s) {
	uint32 tag = MKTAG('C', 'N', 'G', 'M');
	s.syncAsUint32BE(tag);
	if (tag != MKTAG('C', 'N', 'G', 'M') || !s.syncVersion(3) || s.getVersion() < 1)
		return false;
	s.syncAsSint16LE(place.area);
	s.syncAsSint16LE(place.room);
	s.syncAsSint16LE(place.dir);
	s.syncAsUint16LE(amy);
	if (amy > 17)
		return false;
	s.syncAsByte(transmission);
	s.syncAsByte(nextPhoto);
	if (transmission > 20 || nextPhoto >= ARRAYSIZE(photos))
		return false;
	s.syncAsUint16LE(recording);
	if (recording && (recording < 10000 || recording > 11000))
		return false;
	for (uint i = 0; i < ARRAYSIZE(photos); ++i) {
		uint16 &image = photos[i];
		s.syncAsUint16LE(image);
		if (image && !((image >= 31101 && image <= 31149 && image != 31143) || (image >= 31200 && image <= 31215)))
			return false;
	}
	s.syncBytes(flags, sizeof(flags));
	s.syncBytes(traps, sizeof(traps));
	for (uint i = 0; i < ARRAYSIZE(traps); ++i)
		if (traps[i] > 3)
			return false;
	for (uint i = 0; i < ARRAYSIZE(slots); ++i) {
		uint16 &id = slots[i];
		s.syncAsUint16LE(id);
		if (id && (id < kRaft || id > kGreyHand || slot(id) != (int)i))
			return false;
	}
	s.syncAsUint16LE(helpRequests, 2);
	s.syncAsByte(zinjClues, 2);
	s.syncAsByte(mineClues, 2);
	s.syncAsByte(lastHint, 2);
	s.syncAsByte(map, 3);
	s.syncAsByte(tracker, 3);
	s.syncAsByte(homingMap, 3);
	s.syncAsByte(homingRoom, 3);
	if (s.getVersion() < 3)
		tracker = 1;
	if (map > 4 || tracker > 3 || homingMap > 5 || homingRoom > (homingMap == 5 ? 22 : 47))
		return false;
	if (zinjClues > 3 || mineClues > 4 || (lastHint && !((lastHint >= 20 && lastHint <= 55) ||
			lastHint == 61 || lastHint == 62 || lastHint == 65 || lastHint == 66 ||
			(lastHint >= 68 && lastHint <= 74) || lastHint == 80)))
		return false;
	return !s.err();
}

} // End of namespace CongoMac
} // End of namespace SlickRock
