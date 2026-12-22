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

#include "stos/persee/parser.h"

namespace Stos {

namespace Persee {

Parser::Parser(const Program &program) : _program(program) {
}

bool Parser::exact(const Common::String &command, Phrase phrase, uint ordinal) const {
	const Common::String operand = _program.word(phrase, ordinal);
	return !operand.empty() && command == operand;
}

bool Parser::has(const Common::String &command, Phrase phrase, uint ordinal) const {
	const Common::String operand = _program.word(phrase, ordinal);
	return !operand.empty() && command.contains(operand);
}

bool Parser::hasAny(const Common::String &command, Phrase phrase, uint count, uint first) const {
	for (uint i = 0; i < count; ++i) {
		if (has(command, phrase, first + i))
			return true;
	}
	return false;
}

bool Parser::hasAffirmative(const Common::String &word, Phrase phrase, uint count) const {
	// Each list of alternatives is followed by its own negation operand.
	return hasAny(word, phrase, count) && !has(word, phrase, count);
}

Common::String Parser::submittedText(const Common::String &input) const {
	// Repeat keeps the uppercase font glyphs, including German umlauts.
	Common::String submitted;
	const bool german = _program.usesGermanInput();
	for (uint i = 0; i < input.size(); ++i) {
		byte c = static_cast<byte>(input[i]);
		if (c >= 'a' && c <= 'z')
			c -= 'a' - 'A';
		else if (german && c == 0x84)
			c = 0x8e;
		else if (german && c == 0x94)
			c = 0x99;
		else if (german && c == 0x81)
			c = 0x9a;
		submitted += static_cast<char>(c);
	}
	return submitted;
}

Common::String Parser::filterWords(const Common::String &submitted) const {
	Common::String value = " " + _program.comparisonKey(submitted);
	const Common::Array<Common::String> &filters = _program.filters();
	for (uint i = 0; i < filters.size(); ++i) {
		const Common::String &filter = filters[i];
		uint32 pos;
		while ((pos = value.find(filter)) != Common::String::npos) {
			for (uint j = 0; j < filter.size(); ++j)
				value.setChar(' ', pos + j);
		}
	}

	// Return alone binds to a single space.
	if (value.size() <= 1)
		return value;

	Common::String normalized;
	for (uint i = 0; i < value.size(); ++i) {
		if (value[i] != ' ')
			normalized += value[i];
	}
	return normalized;
}

void Parser::parseDirection(ParsedCommand &command) const {
	Common::String candidate = command.normalized;
	const Common::String go = _program.word(kGo);
	if (!go.empty() && candidate.hasPrefix(go)) {
		// Remove every match, including any formed at the join.
		const Common::String remove = _program.word(kGo, 1);
		uint32 pos;
		while (!remove.empty() && (pos = candidate.find(remove)) != Common::String::npos)
			candidate.erase(pos, remove.size());
	}

	// Only a valid direction consumes the prefix. Diagonals have separate
	// command and display names.
	if (candidate.empty())
		return;
	for (uint i = 0; i < 8; ++i) {
		const Phrase direction = static_cast<Phrase>(kNorth + i);
		const bool diagonal = i >= 4;
		if (candidate != _program.word(direction, 0) && candidate != _program.word(direction, 1))
			continue;

		command.directionText = _program.word(direction, diagonal ? 3 : 2);
		command.normalized = diagonal ? _program.word(direction, 2) : candidate;
		return;
	}
}

ParsedCommand Parser::parse(const Common::String &input) const {
	ParsedCommand command;
	command.submitted = submittedText(input);
	command.normalized = filterWords(command.submitted);
	parseDirection(command);

	// A translation can change travel verbs independently of direction names.
	if (command.normalized.empty())
		return command;
	for (int slot = 0; slot < 4; ++slot) {
		const Phrase line = static_cast<Phrase>(kTravelNorth + slot);
		if (command.normalized == _program.word(line) || command.normalized == _program.word(line, 1)) {
			command.direction = slot;
			break;
		}
	}
	return command;
}

} // namespace Persee

} // namespace Stos
