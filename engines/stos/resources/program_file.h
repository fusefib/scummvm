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

#ifndef STOS_RESOURCES_PROGRAM_FILE_H
#define STOS_RESOURCES_PROGRAM_FILE_H

#include "common/array.h"
#include "common/str.h"

namespace Stos {

// Offsets in saved STOS source refer to the original file.
class StosProgramFile {
public:
	struct Line {
		enum { kString = -1 }; // DATA integers in Persee are nonnegative.
		uint16 number;
		Common::Array<Common::String> strings;
		Common::Array<int32> fields;
	};

	// Take the caller's buffer on success. A rejected file leaves both intact.
	bool load(Common::Array<byte> &bytes, Common::String *error = nullptr);
	const Line *line(uint16 number) const;
	Common::Array<Line> &lines() { return _lines; }
	bool bankData(uint id, const byte *&bytes, uint32 &size) const;
	Common::String literal(uint16 sourceLine, uint ordinal) const;

private:
	struct Bank {
		uint32 offset;
		uint32 size;
		Bank() : offset(0), size(0) {}
	};

	bool parse(Common::String *error);
	bool readLine(Line &line, uint32 pos, uint32 end, Common::String *error);

	Common::Array<byte> _bytes;
	Common::Array<Line> _lines;
	Bank _banks[15];
};

} // namespace Stos

#endif // STOS_RESOURCES_PROGRAM_FILE_H
