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

#ifndef VNM_CLUBDEAD_SCENARIO_H
#define VNM_CLUBDEAD_SCENARIO_H

#include "common/array.h"

namespace Common {
class SeekableReadStream;
class SeekableReadStreamEndian;
class WriteStream;
}

namespace VNM {

namespace ClubDead {

// The new-game scenario comes from _DEFAULT.SAV on the disc.
struct Scenario {
	enum { kElevator = 40, kFirstFax = 98 };

	uint16 location;
	int clip;
	bool available[41];
	bool inLift, hintsEnabled, dead;
	bool richieOpen, basementOpen;
	uint16 items[30];
	uint16 inItem, outItem, readyItem;
	Common::Array<uint16> chips;
	Common::Array<uint16> journal, hotspots;
	int pendingEntry;
	uint32 journalDates[127];
	byte faxDays[127 - kFirstFax];
	struct Link {
		int16 voice, overlay;
	};
	Link links[203];
	Common::Array<uint16> pageLinks[127];
	Common::Array<uint16> messages;
	bool readMessages[34], visited[203];
	uint32 minutes; // Game calendar, in minutes since 1970.
	uint32 elapsedAtEntry;

	bool read(Common::SeekableReadStream &file, bool mac);
	bool sync(Common::SeekableReadStream *in, Common::WriteStream *out);
	void enter(uint16 destination);
	bool needsCode(uint16 destination) const;
	void stowItem() { giveItem(0); }
	void download();
	void closeMail();
	uint day() const { return minutes / 1440 - _start / 1440; }
	void advanceTo(uint32 date);
	void changeFloor(uint16 landing);
	void finishLiftFilm();

private:
	struct Rule {
		int location, cost;
		int16 clip;
		int16 giveItem, needItem, takeItem, atHand;
		int16 chip, entry;
		int16 needMessage, needLink;
		Common::Array<uint16> delayedEvents;
		uint32 start, end, jump;
		Common::Array<uint16> required, excluded;
		Common::Array<uint16> added, removed;
		bool played, enablesHints, fatal;
	};

	struct TimedEvent {
		uint32 date;
		int delay;
		uint16 message;
		Common::Array<uint16> required, excluded;
		Common::Array<uint16> added, removed;
	};

	struct Appointment {
		uint32 date;
		uint16 event;
	};

	bool _mac;
	uint32 _start;
	uint _rejections;
	Rule _rules[182];
	TimedEvent _events[34];
	Common::Array<Appointment> _schedule;

	bool readRules(Common::SeekableReadStreamEndian &in, bool mac);
	bool readEvents(Common::SeekableReadStreamEndian &in, bool mac);

	bool hasItem(uint16 item) const;
	void takeItem(uint16 item);
	void giveItem(uint16 item);
	void stageEntry(uint16 entry);
	void updateLocations(const Common::Array<uint16> &removed, const Common::Array<uint16> &added);
	void schedule(uint16 event);
	bool matchScenes(const Common::Array<uint16> &scenes, bool played) const;
};

} // End of namespace ClubDead

} // End of namespace VNM

#endif // VNM_CLUBDEAD_SCENARIO_H
