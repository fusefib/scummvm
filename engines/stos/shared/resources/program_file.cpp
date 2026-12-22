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

#include "stos/shared/resources/program_file.h"
#include "stos/shared/bounds.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/util.h"

namespace Stos {

static bool programError(Common::String *error, const char *message, uint32 offset) {
	if (error)
		*error = Common::String::format("%s at file offset 0x%X", message, offset);
	return false;
}

bool StosProgramFile::load(Common::Array<byte> &bytes, Common::String *error) {
	if (bytes.size() < 78 || bytes.size() > 16 * 1024 * 1024)
		return programError(error, "Invalid saved STOS program size", 0);

	StosProgramFile candidate;
	candidate._bytes.swap(bytes);
	if (!candidate.parse(error)) {
		candidate._bytes.swap(bytes);
		return false;
	}
	*this = Common::move(candidate);
	if (error)
		error->clear();
	return true;
}

bool StosProgramFile::parse(Common::String *error) {
	const byte *b = _bytes.data();
	const uint32 size = _bytes.size();
	if (memcmp(b, "STOSSTOSST", 10) && memcmp(b, "Lionpoulos", 10))
		return programError(error, "Unrecognized saved STOS program signature", 0);
	if (READ_BE_UINT32(b + 10) != size - 78)
		return programError(error, "Saved STOS payload length does not match file", 10);
	const uint32 programSize = READ_BE_UINT32(b + 14);
	if (programSize < 2 || (programSize & 1) || !containsSpan(size, 78, programSize))
		return programError(error, "Invalid token program extent", 14);
	const uint32 end = 78 + programSize;
	uint32 offset = 78;
	uint16 previous = 0;
	bool terminated = false;
	while (containsSpan(end, offset, 2)) {
		const uint16 length = READ_BE_UINT16(b + offset);
		if (!length) {
			terminated = offset + 2 == end;
			break;
		}
		if (length < 4 || (length & 1) || !containsSpan(end, offset, length))
			return programError(error, "Invalid BASIC line length", offset);
		Line line;
		line.number = READ_BE_UINT16(b + offset + 2);
		if (line.number <= previous)
			return programError(error, "BASIC lines are not strictly ordered", offset);
		if (!readLine(line, offset + 4, offset + length, error))
			return false;
		previous = line.number;
		_lines.push_back(Common::move(line));
		offset += length;
	}
	if (!terminated || _lines.empty())
		return programError(error, "Missing exact two-byte program terminator", offset);
	offset = end;
	for (uint i = 0; i < ARRAYSIZE(_banks); ++i) {
		const uint32 descriptor = READ_BE_UINT32(b + 18 + i * 4);
		Bank &bank = _banks[i];
		bank.size = descriptor & 0xffffff;
		bank.offset = offset;
		if (!containsSpan(size, offset, bank.size))
			return programError(error, "Stored bank exceeds file", 18 + i * 4);
		offset += bank.size;
	}
	if (offset != size)
		return programError(error, "Unexpected bytes after stored banks", offset);
	return true;
}

bool StosProgramFile::readLine(Line &line, uint32 pos, uint32 end, Common::String *error) {
	const byte *b = _bytes.data();
	const bool data = end - pos >= 2 && READ_BE_UINT16(b + pos) == 0xa0a6;
	if (data)
		pos += 2;

	while (pos < end && b[pos]) {
		if (data && !line.fields.empty() && (b[pos++] != ',' || pos == end))
			return programError(error, "Missing DATA separator or value", pos);
		const byte code = b[pos++];
		if (data && code != 0xfc && code != 0xfd && code != 0xfe)
			return programError(error, "Invalid DATA value", pos - 1);
		if (code == 0x8a) // REM consumes the rest of the line.
			return true;

		if (code >= 0xfa) {
			pos = (pos + 1) & ~1U;
			if (!containsSpan(end, pos, 4) || code == 0xff)
				return programError(error, "Invalid literal", pos);
			const uint32 raw = READ_BE_UINT32(b + pos);
			pos += 4;
			if (code >= 0xfd) {
				if (data) {
					if (raw > 0x7fffffff)
						return programError(error, "Negative DATA value", pos - 4);
					line.fields.push_back(raw);
				}
				continue;
			}
			const uint32 length = code == 0xfc ? raw : (raw >> 24) & 31;
			if ((!length && code != 0xfc) || !containsSpan(end, pos, length) || memchr(b + pos, 0, length))
				return programError(error, "Invalid string or variable", pos);
			if (code == 0xfc) {
				line.strings.push_back(Common::String((const char *)b + pos, length));
				if (data)
					line.fields.push_back(Line::kString);
			}
			pos += length;
		} else if (code == 0xa0 || code == 0xb8) {
			++pos;
		} else if (code == 0xa8 || code == 0xc0) {
			pos += 2;
		} else if (code == 0x8f || (code >= 0x98 && code <= 0x9f)) {
			// Cached branch addresses occupy an aligned longword.
			pos = ((pos + 1) & ~1U) + 4;
		}
	}
	while (pos < end && !b[pos])
		++pos;
	if (pos != end || (data && line.fields.empty()))
		return programError(error, "Invalid line extent", pos);
	return true;
}

static bool beforeLine(const StosProgramFile::Line &line, uint16 number) {
	return line.number < number;
}

const StosProgramFile::Line *StosProgramFile::line(uint16 number) const {
	const Line *entry = Common::lowerBound(_lines.begin(), _lines.end(), number, beforeLine);
	return entry != _lines.end() && entry->number == number ? entry : nullptr;
}

bool StosProgramFile::bankData(uint id, const byte *&bytes, uint32 &size) const {
	bytes = nullptr;
	size = 0;
	if (!id || id > ARRAYSIZE(_banks) || !_banks[id - 1].size)
		return false;
	const Bank &bank = _banks[id - 1];
	bytes = _bytes.data() + bank.offset;
	size = bank.size;
	return true;
}

Common::String StosProgramFile::literal(uint16 sourceLine, uint ordinal) const {
	const Line *entry = line(sourceLine);
	if (!entry || ordinal >= entry->strings.size())
		return Common::String();
	return entry->strings[ordinal];
}

} // namespace Stos
