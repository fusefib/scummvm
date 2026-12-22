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

#ifndef STOS_PERSEE_PARSER_H
#define STOS_PERSEE_PARSER_H

#include "common/str.h"
#include "stos/persee/program.h"

namespace Stos {

namespace Persee {

struct ParsedCommand {
	Common::String submitted;
	Common::String normalized;
	Common::String directionText;
	int direction; // -1 or north/south/east/west slot 0..3.

	ParsedCommand() : direction(-1) {}
};

class Parser {
public:
	explicit Parser(const Program &program);
	ParsedCommand parse(const Common::String &input) const;
	bool exact(const Common::String &command, Phrase phrase, uint ordinal = 0) const;
	bool has(const Common::String &command, Phrase phrase, uint ordinal = 0) const;
	bool hasAny(const Common::String &command, Phrase phrase, uint count, uint first = 0) const;
	bool hasAffirmative(const Common::String &word, Phrase phrase, uint count) const;

private:
	Common::String submittedText(const Common::String &input) const;
	Common::String filterWords(const Common::String &submitted) const;
	void parseDirection(ParsedCommand &command) const;

	const Program &_program;
};

} // namespace Persee

} // namespace Stos

#endif // STOS_PERSEE_PARSER_H
