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

#ifndef EARTHRISE_PARSER_H
#define EARTHRISE_PARSER_H

#include "earthrise/resources.h"

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Earthrise {

static const uint kParserComSize = 861;
static const uint kParserMaximumRetainedWords = 15;

class Vocabulary {
public:
	bool load(ResourceManager &resources);
	bool empty() const { return _words.empty(); }
	uint16 lookup(const byte *text, uint length) const;
	uint16 lookup(const Common::String &text) const;

private:
	Common::Array<VocabularyWordData> _words;
};

/** One submission borrows the engine's VCB for SETCOM and all subsequent matches. */
struct ParsedCommand {
	explicit ParsedCommand(const Vocabulary &vocabulary) : _vocabulary(vocabulary) {}

	enum Result { kParsed, kUnknownWord, kChooseScrewdriver, kScrewdriverUnavailable, kPostprocessError };

	uint16 retainedWords;
	byte present[kParserComSize]; // SETCOM membership, including COM[0].
	Common::Array<byte> unknownWord;

	Result parse(const Common::String &command, uint16 roomNumber, bool regularAvailable, bool phillipsAvailable);
	// Finish SETCOM after its screwdriver MENU, retaining the submitted bits.
	bool selectScrewdriver(uint16 roomNumber, byte selection);
	// ADDWORD adds concept membership without changing the submitted word count.
	bool addWord(const Common::String &word);
	bool contains(uint16 code) const;
	// The antenna dial tests COM[0] even when a spelling is absent from VCB.
	bool containsWord(const Common::String &word) const { return contains(_vocabulary.lookup(word)); }
	bool matches(const char *phrase, bool exact = false) const;
	bool matchesExactly(const char *phrase) const { return matches(phrase, true); }
	const RoomResponseData *executeRoom(const RoomScriptData &script, int16 xPacked, int16 y, bool &matched) const;

private:
	bool postprocessMonster(uint16 roomNumber);
	bool groupMatches(const uint16 *words) const;
	const Vocabulary &_vocabulary;
};

} // End of namespace Earthrise

#endif // EARTHRISE_PARSER_H
