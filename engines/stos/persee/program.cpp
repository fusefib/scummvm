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

#include "stos/persee/program.h"
#include "stos/persee/translation.h"

#include "common/algorithm.h"
#include "common/hashmap.h"

namespace Stos {

namespace Persee {

// Scenes and saves store picture names without the PAC extension.
static const char *const kPicturePrefixes[] = {
	"A.", "B1.", "C.", "CL.", "D.", "F.", "GR.", "M.", "M3.", "MO.",
	"P0.", "P1.", "P2.", "P3.", "P4.", "P5.", "P6.", "P7.", "P8.", "P9.",
	"P10.", "P11.", "P14.", "P17.", "PE.", "ST."
};
static_assert(ARRAYSIZE(kPicturePrefixes) == kPictureCount, "Missing picture prefix");

PictureId findPicture(const Common::String &prefix) {
	if (prefix == "#")
		return kKeepPicture;
	for (uint i = 0; i < ARRAYSIZE(kPicturePrefixes); ++i)
		if (prefix == kPicturePrefixes[i])
			return static_cast<PictureId>(i);
	return kNoPicture;
}

const char *picturePrefix(PictureId picture) {
	if (picture == kKeepPicture)
		return "#";
	assert(picture >= 0 && picture < kPictureCount);
	return kPicturePrefixes[picture];
}

namespace {

typedef StosProgramFile::Line Line;

bool invalidData(Common::String *error, const char *message, uint16 line) {
	if (error)
		*error = Common::String::format("%s at BASIC line %u", message, line);
	return false;
}

bool startsScene(const Line &line) {
	if (line.fields.empty() || line.fields.front() != Line::kString)
		return false;
	const Common::String &type = line.strings.front();
	return type == "D" || type == "+" || type == "*";
}

// A scene may span several DATA lines. Translation ordinals restart on each line.
class DataRecord {
public:
	DataRecord(const Line *first, const Line *end, Translation::Reader &text)
		: _line(first), _end(end), _text(text), _pos(0), _ordinal(0) {}

	bool atEnd() const { return _line == _end; }

	bool integer(int32 &value, int32 maximum) {
		if (atEnd())
			return false;
		value = _line->fields[_pos];
		advance();
		return value >= 0 && value <= maximum;
	}

	enum Role { kFixed, kDescription, kReply, kFilter };

	bool string(Common::String &word, Role role = kFixed, uint length = 0) {
		if (atEnd() || _line->fields[_pos] != Line::kString)
			return false;
		word = _line->strings[_ordinal];
		if (role == kFilter && word.size() != length)
			return false;
		// A single space binds Return and cannot be translated.
		if (role != kFixed && !(role == kReply && word == " ") &&
		    _text.replace(_line->number, _ordinal, word) && role == kReply &&
		    word.findFirstNotOf(' ') == Common::String::npos)
			return false;
		++_ordinal;
		advance();
		return true;
	}

private:
	void advance() {
		if (++_pos == _line->fields.size()) {
			do {
				++_line;
			} while (!atEnd() && _line->fields.empty());
			_pos = _ordinal = 0;
		}
	}

