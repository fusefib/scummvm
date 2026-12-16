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
#include "common/algorithm.h"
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

// A single optional reference is still stored as a counted list.
static bool readIndex(Common::SeekableReadStreamEndian &in, int16 &index, int limit) {
	const uint32 count = in.readUint32();
	index = count ? in.readSint16() : -1;
	return count <= 1 && index >= -1 && index < limit && !in.err() && !in.eos();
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

// Empty inventory slots are -1. Zero is a valid chip or journal ID.
static bool readSlots(Common::SeekableReadStreamEndian &in, Common::Array<uint16> &slots, uint count) {
	if (in.readUint32() != count)
		return false;
	slots.clear();
	for (uint i = 0; i < count; ++i) {
		const uint16 id = in.readUint16();
		if (id == 0xffff)
			continue;
		if (id >= count)
			return false;
		slots.push_back(id);
	}
	return !in.err() && !in.eos();
}

static void addUnique(Common::Array<uint16> &slots, uint16 id) {
	if (Common::find(slots.begin(), slots.end(), id) == slots.end())
		slots.push_back(id);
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
		if (count > (in.size() - in.pos()) / 4)
			return false;
		if (table == 4 || table == 6) {
			bool *flags = table == 4 ? readMessages : visited;
			if (count != (table == 4 ? ARRAYSIZE(readMessages) : ARRAYSIZE(visited)))
				return false;
			for (uint i = 0; i < count; ++i)
				flags[i] = in.readUint32() != 0;
		} else if (!in.skip(count * 4)) {
			return false;
		}
		for (uint i = 0; i < count; ++i) {
			if (!skipList(in, 1))
				return false;
		}
	}
	// New games start with all five possessions in ordinary slots.
	// The inventory list uses -1 for an empty slot, the panel uses zero.
	if (in.readUint32() != ARRAYSIZE(items))
		return false;
	for (uint i = 0; i < ARRAYSIZE(items); ++i) {
		const uint16 item = in.readUint16();
		items[i] = item == 0xffff ? 0 : item;
		if (items[i] >= ARRAYSIZE(items))
			return false;
	}
	inItem = outItem = readyItem = 0;

	if (in.readUint32() != ARRAYSIZE(available))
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
	Common::Array<uint16> pending;
	if (!readSlots(in, chips, 5) || !readSlots(in, hotspots, ARRAYSIZE(visited)) ||
			!readSlots(in, pending, ARRAYSIZE(pageLinks)) || pending.size() > 1 ||
			!readSlots(in, journal, ARRAYSIZE(pageLinks)))
		return false;
	pendingEntry = pending.empty() ? -1 : pending.front();

	if (!readRules(in, mac) || !readEvents(in, mac))
		return false;
	if (in.readUint32() != ARRAYSIZE(links))
		return false;
	for (uint i = 0; i < ARRAYSIZE(links); ++i) {
		links[i].voice = in.readSint16();
		links[i].overlay = in.readSint16();
	}

	// The journal timestamps precede the ending latch, location and
	// calendar. They belong to recorded slots, in download order.
	const int tail = (ARRAYSIZE(journalDates) + 1) * dateSize + 6;
	if (in.err() || in.eos() || in.size() - in.pos() < tail || !in.seek(-tail, SEEK_END))
		return false;
	for (uint i = 0; i < journal.size(); ++i) {
		journalDates[i] = readDate(in, mac);
		if (!journalDates[i])
			return false;
	}
	if (in.err() || in.eos())
		return false;

	_mac = mac;
	_start = minutes;
	messages.clear();
	_rejections = 0;
	memset(faxDays, 0, sizeof(faxDays));
	hintsEnabled = false;
	dead = false;
	richieOpen = basementOpen = false;
	enter(location);
	return true;
}

bool Scenario::readRules(Common::SeekableReadStreamEndian &in, bool mac) {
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
		rule.jump = readDate(in, mac);
		if (rule.cost < -1 || rule.cost >= 1440 || in.readSint16() != 100)
			return false;
		rule.played = in.readUint32() != 0;
		rule.fatal = in.readUint32() != 0;
		in.readUint32(); // The win field is clear even on scene 95.
		rule.atHand = in.readSint16();
		if (rule.atHand < -1 || rule.atHand >= (int)ARRAYSIZE(items))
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
				!readIndices(in, rule.excluded, ARRAYSIZE(_rules)) ||
				!readIndex(in, rule.giveItem, ARRAYSIZE(items)) ||
				!readIndex(in, rule.needItem, ARRAYSIZE(items)) ||
				!readIndex(in, rule.takeItem, ARRAYSIZE(items)) ||
				!readIndices(in, rule.added, ARRAYSIZE(available)) ||
				!readIndices(in, rule.removed, ARRAYSIZE(available)) ||
				!readIndex(in, rule.clip, 139) ||
				!readIndex(in, rule.entry, ARRAYSIZE(pageLinks)) ||
				!readIndex(in, rule.needMessage, ARRAYSIZE(readMessages)) ||
				!readIndex(in, rule.needLink, ARRAYSIZE(visited)))
			return false;
		// Neither edition takes chips away.
		if (!readIndex(in, rule.chip, 5) || in.readUint32() != 0 ||
				!readIndices(in, rule.delayedEvents, ARRAYSIZE(_events)))
			return false;
	}
	return !in.err() && !in.eos();
}

