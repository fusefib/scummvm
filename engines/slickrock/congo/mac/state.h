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

#ifndef SLICKROCK_CONGO_MAC_STATE_H
#define SLICKROCK_CONGO_MAC_STATE_H

#include "common/scummsys.h"

namespace Common {
class RandomSource;
class Serializer;
}

namespace SlickRock {
namespace CongoMac {

enum Area { kJungle, kZinj, kMaze, kHall, kEnd };
enum Direction { kNorth, kEast, kSouth, kWest };
enum InventoryID {
	kRaft = 4151, kCamera, kDart, kPoisonDart, kBlowgun, kIdol, kTwoClips, kClip, kChip,
	kMic, kMug, kStake, kRemote, kStone1, kStone2, kStone3, kStone4, kStone5, kStone6,
	kBentStick, kHook, kRopeStick, kBeacon, kSap, kVisualizer, kRope, kID, kFemur,
	kPack, kGlasses, kBrokenGlasses, kLighter, kKey, kKnife, kLaser, kLaserDiamond,
	kLaserChip, kLaserReady, kStone, kDiamond, kCharge, kLoadedGun, kPoisonGun, kStalagmite, kGreyHand,
	kPda = 4201 // Cursor 4251. The PDA never occupies an inventory slot.
};

struct Location {
	int16 area, room, dir;
};

struct Gong {
	enum Result { kWaiting, kGone, kDoor, kAtGong, kAmbush };
	uint32 expiresAt;

	void ring(uint32 now);
	Result check(uint32 now, const Location &place, bool doorOpen);
};

// The analyzer keeps the result of a diamond test when the player
// takes the sample back. The two clocks continue independently.
struct Analyzer {
	int sample;
	bool verified, warned;
	uint32 closeAt, remindAt;

	void open(uint32 now);
	void insert(int item, uint32 now);
	bool closes(uint32 now) const { return verified && (int32)(now - closeAt) >= 0; }
	bool reminder(uint32 now) const { return (int32)(now - remindAt) >= 0; }
};

struct Flight {
	enum Outcome { kAiming, kHitHelicopter, kHitSatellite, kTooLate, kLostDiamond };
	Outcome outcome;
	uint32 expiresAt;
	bool leftDiamond;

	void start(int sample, uint32 now);
	bool shoot(int target, int weapon);
	bool expire(uint32 now);
};

struct State {
	Location place;
	uint16 amy;
	uint16 photos[10];
	uint16 recording;
	byte transmission, nextPhoto;
	uint16 helpRequests;
	byte zinjClues, mineClues, lastHint;
	byte map, tracker, homingMap, homingRoom;
	byte traps[3];
	uint16 slots[22];
	byte flags[748];

	bool has(int flag) const { return (uint)flag < sizeof(flags) * 8 && (flags[flag / 8] & (1 << (flag & 7))) != 0; }
	void set(int flag, bool on = true);
	int slot(int id) const;
	bool give(int id);
	void remove(int id);
	int selectHint(Common::RandomSource &random);
	bool sync(Common::Serializer &s);
};

} // End of namespace CongoMac
} // End of namespace SlickRock

#endif // SLICKROCK_CONGO_MAC_STATE_H