	const Line *_line, *_end;
	Translation::Reader &_text;
	uint _pos, _ordinal;
};

bool readChoices(DataRecord &record, Scene &scene, Common::String *error) {
	Common::String picture;
	scene.picture = record.string(picture) ? findPicture(picture) : kNoPicture;
	if (scene.picture == kNoPicture)
		return invalidData(error, "Unknown scene picture", scene.id);
	for (uint i = 0; i < ARRAYSIZE(scene.exits); ++i) {
		if (!record.integer(scene.exits[i], 65535))
			return invalidData(error, "Invalid scene exit", scene.id);
	}

	int32 count;
	if (!record.integer(count, 20))
		return invalidData(error, "Invalid reply count", scene.id);
	scene.replies.reserve(count);
	for (int32 i = 0; i < count; ++i) {
		Reply reply;
		if (!record.string(reply.pattern, DataRecord::kReply) || reply.pattern.empty() || reply.pattern.size() > 256 ||
		    !record.integer(reply.destination, 65535))
			return invalidData(error, "Invalid scene reply", scene.id);
		scene.replies.push_back(Common::move(reply));
	}
	if (count && !record.integer(scene.fallback, 65535))
		return invalidData(error, "Invalid scene fallback", scene.id);
	return true;
}

bool readScene(DataRecord &record, Scene &scene, Common::String *error) {
	Common::String type;
	int32 count;
	if (!record.string(type) || !record.integer(count, 20) || !count)
		return invalidData(error, "Invalid scene header", scene.id);
	scene.type = static_cast<Scene::Type>(type[0]);
	scene.text.resize(count);
	for (int32 i = 0; i < count; ++i) {
		if (!record.string(scene.text[i], DataRecord::kDescription))
			return invalidData(error, "Invalid scene description", scene.id);
	}
	if (scene.type == Scene::kLocation && !readChoices(record, scene, error))
		return false;
	return record.atEnd() || invalidData(error, "Unconsumed scene DATA", scene.id);
}

bool validVocabulary(const Line &line) {
	// Four direction labels followed by four nonempty commands.
	if (line.fields.size() != 8 || line.strings.size() != 8)
		return false;
	for (uint i = 4; i < 8; ++i) {
		if (line.strings[i].empty())
			return false;
	}
	return true;
}

bool readFilters(DataRecord &record, Common::Array<Common::String> &filters, uint &count) {
	while (!record.atEnd()) {
		int32 length;
		if (!record.integer(length, 65535) || !length)
			return false;
		Common::String word;
		if (!record.string(word, DataRecord::kFilter, length))
			return false;
		++count;
		if (word.empty())
			continue; // An explicit blank removes this French filter.
		if (word.findFirstNotOf(' ') == Common::String::npos)
			return false;
		filters.push_back(Common::move(word));
	}
	return true;
}

typedef Common::HashMap<uint16, Common::Array<Common::String> > LookText;

// LOOK has its own descriptions, line breaks and three-space column gaps.
void loadDescription(const LookText &text, Scene &scene) {
	static const struct {
		uint16 first, last, line;
	} descriptions[] = {
		{  90,   90, 9000}, {  93,   94, 9000}, {  89,   89, 9001},
		{  82,   86, 9002}, {  87,   87, 9003}, {  88,   88, 9004},
		{  95,   98, 9005}, {  49,   49, 9006}, {  71,   75, 9007},
		{  76,   76, 9008}, {  77,   79, 9009}, {  22,   23, 9011},
		{  24,   24, 9012}, {  26,   26, 9012}, {  25,   25, 9013},
		{  27,   28, 9013}, {  29,   29, 9014}, { 100,  100, 9015},
		{ 200,  200, 9017}, {  30,   44, 9018}, {  45,   45, 9019},
		{  47,   48, 9019}, { 609,  609, 9020},
		{ 600,  600, 9021}, { 602,  602, 9022}, { 603,  605, 9023},
		{ 606,  608, 9024}, { 695,  695, 9025}, { 696,  696, 9026},
		{ 622,  690, 9027}, { 700,  700, 9030}, { 740,  740, 9040},
		{ 770,  770, 9050}, { 780,  780, 9050}, { 777,  777, 9055},
		{ 786,  786, 9065}, { 790,  790, 9070}, { 794,  794, 9070},
		{ 793,  793, 9075}, {1998, 1999, 9075}, { 795,  797, 9080},
		{ 950,  970, 9080}, { 798,  799, 9085}, { 800,  800, 9090},
		{1000, 1500, 9100}, {1600, 1600, 9110}, {1610, 1610, 9112},
		{1620, 1620, 9112}, {1649, 1649, 9112}, {1630, 1630, 9114},
		{1635, 1635, 9116}, {1637, 1637, 9116}, {1639, 1639, 9116},
		{1650, 1900, 9120}, {1980, 1980, 9140}, {1990, 1990, 9150},
		{2000, 2000, 9165}, {2100, 2800, 9170},
		{ 778,  779, 9060}, { 787,  789, 9060}, {2050, 2050, 9167},
		{2895, 2895, 9180}, {2900, 2900, 9180},
		{3100, 3130, 9190}, {3140, 3140, 9200}, {3150, 3150, 9200},
		{3200, 3400, 9210}, {3500, 3800, 9220}, {3900, 4100, 9230},
		{4200, 4200, 9240}, {4300, 4300, 9250}, {4400, 4700, 9260},
		{4800, 4800, 9270}, {4900, 4900, 9280}, {5700, 5700, 9284},
		{5800, 5800, 9286}, {6000, 6000, 9288}, {6200, 6200, 9290},
		{6300, 6300, 9292}, {6700, 6700, 9296}, {6780, 6780, 9296},
		{6750, 6750, 9297}, {6800, 6800, 9299}, {7000, 7000, 9300},
		{7200, 7200, 9300}
	};
	const uint16 id = scene.id;
	if (id >= 100 && id <= 590) {
		const Common::Array<Common::String> &forest = text.getValOrDefault(9010);
		if (!forest.empty())
			scene.description = forest.front();
		scene.description += '\n';
	}

	for (uint i = 0; i < ARRAYSIZE(descriptions); ++i) {
		if (id < descriptions[i].first || id > descriptions[i].last)
			continue;

		const uint16 line = descriptions[i].line;
		if (line == 9015)
			scene.description += '\n';
		const Common::Array<Common::String> &group = text.getValOrDefault(line);
		// Line 9019 holds two descriptions, each two lines long.
		const uint first = line == 9019 && id != 45 ? 2 : 0;
		const uint count = line == 9019 || line == 9288 ? 2 : group.size();
		for (uint j = 0; j < count; ++j) {
			if (first + j < group.size())
				scene.description += group[first + j];
			if (!j && (line == 9008 || line == 9014))
				scene.description += "   ";
			else
				scene.description += !j && line == 9001 ? "\n\n" : "\n";
		}
		return;
	}
}

// Roles are text (t), command (c), answer (a) or fixed (-).
struct PhraseSource {
	uint16 number;
	Phrase phrase;
	const char *roles;
};

static const PhraseSource kPhrases[] = {
	{8000, kVocabulary, "ttttcccc"}, {9500, kPrompt, "--"}, {10010, kShortcuts, "cccc-"},
	{10020, kMissingExit, "---"}, {20007, kVictoryText, "-t"}, {20030, kWildFlowers, "t"},
	{20032, kGoatHere, "t"}, {22000, kGo, "cc"}, {22001, kNorth, "cct"},
	{22002, kSouth, "cct"}, {22004, kEast, "cct"}, {22006, kWest, "cct"},
	{22009, kNorthEast, "ccct"}, {22010, kNorthWest, "ccct"}, {22020, kSouthWest, "ccct"},
	{22030, kSouthEast, "ccct"}, {23020, kResumeSong, "c"}, {23030, kSilence, "c"},
	{23040, kNoExits, "t"}, {23050, kScoreText, "tt"}, {23060, kPeople, "cc"},
	{23070, kInventory, "cc"}, {40001, kSpring, "cccctc"}, {40003, kGuard, "cctt"},
	{40004, kVisitHouse, "ccccccc"}, {40006, kClimbPath, "cccc"}, {40007, kLever, "ccc"},
	{40008, kFly, "cccc"}, {40009, kRidePegasus, "c"}, {40010, kBreakDoor, "ccc"},
	{40011, kWait, "ct"}, {40012, kEat, "ct"}, {40013, kTakeFlowers, "cct"},
	{40014, kSeeFlowers, "cct"}, {40015, kSeeWoman, "cccccct"}, {40016, kSeeGirl, "cctt"},
	{40017, kTakeGoat, "ccct"}, {40018, kSeeApple, "cct"}, {40030, kTravelNorth, "cct-"},
	{40040, kTravelSouth, "cct-"}, {40050, kTravelEast, "cct-"}, {40060, kTravelWest, "cct-"},
	{40065, kAskDirection, "ccc-t-"}, {40067, kRestart, "cc-ta"}, {40070, kFollowGirl, "ccc"},
	{40080, kGreet, "ccct"}, {40100, kExitSeparator, "---"}, {40110, kExitNE, "t"},
	{40115, kExitSW, "t"}, {40120, kExitSE, "t"}, {40125, kExitNW, "t"},
	{40200, kZeus, "cccccccttt"}, {40210, kExamine, "ccc----"}, {40220, kCallAthena, "ct--"},
	{40300, kTryAgain, "taa"}, {57500, kGirlTrap, "tttttt"}, {57510, kLeaveTrap, "-t"},
	{58000, kTakeMirror, "c"}, {58015, kLookAt, "cccc"}, {59000, kDropMirror, "ct"},
	{59010, kThrow, "c"}, {60024, kQuitPrompt, "-ta--"}, {60031, kDeathPrompt, "--tta-"},
	{60120, kAthenaLimit, "ct"}, {60130, kAthenaVisit, "c"},
};

bool translateLine(uint16 number, Common::Array<Common::String> &strings, const char *roles, Translation::Reader &text) {
	for (uint i = 0; i < strings.size(); ++i) {
		if (roles && !*roles)
			break;
		const char role = roles ? *roles++ : 't';
		Common::String &word = strings[i];
		if (!text.replace(number, i, word))
			continue;
		if (role == '-' || (role == 'c' && word.findFirstNotOf(' ') == Common::String::npos))
			return false;
		// The quit prompt has a fixed 17-cell window.
		if (number == 60024 && role == 't' && word.size() > 17)
			return false;
	}
	return true;
}

} // namespace

bool Program::load(const StosProgramFile &source, Common::String *error,
                   const Translation *translation, Common::String *intro) {
	Program candidate;
	if (!candidate.readData(source, error, translation, intro))
		return false;
	if (candidate.usesGermanInput())
		candidate.normalizeGermanCommands();

	// Unrelated commands share source lines. Split them after translation.
	candidate.splitPhrase(kSpring, 5, kSacrificeGoat);
	candidate.splitPhrase(kFly, 3, kFlyAfterRefusal);
	candidate.splitPhrase(kFly, 2, kFlyAfterTrade);
	candidate.splitPhrase(kFollowGirl, 2, kNegateReply);
	candidate.splitPhrase(kLookAt, 2, kAvoidLooking);
	candidate.splitPhrase(kLookAt, 1, kHead);
	*this = Common::move(candidate);
	return true;
}

void Program::splitPhrase(Phrase source, uint first, Phrase target) {
	Common::Array<Common::String> &words = _phrases[source];
	while (words.size() > first)
		_phrases[target].push_back(words.remove_at(first));
}

bool Program::readData(const StosProgramFile &source, Common::String *error,
                       const Translation *translation, Common::String *intro) {
	Translation::Reader text(translation);
	if (translation)
		_languageCode = translation->languageCode();
	LookText look;
	uint filterCount = 0, phrase = 0;
	const Common::Array<Line> &lines = source.lines();
	for (uint i = 0; i < lines.size(); ) {
		const Line *first = &lines[i++];
		const uint16 number = first->number;
		while (phrase < ARRAYSIZE(kPhrases) && kPhrases[phrase].number < number)
			++phrase;
		const PhraseSource *entry = phrase < ARRAYSIZE(kPhrases) && kPhrases[phrase].number == number ? &kPhrases[phrase] : nullptr;
		if (entry || (number >= 9000 && number < 9500)) {
			Common::Array<Common::String> &strings = entry ? _phrases[entry->phrase] : look[number];
			strings = first->strings;
			if (number == text.line() && !translateLine(number, strings, entry ? entry->roles : nullptr, text))
				return invalidData(error, "Invalid translation", number);
			if (entry && entry->phrase == kVocabulary && !validVocabulary(*first))
				return invalidData(error, "Invalid command vocabulary", number);
			continue;
		}
		if (first->fields.empty())
			continue;

		if (number < 8000) {
			if (!startsScene(*first))
				return invalidData(error, "Missing scene header", number);
			while (i < lines.size() && lines[i].number < 8000 && !startsScene(lines[i]))
				++i;
			DataRecord record(first, lines.begin() + i, text);
			Scene scene;
			scene.id = number;
			if (!readScene(record, scene, error))
				return false;
			if (scene.picture >= 0)
				_scenePictures[scene.picture] = true;
			_scenes.push_back(Common::move(scene));
		} else if (number >= 21000 && number <= 21020) {
			DataRecord record(first, first + 1, text);
			if (!readFilters(record, _filters, filterCount))
				return invalidData(error, "Invalid normalization filter", number);
		}
	}

	if (_phrases[kVocabulary].empty() || filterCount != 20)
		return invalidData(error, "Missing parser tables", 8000);

	const Common::String answer = word(kQuitPrompt, 2);
	if (answer.size() != 1 || !word(kRestart, 4).equalsIgnoreCase(answer) ||
	    !word(kTryAgain, 1).equalsIgnoreCase(answer) || !word(kTryAgain, 2).equalsIgnoreCase(answer) ||
	    !word(kDeathPrompt, 4).equalsIgnoreCase(answer))
		return invalidData(error, "Inconsistent affirmative answer", 60024);
	_answer = answer[0];
	if (_answer >= 'a' && _answer <= 'z')
		_answer -= 'a' - 'A';
	if (_answer < 'A' || _answer > 'Z')
		return invalidData(error, "Invalid affirmative answer", 60024);

	for (uint i = 0; i < _scenes.size(); ++i) {
		if (_scenes[i].type == Scene::kLocation)
			loadDescription(look, _scenes[i]);
	}

	const Scene *ending = scene(kSeriphosVictory);
	if (!scene(kForest) || !ending || ending->type != Scene::kVictory)
		return invalidData(error, "Missing entry or ending scene", 0);

	Common::String narration;
	const bool translated = text.replace(110, 0, narration, kIntroText);
	if (!text.atEnd())
		return invalidData(error, "Unrecognized translation entry", text.line());
	if (translated && intro)
		*intro = Common::move(narration);
	return true;
}

void Program::normalizeGermanCommands() {
	for (uint i = 0; i < _filters.size(); ++i)
		_filters[i] = comparisonKey(_filters[i]);

	for (uint i = 0; i < ARRAYSIZE(kPhrases); ++i) {
		const PhraseSource &entry = kPhrases[i];
		// Preserve shortcut echoes and the literal Athena reply tests.
		if (entry.phrase == kShortcuts || entry.phrase == kAthenaLimit || entry.phrase == kAthenaVisit)
			continue;

		Common::Array<Common::String> &strings = _phrases[entry.phrase];
		for (uint j = 0; j < strings.size() && entry.roles[j]; ++j) {
			if (entry.roles[j] == 'c')
				strings[j] = comparisonKey(strings[j]);
		}
	}
}

Common::String Program::comparisonKey(const Common::String &text) const {
	if (!usesGermanInput())
		return text;

	// Accept AE, OE and UE for German umlauts.
	Common::String result;
	for (uint i = 0; i < text.size(); ++i) {
		switch (static_cast<byte>(text[i])) {
		case 0x84:
		case 0x8e:
			result += "AE";
			break;
		case 0x94:
		case 0x99:
			result += "OE";
			break;
		case 0x81:
		case 0x9a:
			result += "UE";
			break;
		case 0x9e:
			result += "SS";
			break;
		default:
			result += text[i];
			break;
		}
	}
	return result;
}

static bool beforeScene(const Scene &scene, int32 id) {
	return scene.id < id;
}

const Scene *Program::scene(int32 id) const {
	const Scene *entry = Common::lowerBound(_scenes.begin(), _scenes.end(), id, beforeScene);
	return entry != _scenes.end() && entry->id == id ? entry : nullptr;
}

} // namespace Persee

} // namespace Stos