static bool emptyLists(Common::SeekableReadStreamEndian &in, uint count) {
	for (uint i = 0; i < count; ++i) {
		if (in.readUint32() != 0)
			return false;
	}
	return !in.err() && !in.eos();
}

bool Scenario::readEvents(Common::SeekableReadStreamEndian &in, bool mac) {
	if (in.readUint32() != ARRAYSIZE(_events))
		return false;
	for (uint i = 0; i < ARRAYSIZE(_events); ++i) {
		TimedEvent &event = _events[i];
		if (!skipList(in, 1))
			return false;
		event.date = readDate(in, mac);
		event.delay = in.readSint32();
		// All retail events deliver a message and may change room access.
		if (event.delay < -1 || (event.delay == -1 && !event.date) ||
				in.readSint16() != 100 || in.readUint16() != 0)
			return false;
		event.message = in.readUint16();
		if (event.message >= ARRAYSIZE(readMessages) || !in.skip(12) ||
				!readIndices(in, event.required, ARRAYSIZE(_rules)) ||
				!readIndices(in, event.excluded, ARRAYSIZE(_rules)))
			return false;
		// The three item lists before the locations and the message,
		// hotspot and child-event lists after them are always empty.
		if (!emptyLists(in, 3) || !readIndices(in, event.added, ARRAYSIZE(available)) ||
				!readIndices(in, event.removed, ARRAYSIZE(available)) || !emptyLists(in, 3))
			return false;
	}

	if (in.readUint32() != ARRAYSIZE(pageLinks))
		return false;
	for (uint i = 0; i < ARRAYSIZE(pageLinks); ++i) {
		if (!readIndices(in, pageLinks[i], ARRAYSIZE(visited)))
			return false;
	}

	// Only the dated entries in the saved queue are pending at startup.
	const uint32 count = in.readUint32();
	if (count > ARRAYSIZE(_events))
		return false;
	_schedule.resize(count);
	for (uint i = 0; i < count; ++i) {
		Appointment &entry = _schedule[i];
		entry.date = readDate(in, mac);
		entry.event = in.readUint16();
		if (!entry.date || entry.event >= ARRAYSIZE(_events) || (i && entry.date < _schedule[i - 1].date))
			return false;
	}
	return !in.err() && !in.eos();
}

bool Scenario::hasItem(uint16 item) const {
	return item == inItem || item == outItem || item == readyItem ||
			Common::find(items, items + ARRAYSIZE(items), item) != items + ARRAYSIZE(items);
}

void Scenario::takeItem(uint16 item) {
	uint16 *slot = Common::find(items, items + ARRAYSIZE(items), item);
	if (slot != items + ARRAYSIZE(items))
		*slot = 0;
	if (inItem == item)
		inItem = 0;
	if (outItem == item)
		outItem = 0;
	if (readyItem == item)
		readyItem = 0;
}

void Scenario::giveItem(uint16 item) {
	// Receiving the autopsy report moves Sam's drawing into the
	// space left by the V-Timer.
	uint16 *slot = Common::find(items, items + ARRAYSIZE(items), 0);
	if (slot != items + ARRAYSIZE(items))
		*slot = inItem;
	inItem = item;
}

void Scenario::stageEntry(uint16 entry) {
	// Only a PDA download records the entry. A new scene replaces the
	// pending one, but the links from earlier scenes remain accessible.
	pendingEntry = -1;
	if (Common::find(journal.begin(), journal.end(), entry) != journal.end())
		return;
	pendingEntry = entry;
	for (uint i = 0; i < pageLinks[entry].size(); ++i)
		addUnique(hotspots, pageLinks[entry][i]);
}

void Scenario::download() {
	if (pendingEntry >= 0 && journal.size() < ARRAYSIZE(journalDates)) {
		journalDates[journal.size()] = minutes;
		journal.push_back(pendingEntry);
		pendingEntry = -1;
	}
}

void Scenario::closeMail() {
	// Next can wrap around to a message already played. Remove it
	// only when Sam closes On Line, even if he cut the film short.
	for (uint i = messages.size(); i > 0; --i) {
		if (readMessages[messages[i - 1]])
			messages.remove_at(i - 1);
	}
}

bool Scenario::matchScenes(const Common::Array<uint16> &scenes, bool played) const {
	for (uint i = 0; i < scenes.size(); ++i) {
		if (_rules[scenes[i]].played != played)
			return false;
	}
	return true;
}

void Scenario::updateLocations(const Common::Array<uint16> &removed, const Common::Array<uint16> &added) {
	for (uint i = 0; i < removed.size(); ++i)
		available[removed[i]] = false;
	for (uint i = 0; i < added.size(); ++i)
		available[added[i]] = true;
}

