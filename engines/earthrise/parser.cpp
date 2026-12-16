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

#include "earthrise/parser.h"

#include "common/util.h"

namespace Earthrise {

namespace {

byte upcaseByte(byte value) {
	return value >= 'a' && value <= 'z' ? (byte)(value - ('a' - 'A')) : value;
}

} // End of anonymous namespace

bool ParsedCommand::contains(uint16 code) const {
	return code < kParserComSize && present[code] != 0;
}

bool Vocabulary::load(ResourceManager &resources) {
	Common::Array<VocabularyWordData> words;
	if (!resources.loadVocabulary(words))
		return false;

	_words.clear();
	if (words.empty())
		return false;
	for (uint index = 0; index < words.size(); ++index) {
		VocabularyWordData &word = words[index];
		if (!word.code || !word.length)
			return false;
		for (uint i = 0; i < word.length; ++i)
			word.text[i] = upcaseByte(word.text[i]);
		for (uint previous = 0; previous < index; ++previous) {
			if (words[previous].length == word.length && !memcmp(words[previous].text, word.text, word.length))
				return false;
		}
	}
	_words.swap(words);
	return true;
}

uint16 Vocabulary::lookup(const byte *text, uint length) const {
	for (uint index = 0; index < _words.size(); ++index) {
		const VocabularyWordData &word = _words[index];
		if (word.length != length)
			continue;
		uint i = 0;
		while (i < length && word.text[i] == upcaseByte(text[i]))
			++i;
		if (i == length)
			return word.code;
	}
	return 0;
}

uint16 Vocabulary::lookup(const Common::String &text) const {
	const char *bytes = text.c_str();
	return lookup((const byte *)bytes, strlen(bytes));
}

bool ParsedCommand::addWord(const Common::String &word) {
	// LEXICON:0227..029C resolves a word, then writes only COM[code].
	// Callers own missing-vocabulary handling and their continuation point.
	const uint16 code = _vocabulary.lookup(word);
	if (!code || code >= kParserComSize)
		return false;
	present[code] = 1;
	return true;
}

bool ParsedCommand::matches(const char *phrase, bool exact) const {
	if (!phrase || !*phrase)
		return false;
	uint words = 0;
	uint position = 0;
	const uint length = strlen(phrase);
	while (position < length) {
		while (position < length && phrase[position] == ' ')
			++position;
		if (position >= length)
			break;
		uint end = position;
		while (end < length && phrase[end] != ' ')
			++end;
		if (exact && end == length && words + 1 != retainedWords)
			return false;
		const uint16 code = _vocabulary.lookup((const byte *)phrase + position, end - position);
		if (!code || !contains(code))
			return false;
		++words;
		position = end;
	}
	return words != 0 && (!exact || retainedWords == words);
}

ParsedCommand::Result ParsedCommand::parse(const Common::String &command, uint16 roomNumber, bool regularAvailable, bool phillipsAvailable) {
	retainedWords = 0;
	memset(present, 0, sizeof(present));
	unknownWord.clear();
	if (_vocabulary.empty())
		return kUnknownWord;

	const char *text = command.c_str();
	const uint length = strlen(text);
	uint position = 0;
	while (position < length && text[position] == ' ')
		++position;
	uint starts[kParserMaximumRetainedWords];
	uint ends[kParserMaximumRetainedWords];
	uint encounteredWords = 0;
	// SETCOM still looks up one empty token after stripping an all-space line.
	// It is an unknown word in the supported vocabulary, with a SAYBOT reply.
	if (position == length) {
		starts[0] = ends[0] = position;
		encounteredWords = 1;
	}
	while (position < length) {
		uint separator = position;
		while (separator < length && text[separator] != ' ')
			++separator;
		// The last slot is overwritten; discarded words need no owned bytes.
		const uint index = MIN<uint>(encounteredWords, kParserMaximumRetainedWords - 1);
		starts[index] = position;
		ends[index] = separator;
		++encounteredWords;
		if (separator == length)
			break;
		position = separator + 1;
		if (position == length)
			break;
	}

	retainedWords = (uint16)MIN<uint>(encounteredWords, kParserMaximumRetainedWords);

	for (uint index = 0; index < retainedWords; ++index) {
		const uint tokenLength = ends[index] - starts[index];
		const byte *token = (const byte *)text + starts[index];
		const uint16 code = _vocabulary.lookup(token, tokenLength);
		if (!code) {
			unknownWord.assign(token, token + tokenLength);
			retainedWords = 0;
			return kUnknownWord;
		}
		if (code < kParserComSize)
			present[code] = 1;
	}

	present[0] = 1;

	// SETCOM retains both COM membership bits for LOOK ROOM / LOOK AROUND,
	// but rewrites NUMWORDS from two to one so a room's one-word LOOK record
	// can match. This is deliberately applied after vocabulary lookup.
	if (retainedWords == 2 && matches("LOOK") && (matches("ROOM") || matches("AROUND")))
		retainedWords = 1;

	// A bare SCREWDRIVER is context-sensitive. If only one form is available,
	// SETCOM adds its canonical COM bit. If both are available it asks the
	// caller to obtain a choice instead of silently selecting one.
	if (matches("SCREWDRIVER")) {
		const uint16 flathead = _vocabulary.lookup("FLATHEAD");
		const uint16 phillips = _vocabulary.lookup("PHILLIPS");
		if (!contains(flathead) && !contains(phillips)) {
			// LEXICON:07EA/088A bypass MONSTER on cancellation or unavailability.
			if (regularAvailable && phillipsAvailable)
				return kChooseScrewdriver;
			if (!regularAvailable && !phillipsAvailable)
				return kScrewdriverUnavailable;
			const uint16 selected = regularAvailable ? flathead : phillips;
			if (selected && selected < kParserComSize)
				present[selected] = 1;
		}
	}
	return postprocessMonster(roomNumber) ? kParsed : kPostprocessError;
}

bool ParsedCommand::selectScrewdriver(uint16 roomNumber, byte selection) {
	if (selection == 0)
		return true;
	if (selection > 2 || !addWord(selection == 1 ? "FLATHEAD" : "PHILLIPS"))
		return false;
	return postprocessMonster(roomNumber);
}

bool ParsedCommand::postprocessMonster(uint16 roomNumber) {
	static const struct {
		byte room;
		char name[8];
	} kMonsters[] = {
		{12, "SLIME"}, {37, "KARIK"}, {55, "SPIDER"}, {70, "ZELD"},
		{78, "BRELT"}, {110, "GLITTEN"}, {130, "TYMAK"}
	};
	const uint16 monster = _vocabulary.lookup("MONSTER");
	if (!monster || !contains(monster))
		return true;
	for (uint i = 0; i < ARRAYSIZE(kMonsters); ++i) {
		if (kMonsters[i].room == roomNumber)
			return addWord(kMonsters[i].name);
	}
	return true;
}

bool ParsedCommand::groupMatches(const uint16 *words) const {
	for (uint index = 0; index < 4; ++index) {
		if (!contains(words[index]))
			return false;
	}
	return true;
}

const RoomResponseData *ParsedCommand::executeRoom(const RoomScriptData &script, int16 xPacked, int16 y, bool &matched) const {
	matched = false;
	for (uint index = 0; index < script.responses.size(); ++index) {
		const RoomResponseData &response = script.responses[index];
		const uint16 *words = response.words;
		switch (response.type) {
		case kResponseWordGroup:
			matched = groupMatches(words);
			break;
		case kResponseEitherGroup:
			matched = groupMatches(words) || groupMatches(words + 4);
			break;
		case kResponseSingleWord:
			matched = retainedWords == 1 && contains(words[0]);
			break;
		case kResponseProximity: {
			if (!groupMatches(words))
				continue;
			// A matching command claims the response even when the actor
			// is too far away. Later records cannot override that refusal.
			const int32 dx = (int32)xPacked - (int16)words[4];
			const int32 dy = (int32)y - (int16)words[5];
			matched = ABS(dx) <= words[6] && ABS(dy) <= words[6];
			return &response;
		}
		default:
			continue;
		}
		if (matched)
			return &response;
	}
	return nullptr;
}

} // End of namespace Earthrise
