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

#include "stos/grandad1/game.h"

#include "common/util.h"

namespace Stos {

namespace Grandad1 {

const byte *Grandad1Game::inventoryItems() const {
	return _state.verbIndex == kVerbGet ? _state.currentRoomItems : _state.inventory.slots;
}

int Grandad1Game::inventorySize() const {
	return _state.verbIndex == kVerbGet ? ARRAYSIZE(_state.currentRoomItems) : ARRAYSIZE(_state.inventory.slots);
}

int Grandad1Game::firstInventorySlot() const {
	// Slot zero is reserved for inserting items.
	int first = 1;
	while (first < inventorySize() && !inventoryItems()[first])
		++first;
	return first;
}

void Grandad1Game::drawInventory() {
	if (_panel != kInventory)
		return;
	const bool get = _state.verbIndex == kVerbGet;
	const int first = firstInventorySlot();
	const int count = inventorySize() - first;
	if (!count) {
		if (get) {
			_ui.window(24, 24, 168, 56);
			_ui.cellText(_text.get(kTextNothingToGetFirst), 4, 4);
			_ui.cellText(_text.get(kTextNothingToGetSecond), 4, 5);
		} else {
			_ui.window(32, 32, 248, 56);
			_ui.cellText(_text.get(kTextEmptyInventory), 5, 5, 14, 26);
		}
		_inventoryPresented = true;
		return;
	}
	const Common::Point origin = _ui.drawInventoryWindow(_state.cursorGridX, get, count);
	for (int i = first; i < inventorySize(); ++i) {
		const byte item = inventoryItems()[i];
		_ui.cellText(_text.itemName(item), origin.x, origin.y + i - first,
		             (_state.verbIndex != kVerbInventory && i == _inventoryCursor) ? 15 : 14, 20);
	}
	_inventoryPresented = true;
}

void Grandad1Game::drawStatusAndMenus() {
	// The charge marker sits in front of the dial.
	_sprites.blit(_screen, 38, 256, 167);
	_sprites.blit(_screen, 37, 256 + _state.wheelchairBatteryCharge / 58, 167);
	// Positive scores have a leading space.
	const Common::String score = Common::String::format("% ld", static_cast<long>(_state.score));
	_ui.cellText(_text.get(kTextScorePrefix) + score + _text.get(kTextScoreSuffix), 0, 22, 14);

	if (_showActiveTarget) {
		const char *target = activeTargetName();
		if (target)
			_ui.cellText(target, 0, 21, 15, 31);
	}
	if (_panel == kMenu) {
		const Common::Point origin = _ui.drawVerbWindow(_state.cursorGridX, kVerbLoadGame + 1);
		for (int i = 0; i <= kVerbLoadGame; ++i)
			_ui.cellText(_text.verbName(i), origin.x, origin.y + i, i == _menuIndex ? 15 : 14, 10);
	}
	drawInventory();
}

void Grandad1Game::drawNarrative() {
	// The one-cell border leaves 34 columns for the story.
	const int bottom = _endingMode ? 21 : 23;
	_ui.bar(16, 16, 303, bottom * 8 + 7, 0);
	_font.drawBorder(*_screen.surfacePtr(), 16, 16, 296, bottom * 8, 1, 14, 0);
	_ui.cellText(_text.get(_endingMode ? kTextEndingHeading : kTextPlotHeading), 15, 3, 14);
	const Common::String &text = _text.get(_endingMode ? kTextEnding : kTextPlot);
	int row = 5;
	uint start = 0;
	for (uint i = 0; i <= text.size(); ++i) {
		if (i == text.size() || text[i] == '\n' || i - start == 34) {
			_ui.cellText(text.substr(start, i - start), 3, row++, 14, 34);
			start = i + (i < text.size() && text[i] == '\n' ? 1 : 0);
		}
	}
	if (_endingMode)
		_ui.cellText(_text.get(kTextThanksForPlaying), 6, 20, 14);
	_narrativePresented = true;
}

void Grandad1Game::drawLucyEnding() {
	// Lucy's final reply replaces the chair and status display.
	drawMaskPatch(258, 13, 320, 73, 258, 77);
	_ui.window(8, 32, 192, 120);
	Common::Array<Common::String> lines;
	Grandad::layoutText(_message, 20, lines);
	for (uint i = 0; i < lines.size(); ++i)
		_ui.cellText(lines[i], 2, 5 + i, 14);
}

void Grandad1Game::drawLiftArrival() {
	// The chair appears at a fixed position until the lift message closes.
	if (_state.roomHotspotGrid[kRoomCellar][3][2] == 9)
		drawMaskPatch(53, 24, 188, 132, 53, 24);
	_sprites.blit(_screen, _state.wheelchairFrame, 74, 88);
	_ui.window(160, 64, 319, 128);
	Common::Array<Common::String> lines;
	Grandad::layoutText(_message, 18, lines);
	for (uint i = 0; i < lines.size(); ++i)
		_ui.cellText(lines[i], 21, 9 + i, 14);
}

void Grandad1Game::drawGameMessage() {
	Common::Array<Common::String> lines;
	Grandad::layoutText(_message, 30, lines);
	switch (_messageWindow) {
	case kShockWindow:
		_ui.window(32, 144, 288, 184);
		for (uint i = 0; i < lines.size(); ++i)
			_ui.cellText(lines[i], 5, 19 + i);
		break;
	case kCodeReplyWindow:
		_ui.window(32, 32, 288, 96);
		for (uint i = 0; i < lines.size(); ++i)
			_ui.cellText(lines[i], (40 - (int)lines[i].size()) / 2, 6 + 2 * i);
		break;
	case kSayWindow:
		_ui.drawSayWindow(lines);
		break;
	}
}

void Grandad1Game::drawGameUi() {
	if (!_message.empty())
		drawGameMessage();
	if (_panel == kReplies) {
		// Reply windows overlap the description by one row.
		const bool butter = _choiceKind == kChoiceLucyButter;
		const bool apology = _choiceKind == kChoiceNurseApology;
		const int firstRow = butter || apology ? 10 : 8;
		Common::Array<Common::String> options[3];
		int row = firstRow;
		for (int i = 0; i < choiceCount(); ++i) {
			Grandad::layoutText(choiceText(i), 30, options[i]);
			row += options[i].size() + 1;
		}
		_ui.window(40, 40, 296, row * 8);
		if (butter) {
			_ui.cellText(_text.get(kTextLucyAsideFirst), 6, 6);
			_ui.cellText(_text.get(kTextLucyAsideSecond), 6, 7);
		}

		if (apology) {
			_ui.cellText(_text.get(kTextNurseAsideFirst), 6, 6);
			_ui.cellText(_text.get(kTextNurseAsideSecond), 6, 7);
			_ui.cellText(_text.get(kTextNurseAsideThird), 6, 8);
		} else if (_choiceKind == kChoiceNurseLeaving) {
			_ui.cellText(_text.get(kTextYouSay), 6, 6);
		} else if (choiceCount() == 2) {
			_ui.cellText(_choiceKind == kChoiceEngineSaveConfirm ? "Save current position?" : "Load a saved position?", 6, 6);
		} else {
			_ui.cellText(_text.get(kTextYouReply), 6, firstRow - 2);
		}
		row = firstRow;
		for (int i = 0; i < choiceCount(); ++i) {
			for (uint j = 0; j < options[i].size(); ++j)
				_ui.cellText(options[i][j], 6, row++, i == _choiceCursor ? 15 : 14, 30);
			++row;
		}
	}
	// The six-line cellar message already contains the input prompt.
	if (_panel == kSecurityCode)
		_ui.cellText(_textEntryBuffer, 16, 10, 15, 6);
}

} // namespace Grandad1

} // namespace Stos