void Scenario::schedule(uint16 id) {
	const TimedEvent &event = _events[id];
	Appointment entry;
	entry.date = event.delay < 0 ? event.date : minutes + event.delay;
	entry.event = id;

	uint pos = 0;
	while (pos < _schedule.size() && _schedule[pos].date <= entry.date)
		++pos;
	_schedule.insert_at(pos, entry);
}

static bool isFaxReply(uint16 id) {
	return (id >= 3 && id <= 7) || id == 11 || id == 15 || id == 18 ||
			id == 20 || (id >= 22 && id <= 28);
}

void Scenario::advanceTo(uint32 date) {
	minutes = date;
	while (!_schedule.empty() && _schedule.front().date <= minutes) {
		const TimedEvent &event = _events[_schedule.front().event];
		_schedule.remove_at(0);
		if (!matchScenes(event.required, true) || !matchScenes(event.excluded, false))
			continue;

		// Tele-FX sends three different rejections for unsuitable items.
		// After the third it stops answering even valid requests.
		uint16 message = event.message;
		if (isFaxReply(message) && _rejections >= 3)
			continue;
		if (message == 3)
			message += _rejections++;
		if (messages.size() < 40)
			messages.push_back(message);
		updateLocations(event.removed, event.added);
	}
}

void Scenario::enter(uint16 destination) {
	// Evaluate encounters in the lift but remember the landing outside.
	inLift = destination == kElevator;
	if (!inLift) {
		location = destination;
		elapsedAtEntry = minutes - _start;
	}
	clip = -1;
	for (uint i = 0; i < ARRAYSIZE(_rules); ++i) {
		Rule &rule = _rules[i];
		if (rule.location != destination || (rule.end && (minutes < rule.start || minutes >= rule.end)))
			continue;
		if (!matchScenes(rule.required, true) || !matchScenes(rule.excluded, false))
			continue;

		if ((rule.needMessage >= 0 && !readMessages[rule.needMessage]) ||
				(rule.needLink >= 0 && !visited[rule.needLink]) ||
				(rule.needItem >= 0 && !hasItem(rule.needItem)) ||
				(rule.atHand >= 0 && rule.atHand != readyItem))
			continue;

		if (rule.takeItem >= 0)
			takeItem(rule.takeItem);
		if (rule.giveItem >= 0)
			giveItem(rule.giveItem);
		updateLocations(rule.removed, rule.added);

		if (rule.chip >= 0)
			addUnique(chips, rule.chip);
		if (rule.entry >= 0) {
			// The first send selects one of four receipt pictures and
			// voices. Sam can wait past the last day outside the lift.
			if (rule.entry >= kFirstFax && !rule.played)
				faxDays[rule.entry - kFirstFax] = MIN<uint>(day(), 3);
			stageEntry(rule.entry);
		}

		// The visit costs time even if the player cuts the film short.
		if (rule.cost >= 0)
			advanceTo(minutes + rule.cost);

		// The half-hour wait for the three new floors starts after
		// scene 08 has charged its 45 minutes.
		for (uint j = 0; j < rule.delayedEvents.size(); ++j) {
			uint16 event = rule.delayedEvents[j];
			// A repeat submission gets the generic eight-hour reply.
			// Unsuitable items still count towards the three rejections.
			if (destination == 21 && rule.played && event != 3)
				event = 18;
			schedule(event);
		}
		if (rule.jump)
			advanceTo(rule.jump);
		if (rule.enablesHints)
			hintsEnabled = true;
		rule.played = true;
		clip = rule.clip;
		dead = rule.fatal;
		return;
	}
}

bool Scenario::needsCode(uint16 destination) const {
	// Richie's door locks at 7 am the morning after Sam arrives.
	return (destination == 19 && !basementOpen) ||
			(destination == 25 && !richieOpen && minutes >= _start + 19 * 60);
}

bool Scenario::changeFloor(uint16 landing) {
	const bool moved = location != landing;
	location = landing;

	// Button 13 selects the film itself. The Mac charges for the ride
	// before checking the button. DOS only charges on an ordinary trip.
	if (moved && _mac)
		advanceTo(minutes + 5);
	if (landing == 14 && !_rules[110].played) {
		if (_rules[107].played) { // Scene 93 turned the clock back.
			clip = 111; // 94.SCN has no clip in the scenario rule.
		} else {
			advanceTo(_rules[0].start + 1); // November 1 at 23:01
			clip = _rules[0].clip;
			dead = true;
		}
		return true;
	}
	if (moved && !_mac)
		advanceTo(minutes + 5);
	return false;
}

void Scenario::finishLiftFilm() {
	// Scene 22 is the cabin's encounter and replays on Open. The
	// thirteenth floor starts 94 directly, outside the encounter list.
	if (clip == 111) {
		_rules[109].played = true;
		clip = -1;
	} else if (dead) {
		clip = -1;
	}
}

} // End of namespace ClubDead

} // End of namespace VNM
