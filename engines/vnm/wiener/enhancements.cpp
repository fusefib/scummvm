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

static uint64 bonusNameId(uint player) {
	// Keep the added labels separate from script and animation windows.
	return (uint64(2) << 32) | player;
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
