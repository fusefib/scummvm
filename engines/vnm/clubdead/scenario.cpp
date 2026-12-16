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

#include "vnm/clubdead/scenario.h"
#include "common/stream.h"
#include "common/system.h"
#include "common/util.h"

namespace VNM {

namespace ClubDead {

static bool skipList(Common::SeekableReadStreamEndian &in, uint stride) {
	const uint32 count = in.readUint32();
	return !in.err() && !in.eos() && count <= (in.size() - in.pos()) / stride && in.skip(count * stride);
}

static uint32 readDate(Common::SeekableReadStreamEndian &in, bool mac) {
	TimeDate date = {};
	date.tm_year = in.readUint16() - 1900;
	date.tm_mon = in.readByte() - 1;
	date.tm_mday = in.readByte();
	date.tm_hour = in.readByte();
	date.tm_min = in.readByte();
	if (mac)
		in.skip(2);

	if (date.tm_year < 70 || date.tm_year > 205 || date.tm_mon < 0 || date.tm_mon >= 12 ||
			!date.tm_mday || date.tm_mday > 31 || date.tm_hour >= 24 || date.tm_min >= 60)
		return 0;
	return Common::DateTime::dateTimeToInt64(date) / 60;
}

static bool readIndices(Common::SeekableReadStreamEndian &in, Common::Array<uint16> &indices, uint limit) {
	const uint32 count = in.readUint32();
	if (count > limit || count > (in.size() - in.pos()) / 2)
		return false;
	indices.resize(count);
	for (uint i = 0; i < count; ++i) {
		indices[i] = in.readUint16();
		if (indices[i] >= limit)
			return false;
	}
	return !in.err() && !in.eos();
}

bool Scenario::read(Common::SeekableReadStream &file, bool mac) {
	Common::SeekableReadStreamEndianWrapper in(&file, mac);
	char signature[9];
	if (in.readUint32() != sizeof(signature) || in.read(signature, sizeof(signature)) != sizeof(signature) ||
			memcmp(signature, "CLUBDEAD", sizeof(signature)))
		return false;

	// The last fields are the starting location and its calendar snapshot.
	const int dateSize = mac ? 8 : 6;
	const int64 names = in.pos();
	if (in.size() < dateSize + 2 || !in.seek(-dateSize - 2, SEEK_END))
		return false;
	location = in.readUint16();
	minutes = readDate(in, mac);
	if (in.err() || in.eos() || location != 30 || !minutes || !in.seek(names))
		return false;

	// Eleven name tables have one attribute per string. Six lists of
	// initial inventory, location and journal indices precede the rules.
	for (int table = 0; table < 11; ++table) {
		const uint32 count = in.readUint32();
		if (count > (in.size() - in.pos()) / 4 || !in.skip(count * 4))
			return false;
		for (uint i = 0; i < count; ++i) {
			if (!skipList(in, 1))
				return false;
		}
	}
	if (!skipList(in, 2) || in.readUint32() != ARRAYSIZE(available))
		return false;
	memset(available, 0, sizeof(available));
	for (uint i = 0; i < ARRAYSIZE(available); ++i) {
		const uint16 id = in.readUint16();
		if (id == 0xffff)
			continue;
		if (id >= ARRAYSIZE(available))
			return false;
		available[id] = true;
	}
	for (int i = 2; i < 6; ++i) {
		if (!skipList(in, 2))
			return false;
	}

	hintsEnabled = false;
	if (in.readUint32() != ARRAYSIZE(_rules))
		return false;
	for (uint i = 0; i < ARRAYSIZE(_rules); ++i) {
		Rule &rule = _rules[i];
		const uint32 length = in.readUint32();
		if (length > in.size() - in.pos())
			return false;
		// Both releases identify the lobby scene by its name in the scenario.
		char name[3];
		rule.enablesHints = false;
		if (length == sizeof(name)) {
			if (in.read(name, length) != length)
				return false;
			rule.enablesHints = !memcmp(name, "02", sizeof(name));
		} else if (!in.skip(length)) {
			return false;
		}
		rule.location = in.readSint32();
		rule.cost = in.readSint32();
		if (rule.cost < -1 || rule.cost >= 1440 || !in.skip(dateSize) || in.readSint16() != 100)
			return false;
		rule.played = in.readUint32() != 0;
		if (!in.skip(10))
			return false;

		// Both discs have at most one time window and no blackout periods.
		const uint32 windows = in.readUint32();
		if (windows > 1)
			return false;
		rule.start = windows ? readDate(in, mac) : 0;
		rule.end = windows ? readDate(in, mac) : 0;
		if ((windows && (!rule.start || rule.end <= rule.start)) || in.readUint32())
			return false;

		if (!readIndices(in, rule.required, ARRAYSIZE(_rules)) ||
				!readIndices(in, rule.excluded, ARRAYSIZE(_rules)))
			return false;
		for (int list = 2; list < 14; ++list) {
			if (list == 5 || list == 6) {
				if (!readIndices(in, list == 5 ? rule.added : rule.removed, ARRAYSIZE(available)))
					return false;
			} else if (list == 7) {
				const uint32 count = in.readUint32();
				if (count > 1)
					return false;
				rule.clip = count ? in.readSint16() : -1;
				if (rule.clip < -1 || rule.clip >= 139)
					return false;
			} else if (!skipList(in, 2)) {
				return false;
			}
		}
	}
	if (in.err() || in.eos())
		return false;
	enter(location);
	return true;
}

bool Scenario::matchScenes(const Common::Array<uint16> &scenes, bool played) const {
	for (uint i = 0; i < scenes.size(); ++i) {
		if (_rules[scenes[i]].played != played)
			return false;
	}
	return true;
}

void Scenario::enter(uint16 destination) {
	// Evaluate encounters in the lift but remember the landing outside.
	if (destination != kElevator)
		location = destination;
	clip = -1;
	for (uint i = 0; i < ARRAYSIZE(_rules); ++i) {
		Rule &rule = _rules[i];
		if (rule.location != destination || (rule.end && (minutes < rule.start || minutes >= rule.end)))
			continue;
		if (!matchScenes(rule.required, true) || !matchScenes(rule.excluded, false))
			continue;

		for (uint j = 0; j < rule.removed.size(); ++j)
			available[rule.removed[j]] = false;
		for (uint j = 0; j < rule.added.size(); ++j)
			available[rule.added[j]] = true;

		// The visit costs time even if the player cuts the film short.
		if (rule.cost > 0)
			minutes += rule.cost;
		if (rule.enablesHints)
			hintsEnabled = true;
		rule.played = true;
		clip = rule.clip;
		return;
	}
}

void Scenario::changeFloor(uint16 landing) {
	if (location != landing) {
		location = landing;
		minutes += 5;
	}
}

} // End of namespace ClubDead

} // End of namespace VNM
