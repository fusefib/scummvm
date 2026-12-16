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

#include "vnm/script.h"
#include "vnm/clock.h"
#include "vnm/graphics.h"
#include "vnm/wiener/text.h"
#include "graphics/cursorman.h"

namespace VNM {

// Quiz response time

uint32 Script::quizTimeoutDuration(uint32 duration) const {
	// GNC assigns a duration, then adds the current time to make a deadline.
	// The bonus also uses its timer variable for effects outside player input.
	switch (_instruction) {
	case 0x370ee: // Quiz: first buzz
	case 0x37d28: // Quiz: answer
	case 0x39098: // Quiz: next player's buzz
	case 0x3c38e: // Bonus: each zoom picture
	case 0x3c602: // Bonus: first player's answer
	case 0x3cd54: // Bonus: next player's buzz
	case 0x3cf0e: // Bonus: next player's answer
		return uint32(uint64(duration) * _quizTimeoutPercent / 100);
	default:
		return duration;
	}
}

// Bonus answer layout

static const uint kBonusChoices = 5;
static const uint kBonusArray = 0x176;

static Common::Rect bonusPanel() {
	return Common::Rect(198, 163, 440, 324);
}

bool Script::positionBonusChoice(int16 &x, int16 &y) {
	const Common::Rect panel = bonusPanel();
	// NextArray advances the cursor before the GNC opens each numbered row.
	uint32 cursor;
	if (!_program.getVariable(kBonusArray + 2, cursor) || cursor < 1 || cursor > kBonusChoices)
		return fail(kInvalidData, "Invalid bonus list cursor");

	// Windows places the list low in the marquee. Center all five labels as
	// one block so removing a wrong answer leaves the other numbers in place.
	if (cursor == 1) {
		Wiener::BitmapFont font;
		if (!font.load(_resources, 114))
			return fail(kInvalidData, font.getError().c_str());
		int width = 0;
		for (uint i = 0; i < kBonusChoices; ++i) {
			Common::String label;
			uint32 id;
			if (!_program.getVariable(kBonusArray + 3 + i, id) ||
					!_program.contains(id, 8) || !_program.readString(id + 8, label))
				return fail(kInvalidData, "Invalid bonus answer text");
			width = MAX(width, font.getStringWidth(label));
		}
		_bonusChoiceX = panel.left + (panel.width() - width) / 2;
	}
	const int rowHeight = 24; // Height of font 114.
	const int freeHeight = panel.height() - kBonusChoices * rowHeight;
	x = _bonusChoiceX;
	y = panel.top + (cursor - 1) * rowHeight + cursor * freeHeight / (kBonusChoices + 1);
	return true;
}

// Buzzer and answer eligibility

Script::QuizInput Script::quizInput() const {
	uint32 panelOpen;
	if (_state != kRunning || _text.active() || !_keyboardArray ||
			!_program.getVariable(0x15d, panelOpen) || panelOpen)
		return kNoQuizInput;

	// These GNC loops consume the keyboard queue. Each has its own deadline
	// and a variable set by the script when it has accepted an input.
	static const struct {
		uint32 header;
		QuizInput input;
		uint16 deadline;
		uint16 accepted;
	} kQuizInputLoops[] = {
		{0x37118, kBuzzerInput,      0x162, 0xfb},
		{0x390b4, kBuzzerInput,      0x164, 0xfb},
		{0x37d44, kAnswerInput,      0x163, 0x07},
		{0x3c3aa, kBonusBuzzerInput, 0x166, 0x21},
		{0x3cd70, kBonusBuzzerInput, 0x166, 0x22},
		{0x3c61e, kBonusAnswerInput, 0x166, 0x22},
		{0x3cf2a, kBonusAnswerInput, 0x166, 0x22}
	};
	for (uint i = 0; i < ARRAYSIZE(kQuizInputLoops); ++i) {
		bool active = _pc == kQuizInputLoops[i].header;
		for (uint j = 0; !active && j < _returns.size(); ++j)
			active = _returns[j].kind == kLoop && _returns[j].address == kQuizInputLoops[i].header;
		if (active) {
			uint32 deadline;
			uint32 accepted;
			if (_program.getVariable(kQuizInputLoops[i].deadline, deadline) &&
					_program.getVariable(kQuizInputLoops[i].accepted, accepted) && !accepted &&
					int32(_clock.elapsedTime() - deadline) < 0)
				return kQuizInputLoops[i].input;
			break;
		}
	}
	return kNoQuizInput;
}

bool Script::eligiblePlayer(uint player, uint flag) const {
	uint32 count;
	uint32 eliminated;
	return _program.getVariable(0xe9, count) && player < count &&
		_program.getVariable(flag, eliminated) && !eliminated;
}

// Keep enhancement windows separate from GNC and animation windows.
static const uint64 kEnhancementWindowBase = uint64(2) << 32;

static uint64 bonusNameId(uint player) {
	return kEnhancementWindowBase | player;
}

byte Script::bonusBuzzers(uint32 players) const {
	static const uint16 kBonusEliminationFlags[] = {0x2b, 0x29, 0x2a};
	uint32 prize;
	if (players > ARRAYSIZE(kBonusEliminationFlags) || !_program.getVariable(0x27, prize) || !prize)
		return 0; // The sixth picture goes straight to the reveal.
	byte mask = 0;
	for (uint i = 0; i < players; ++i) {
		uint32 out;
		if (_program.getVariable(kBonusEliminationFlags[i], out) && !out)
			mask |= 1 << i;
	}
	return mask;
}

bool Wiener::Text::setBonusBuzzers(byte mask, uint32 players) {
	if (mask == _bonusBuzzers)
		return true;
	// Windows only identifies the player who has already buzzed. Divide the
	// strip to the right of the prize box equally among the original players.
	// An eliminated player leaves an empty slot during a handoff.
	const int prizeRight = 150; // The box covers x=13 through 149.
	BitmapFont font;
	// Font 119 is the outlined player-name lettering above the ordinary scores.
	if ((mask & ~_bonusBuzzers) && !font.load(_resources, 119))
		return fail(font.getError().c_str());
	for (uint i = 0; i < _fields.size(); ++i) {
		const Field &field = _fields[i];
		const uint32 player = field.id == 1234567890U ? 0 : field.id;
		if (player >= 3 || !((mask ^ _bonusBuzzers) & (1 << player)))
			continue;
		const uint64 id = bonusNameId(player);
		if (mask & (1 << player)) {
			// Name entry pads to seven characters. Drop that padding so the
			// displayed label and its click target end together.
			Common::String name = field.value;
			while (name.lastChar() == ' ')
				name.deleteLastChar();
			const int centerX = prizeRight + (2 * player + 1) * (640 - prizeRight) / (2 * players);
			const int slotWidth = (640 - prizeRight) / players;
			if (!drawWindow(id, font, name, centerX, 40 - font.getFontHeight() / 2, 50, 1, false, slotWidth))
				return false;
		} else {
			_scene.closeWindow(id);
		}
	}
	_bonusBuzzers = mask;
	return true;
}

// Player name entry

// The retail editor expects a typed name and Return. Add a die for picking
// a name and an OK button for confirming it using only the mouse.
// The first three enhancement windows already hold the bonus player labels.
static const uint64 kDiceWindow = kEnhancementWindowBase + 3;
static const uint64 kRandomizeWindow = kEnhancementWindowBase + 4;
static const uint64 kNameOKWindow = kEnhancementWindowBase + 5;
static Common::Rect randomizeHit() {
	return Common::Rect(504, 89, 604, 154);
}

static Common::Rect nameOKHit() {
	return Common::Rect(426, 208, 460, 274);
}

// Dice drawn with indices from the name-entry palette (0xA2).
static const char kDice[][53] = {
	"....................................................",
	".........................#..........................",
	"......................####..........................",
	"..................#########.........................",
	"...............#########L##.........................",
	"............########LLLLL##..#......................",
	".........#######LLLLLLWWWW##.####...................",
	".....########LLLLLLWWWWWWW##########................",
	"..#######LLLLLLLWWWWW#WWWW####H########.............",
	"..###LLLLLLLLWWWWWWW###WWW####HHHH#########.........",
	"...##WLLLLWWWWWWWWWWW#WWWWW##HHHHHHHH#########......",
	"...###LWWW#WWWWWWWWWWWWWWWW##GGGGHHHHHHH#########...",
	"...###WWW###WWWWWWWWWWWWWWW##GGGG#GGHHHHHHH#########",
	"....##WWWW#WWWWWWWWWWWWWWWW##GGG###GGGGGHHHHHH######",
	"....##WWWWWWWWWWWWWWWWWWWW###GGGG#GGGGGGGGGHHHHHH##.",
	"....###WWWWWWWWWWWWWWWWWWW##GGGGGGGGGGGGGGGGGGGHG##.",
	"....###WWWWWWWWWW#WWWWWWWW##GGGGGGGGGGGGGGGGGGGG###.",
	".....##WWWWWWWWW###WWWWWWW##GGGGGGGGGGGGGGGGGGGG###.",
	".....##WWWWWWWWWW#WWWWWWW###GGGGGGGGG#GGGGGGGGGG##..",
	".....###WWWWWWWWWWWWWWWWW##GGGGGGGGG###GGGGGGGG###..",
	"......##WWWWWWWWWWWWWWWW###GGGGGGGGGG#GGGGGGGGG###..",
	"......##WWWWWWWWWWWWSSS####DGGGGGGGGGGGGGGGGGGG##...",
	"......##WWWW#WWWSSSSSSSS###DDDDGGGGGGGGGGGGGGG###...",
	".......##WW###SSSSSSSSSS##DDDDDDDDGGGGGGGGGGGG###...",
	".......#SSSS#SSSSSSSSSSS##DDDDDDDDDDGGGG#GGGGG###...",
	".......##SSSSSSSSSSSSS#######DDDDDDDDDD###GGGG##....",
	".......##SSSSSSSSSS#############DDDDDDDD#DGGG###....",
	"........##SSSSS########...#########DDDDDDDDDD###....",
	"........##S#########.........########DDDDDDDD##.....",
	"........#########...............########DDDD###.....",
	".........####.......................#######D###.....",
	".........#.............................########.....",
	"..........................................####......",
	".............................................#......",
};

static const char kRandomNames[][8] = {
	"Beavis", "Buzzcut", "Stewart", "Todd", "Daria", "Earl",
	"Manners", "Muddy", "Dallas", "Bork",
	"Nachos", "TP4BUNG", "HuhHuh", "HehHeh",
	"Fire", "ACDC", "Wiener", "Dumbass"
};

bool Wiener::Text::drawNameControls() {
	const byte layer = _fields[_active].layer;
	if (!_scene.hasWindow(kDiceWindow)) {
		Graphic *dice = new Graphic();
		dice->references = 1;
		dice->width = sizeof(kDice[0]) - 1;
		dice->height = ARRAYSIZE(kDice);
		dice->hasPalette = dice->packet = false;
		dice->pixels.resize(dice->width * dice->height);
		dice->coverage.resize(dice->pixels.size());
		static const char kDiceSymbols[] = "#LWSGDH";
		static const byte kDicePaletteIndices[] = {12, 11, 34, 83, 46, 209, 108};
		for (uint y = 0; y < dice->height; ++y) {
			for (uint x = 0; x < dice->width; ++x) {
				const char ch = kDice[y][x];
				const char *symbol = ch ? strchr(kDiceSymbols, ch) : nullptr;
				const uint i = y * dice->width + x;
				dice->pixels[i] = symbol ? kDicePaletteIndices[symbol - kDiceSymbols] : 0;
				dice->coverage[i] = dice->pixels[i] != 0;
			}
		}
		Common::Array<GraphicPart> parts;
		GraphicPart part = {dice, int16(randomizeHit().center().x - dice->width / 2), 92};
		parts.push_back(part);
		_scene.putWindow(kDiceWindow, layer, parts);
		_scene.releaseGraphic(dice);
	}

	// Fonts 119 and 120 are the silver and gold outlined lettering.
	BitmapFont font;
	const bool randomHover = _nameHover == kNameRandomize;
	const bool okHover = _nameHover == kNameOK;
	if (!font.load(_resources, randomHover ? 120 : 119))
		return fail(font.getError().c_str());
	if (!drawWindow(kRandomizeWindow, font, "RANDOMIZE", randomizeHit().center().x,
			137 - font.getFontHeight() / 2 + (randomHover && _namePressed == kNameRandomize), layer, 1, false, 94))
		return false;
	if (!font.load(_resources, okHover ? 119 : 120))
		return fail(font.getError().c_str());
	return drawWindow(kNameOKWindow, font, "OK", nameOKHit().center().x,
			nameOKHit().center().y - font.getFontHeight() / 2 + (okHover && _namePressed == kNameOK), layer, 1);
}

void Wiener::Text::closeNameControls() {
	if (_nameControls) {
		_scene.closeWindow(kDiceWindow);
		_scene.closeWindow(kRandomizeWindow);
		_scene.closeWindow(kNameOKWindow);
	}
	_nameControls = false;
	_nameHover = _namePressed = kNameNone;
}

bool Wiener::Text::randomizeName() {
	const Field &field = _fields[_active];
	Common::String current = _buffer;
	current.setChar(_hidden, _cursor);
	current = current.substr(0, field.length);
	while (!current.empty() && current.lastChar() == ' ')
		current.deleteLastChar();

	// Keep name randomization independent of quiz question selection.
	if (!_nameRandom)
		_nameRandom.reset(new Common::RandomSource("vnm-wiener-player-name"));
	uint index;
	do {
		index = _nameRandom->getRandomNumber(ARRAYSIZE(kRandomNames) - 1);
	} while (current.equalsIgnoreCase(kRandomNames[index]));
	_buffer = kRandomNames[index];
	_cursor = _buffer.size();
	_hidden = ' ';
	while (_buffer.size() <= field.length)
		_buffer += ' ';
	_buffer.setChar('|', _cursor);
	return draw();
}

bool Wiener::Text::handleNameControlPointer(const Common::Event &event, bool &confirm) {
	confirm = false;
	NameControl hit = kNameNone;
	if (randomizeHit().contains(event.mouse))
		hit = kNameRandomize;
	else if (nameOKHit().contains(event.mouse))
		hit = kNameOK;

	const NameControl oldHover = _nameHover;
	const NameControl oldPressed = _namePressed;
	_nameHover = hit;
	if (event.type == Common::EVENT_LBUTTONDOWN) {
		_namePressed = hit;
	} else if (event.type == Common::EVENT_LBUTTONUP) {
		const NameControl clicked = hit == _namePressed ? hit : kNameNone;
		_namePressed = kNameNone;
		if (clicked == kNameOK) {
			confirm = true;
			return true;
		}
		if (clicked == kNameRandomize && !randomizeName())
			return false;
	}
	if (oldHover == _nameHover && oldPressed == _namePressed)
		return true;
	return drawNameControls() && (_scene.present() || fail(_scene.getError().c_str()));
}

// Mouse interaction

// The Windows quiz expects buzzer letters and answer digits. Match clicks to
// those keys only while the corresponding game window is accepting input.
byte Script::quizKeyAt(QuizInput input, Common::Point point) const {
	static const char buzzers[] = "qbp";
	int32 left, top, right, bottom;
	if (input == kBonusBuzzerInput) {
		for (uint i = 0; i < 3; ++i) {
			if (_scene.windowBounds(bonusNameId(i), left, top, right, bottom) &&
					Common::Rect(left, top, right, bottom).contains(point))
				return buzzers[i];
		}
		return 0;
	}
	if (input == kBuzzerInput) {
		static const uint16 eliminated[] = {0xfe, 0xfc, 0xfd};
		// The GNC opens one score graphic for the whole group. These are
		// the visible 137 x 40 plaques in resources 136, 137 and 138.
		static const uint32 kScoreWindowIds[] = {0x3522e, 0x3525a, 0x35286};
		static const int kScorePlaqueLeft[][3] = {{253}, {120, 384}, {55, 253, 447}};
		uint32 players;
		if (!_program.getVariable(0xe9, players) || !players || players > ARRAYSIZE(eliminated))
			return 0;
		for (uint i = 0; i < players; ++i) {
			if (!eligiblePlayer(i, eliminated[i]))
				continue;
			const int x = kScorePlaqueLeft[players - 1][i];
			if (Common::Rect(x, 38, x + 137, 78).contains(point) && _scene.hasWindow(kScoreWindowIds[players - 1]))
				return buzzers[i];
			// The first stored player-name field uses the zero-ID alias.
			if (_scene.windowBounds(i ? i : 1234567890U, left, top, right, bottom) &&
					point.x >= left - 3 && point.x < right + 3 && point.y >= top && point.y < bottom)
				return buzzers[i];
		}
		// All four ordinary choices are visible before the buzz. A solo
		// player may also click one directly while still eligible to buzz.
		if (players != 1 || !eligiblePlayer(0, eliminated[0]))
			return 0;
	} else if (input != kAnswerInput && input != kBonusAnswerInput) {
		return 0;
	}
	const bool bonus = input == kBonusAnswerInput;
	const Common::Rect panel = bonus ? bonusPanel() : Common::Rect(174, 113, 457, 322);
	// The ordinary question list now contains just its four answer descriptors.
	const uint first = bonus ? kBonusArray + 3 : 0x365;
	byte choice = 0;
	for (uint i = 0; i < (bonus ? kBonusChoices : 4); ++i) {
		uint32 id;
		uint32 eliminated;
		bool hasInk;
		if (!_program.getVariable(first + i, id) || !_program.getVariable(0xe4 + i, eliminated) ||
				eliminated || !_scene.windowRowCoverage(id, point.y, left, right, hasInk))
			continue;
		// The entire TV row is clickable, even when a label extends past its margins.
		if (point.x < MIN<int32>(panel.left, left) || point.x >= MAX<int32>(panel.right, right))
			continue;
		choice = '1' + i;
		// Wrapped answer windows can overlap. Prefer the line with visible lettering.
		if (hasInk)
			break;
	}
	return choice;
}

void Script::updateGameplayUI() {
	const QuizInput input = quizInput();
	uint32 players = 0;
	byte buzzers = 0;
	if (input == kBonusBuzzerInput && _program.getVariable(0xe9, players))
		buzzers = bonusBuzzers(players);
	if (!_text.setBonusBuzzers(buzzers, players))
		fail(kInvalidData, _text.getError().c_str());
	const bool visible = !_hotspots.empty() || _text.active() ||
		(input == kBonusBuzzerInput ? buzzers != 0 : input != kNoQuizInput);
	if (visible != CursorMan.isVisible())
		CursorMan.showMouse(visible);
}

} // End of namespace VNM
