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

#include "stos/grandad2/game.h"

#include "common/util.h"

namespace Stos {

namespace Grandad2 {

void Grandad2Game::drawAuthoredMessage() {
	Common::Array<Common::String> rows;
	if (_panel == kExplicitRowsMessage) {
		// The item name can extend the last printed row beyond 30 columns.
		Grandad::layoutText(_message, 30, rows);
		_ui.window(32, 32, 288, 48 + rows.size() * 8);
		for (uint row = 0; row < rows.size(); ++row)
			_ui.cellText(rows[row], 5, 5 + row);
	} else if (_panel == kPlateClueMessage) {
		_ui.window(32, 32, 288, 180);
		for (uint start = 0; start < _message.size(); start += 30)
			_ui.cellText(_message.substr(start, 30), 5, 5 + start / 30);
		// SCREEN COPY aligns the plate to x=112 and includes colour zero.
		copyMaskPatch(0, 0, 95, 79, 112, 80, false);
	} else {
		for (uint start = 0; start < _message.size(); start += 30)
			rows.push_back(_message.substr(start, 30));
		_ui.drawSayWindow(rows);
	}
	_modalPresented = true;
}

void Grandad2Game::drawDialogueChoices() const {
	// Leave a blank line after each reply, including the last one.
	Common::Array<Common::String> rows[ARRAYSIZE(_conversation->options)];
	int bottom = 8;
	for (uint i = 0; i < ARRAYSIZE(rows); ++i) {
		const Common::String &option = _text[_conversation->options[i]];
		if (option.contains('\n'))
			Grandad::layoutText(option, 30, rows[i]);
		else
			rows[i].push_back(option);
		bottom += rows[i].size() + 1;
	}

	_ui.window(40, 40, 296, bottom * 8);
	_ui.cellText(_text[_conversation->prompt], 6, 6);
	int y = 8;
	for (int i = 0; i < ARRAYSIZE(rows); ++i) {
		for (uint row = 0; row < rows[i].size(); ++row)
			_ui.cellText(rows[i][row], 6, y++, i == _cursor ? 15 : 14);
		++y;
	}
}

void Grandad2Game::drawTerminal() const {
	_ui.window(32, 32, 288, 136);
	Common::Array<Common::String> rows;
	Grandad::layoutText(_text[kTextComputerReady], 30, rows);
	for (uint i = 0; i < rows.size(); ++i)
		_ui.cellText(rows[i], 5, 5 + i);

	// The first code stays visible while entering the command.
	_ui.cellText(_text[kTextUserPrompt], 5, 9);
	if (_panel == kUserCode) {
		_ui.cellText(_textEntryBuffer, 15, 9, 15);
	} else {
		_ui.cellText(_userCode, 15, 9);
		_ui.cellText(_message, 5, 10);
		_ui.cellText(_text[kTextCommandPrompt], 5, 11);
		_ui.cellText(_textEntryBuffer, 18, 11, 15);
	}
}

void Grandad2Game::drawInventory() {
	if (!_menuItemCount) {
		_ui.window(32, 32, 248, 56);
		_ui.cellText(_text[kTextEmptyInventory], 5, 5, 14, 26);
		return;
	}

	const Common::Point origin = _ui.drawInventoryWindow(_state.cursorGridX, _panel == kRoomGet, _menuItemCount);
	for (int i = 0; i < _menuItemCount; ++i) {
		const bool selected = _panel != kInventory && i == _cursor;
		_ui.cellText(_text.itemName(_menuItems[i]), origin.x, origin.y + i, selected ? 15 : 14, 20);
	}
	if (_panel != kInventory)
		_modalPresented = true;
}

void Grandad2Game::drawEnding() {
	_ui.window(32, 32, 288, 180);
	_ui.cellText(_text[kTextWon], 14, 6, 14, 30);

	Common::Array<Common::String> rows;
	Grandad::layoutText(_text[kTextSandwiches], 30, rows);
	for (uint i = 0; i < rows.size(); ++i)
		_ui.cellText(rows[i], 5, 8 + i, 14, 30);
	rows.clear();
	Grandad::layoutText(_text[kTextCongratulations], 30, rows);
	for (uint i = 0; i < rows.size(); ++i)
		_ui.cellText(rows[i], 5, 15 + i, 14, 30);

	const Common::String score = Common::String::format("% ld", static_cast<long>(_state.score));
	_ui.cellText(_text[kTextFinalScore] + score + _text[kTextScoreLimit], 5, 19, 14, 30);
}

void Grandad2Game::drawMessageBox() const {
	if (_message.empty())
		return;
	Common::Array<Common::String> rows;
	Grandad::layoutText(_message, 30, rows);
	const int top = 20 - rows.size();
	_ui.window(32, top * 8 - 8, 288, 168);
	for (uint i = 0; i < rows.size(); ++i)
		_ui.cellText(rows[i], 5, top + i, 14, 30);
}

void Grandad2Game::drawStatusAndMenus() {
	if (_showActiveTarget && annotationsVisible()) {
		const char *name = activeTargetName();
		if (name)
			_ui.cellText(name, 0, 21);
	}
	_ui.cellText(_text.score(_state.score), 0, 22, 14, 16);

	switch (_panel) {
	case kMenu: {
		const bool jakeHidden = _state.currentRoom == kRoomPark && _state.targetCode == 2 && _animation.phase < kJakeAppears;
		const bool person = !jakeHidden && isPersonTarget(_state.targetCode);
		const TextId labels[] = {
			person ? kTextTalk : kTextLook, kTextGet, person ? kTextGive : kTextUse,
			kTextInventory, kTextSave, kTextLoad, kTextEngine
		};
		const Common::Point origin = _ui.drawVerbWindow(_state.cursorGridX, ARRAYSIZE(labels));
		for (int i = 0; i < ARRAYSIZE(labels); ++i)
			_ui.cellText(_text[labels[i]], origin.x, origin.y + i, i == _cursor ? 15 : 14, 10);
		break;
	}
	case kInventory:
	case kRoomGet:
	case kUse:
		drawInventory();
		break;
	case kUserCode:
	case kCommandCode:
		drawTerminal();
		return;
	case kDialogue:
		drawDialogueChoices();
		_modalPresented = true;
		return;
	case kSaveConfirm:
	case kLoadConfirm:
		_ui.window(32, 72, 288, 128);
		_ui.cellText(_panel == kSaveConfirm ? "Save current position?" : "Load a saved position?", 5, 10);
		_ui.cellText("No thanks", 5, 12, _cursor == 0 ? 15 : 14);
		_ui.cellText("Yes please", 5, 14, _cursor == 1 ? 15 : 14);
		_modalPresented = true;
		break;
	default:
		break;
	}
	drawMessageBox();
}

} // namespace Grandad2

} // namespace Stos
