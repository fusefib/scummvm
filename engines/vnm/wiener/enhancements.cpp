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

#include "graphics/cursorman.h"
#include "vnm/wiener/clock.h"
#include "vnm/wiener/graphics.h"
#include "vnm/wiener/script.h"
#include "vnm/wiener/text.h"

namespace VNM {

namespace Wiener {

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
		BitmapFont font;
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

// Mouse interaction

// The Windows quiz expects buzzer letters and answer digits. Match clicks to
// those keys only while the corresponding game window is accepting input.
byte Script::quizKeyAt(Common::Point point) const {
	const QuizInput input = quizInput();
	int32 left, top, right, bottom;
	if (input == kBuzzerInput) {
		static const uint16 eliminated[] = {0xfe, 0xfc, 0xfd};
		static const char buzzers[] = "qbp";
		for (uint i = 0; i < ARRAYSIZE(eliminated); ++i) {
			// The first stored player-name field uses the zero-ID alias.
			if (eligiblePlayer(i, eliminated[i]) &&
					_scene.windowBounds(i ? i : 1234567890U, left, top, right, bottom) &&
					point.x >= left - 3 && point.x < right + 3 && point.y >= top && point.y < bottom)
				return buzzers[i];
		}
		return 0;
	}
	if (input != kAnswerInput && input != kBonusAnswerInput)
		return 0;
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
				eliminated || !_scene.hitAnswerRow(id, panel, point, hasInk))
			continue;
		choice = '1' + i;
		// Wrapped answer windows can overlap. Prefer the line with visible lettering.
		if (hasInk)
			break;
	}
	return choice;
}

void Script::updateGameplayUI() {
	const bool visible = !_hotspots.empty() || _text.active() || quizInput() != kNoQuizInput;
	if (visible != CursorMan.isVisible())
		CursorMan.showMouse(visible);
}

} // End of namespace Wiener

} // End of namespace VNM
