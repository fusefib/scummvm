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
#include "common/serializer.h"

namespace VNM {

namespace ClubDead {

static bool syncList(Common::Serializer &s, Common::Array<uint16> &ids, uint capacity, uint limit) {
	uint count = ids.size();
	s.syncAsUint16BE(count);
	if (s.err() || count > capacity)
		return false;
	if (s.isLoading())
		ids.resize(count);
	for (uint i = 0; i < count; ++i) {
		s.syncAsUint16BE(ids[i]);
		if (ids[i] >= limit)
			return false;
	}
	return true;
}

// The disc supplies the rules, links and event descriptions. Only their
// effects and the dates of outstanding appointments change during play.
bool Scenario::sync(Common::SeekableReadStream *in, Common::WriteStream *out) {
	Common::Serializer s(in, out);
	s.syncAsUint16BE(location);
	s.syncAsByte(inLift);
	s.syncAsSint16BE(clip);
	s.syncAsUint32BE(minutes);
	s.syncAsUint32BE(elapsedAtEntry);
	if (location >= kElevator || clip < -1 || clip >= 139 || minutes < _start || minutes > UINT32_MAX / 60)
		return false;
	s.syncAsByte(hintsEnabled);
	s.syncAsByte(richieOpen);
	s.syncAsByte(basementOpen);
	s.syncAsByte(_rejections);
	if (_rejections > 3)
		return false;
	for (uint i = 0; i < ARRAYSIZE(_rules); ++i)
		s.syncAsByte(_rules[i].played);
	for (uint i = 0; i < ARRAYSIZE(available); ++i)
		s.syncAsByte(available[i]);

	for (uint i = 0; i < ARRAYSIZE(items); ++i) {
		s.syncAsUint16BE(items[i]);
		if (items[i] >= ARRAYSIZE(items))
			return false;
	}
	s.syncAsUint16BE(inItem);
	s.syncAsUint16BE(outItem);
	s.syncAsUint16BE(readyItem);
	if (inItem >= ARRAYSIZE(items) || outItem >= ARRAYSIZE(items) || readyItem >= ARRAYSIZE(items))
		return false;

	s.syncAsSint16BE(pendingEntry);
	if (pendingEntry < -1 || pendingEntry >= (int)ARRAYSIZE(pageLinks) ||
			!syncList(s, chips, 5, 5) ||
			!syncList(s, journal, ARRAYSIZE(journalDates), ARRAYSIZE(pageLinks)) ||
			!syncList(s, hotspots, ARRAYSIZE(visited), ARRAYSIZE(visited)) ||
			!syncList(s, messages, 40, ARRAYSIZE(readMessages)))
		return false;
	for (uint i = 0; i < journal.size(); ++i)
		s.syncAsUint32BE(journalDates[i]);
	s.syncBytes(faxDays, sizeof(faxDays));
	for (uint i = 0; i < ARRAYSIZE(visited); ++i)
		s.syncAsByte(visited[i]);
	for (uint i = 0; i < ARRAYSIZE(readMessages); ++i)
		s.syncAsByte(readMessages[i]);

	uint32 count = _schedule.size();
	s.syncAsUint32BE(count);
	if (in) {
		if (s.err() || in->eos() || count > (in->size() - in->pos()) / 6)
			return false;
		_schedule.resize(count);
	}
	for (uint i = 0; i < count; ++i) {
		Appointment &entry = _schedule[i];
		s.syncAsUint32BE(entry.date);
		s.syncAsUint16BE(entry.event);
		if (entry.event >= ARRAYSIZE(_events) || (i && entry.date < _schedule[i - 1].date))
			return false;
	}
	return !s.err() && (!in || (!in->eos() && in->pos() == in->size()));
}

} // End of namespace ClubDead

} // End of namespace VNM
