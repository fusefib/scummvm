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

#include "earthrise/earthrise.h"

#include "common/util.h"

namespace Earthrise {

namespace {

static const uint kSpeedOptionCount = kTextSpeedSlowOption - kTextSpeedFastOption + 1;

} // End of anonymous namespace

bool EarthriseEngine::text(GameTextId id, Common::Array<byte> &out) const {
	return _text.read(id, out);
}

bool EarthriseEngine::text(GameTextId id, Common::String &out) const {
	return _text.read(id, out);
}

bool EarthriseEngine::openSpeedMenu() {
	Common::String title;
	return text(kTextSpeedTitle, title) &&
			openRoomMenu(title, kTextSpeedFastOption, kSpeedOptionCount, 10, 10);
}

bool EarthriseEngine::executeCommand(const Common::String &command) {
	const uint16 room = _state.character.room;
	const bool regular = _state.inventory[kInventoryRegularScrewdriver] || (room == 19 && !_state.flags[kFlagForcefieldsActive]);
	const bool phillips = _state.inventory[kInventoryPhillipsScrewdriver] || (room == 39 && _state.flags[kFlagMultiuse42]);
	ParsedCommand parsed(_vocabulary);
	const ParsedCommand::Result result = parsed.parse(command, room, regular, phillips);
	if (result == ParsedCommand::kPostprocessError)
		return false;
	if (result == ParsedCommand::kUnknownWord) {
		Common::Array<byte> prefix, suffix;
		if (!text(kTextUnknownWordPrefix, prefix) || !text(kTextUnknownWordSuffix, suffix))
			return false;
		prefix.push_back(parsed.unknownWord);
		prefix.push_back(suffix);
		_status.swap(prefix);
		return true;
	}
	if (result == ParsedCommand::kScrewdriverUnavailable) {
		if (!sayRoomText(kTextScrewdriverUnavailable))
			return false;
	} else if (result == ParsedCommand::kChooseScrewdriver) {
		byte selection;
		if (!roomMenu(kTextScrewdriverChoiceTitle, kTextScrewdriverRegularOption, 2, 2, 2, selection) ||
				!parsed.selectScrewdriver(room, selection))
			return false;
	}

	if (parsed.matchesExactly("SAVE") || parsed.matchesExactly("SAVE GAME")) {
		chooseNativeSave(true);
		return true;
	}
	if (parsed.matchesExactly("RESTORE") || parsed.matchesExactly("RESTORE GAME")) {
		chooseNativeSave(false);
		return true;
	}
	if (parsed.matchesExactly("CLEAR SAVES"))
		return clearSaves();
	if (parsed.matchesExactly("QUIT"))
		return confirmGameAction(false);
	if (parsed.matchesExactly("RESTART") || parsed.matchesExactly("RESTART GAME"))
		return confirmGameAction(true);
	if (parsed.matchesExactly("HELP"))
		return showHelp();
	if (parsed.matchesExactly("DEFINE") || parsed.matches("DEFINE KEYS") ||
			parsed.matchesExactly("KEYS"))
		return defineKeys();
	if (parsed.matchesExactly("INVENTORY"))
		return showInventory();
	if (parsed.matches("EXAM WATCH") || parsed.matches("LOOK WRIST"))
		return _route.showWatch();
	if (parsed.matchesExactly("PAUSE"))
		return _route.pauseGame();
	if (parsed.matchesExactly("SPEED"))
		return openSpeedMenu();
	static const char *const kSpeedCommands[] = {"FAST", "NORMAL", "SLOW"};
	static const GameTextId kSpeedStatus[] = {kTextGlobalSpeedFast, kTextGlobalSpeedNormal, kTextGlobalSpeedSlow};
	for (uint i = 0; i < ARRAYSIZE(kSpeedCommands); ++i) {
		if (parsed.matchesExactly(kSpeedCommands[i])) {
			_state.character.speed = kSpeedFast - i;
			return text(kSpeedStatus[i], _status);
		}
	}
	return _route.command(parsed);
}

bool EarthriseEngine::readMoveInput() {
	if (_command.empty())
		_editor.submitPendingCaret(_command);
	return _movementKeys.empty() || handleKey(_movementKeys.pop());
}

bool EarthriseEngine::handleKey(const Common::Event &event) {
	const bool mapped = event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START;
	if (!mapped && event.type != Common::EVENT_KEYDOWN)
		return true;
	byte ascii = mapped ? 0 : event.kbd.ascii & 0xFF;
	if (_menuOpen || !_lines.empty()) {
		uint16 scanCode;
		if (!readModalKey(event, ascii, scanCode))
			return true;
		if (!_menuOpen) {
			if (acceptsSayItInput(ascii, scanCode)) {
				_lines.clear();
				return _route.dismiss();
			}
			return true;
		}
		if (!_menu.feed(ascii, scanCode))
			return true;
		const byte slot = _menu.acceptedSlot();
		_menuOpen = false;
		if (!slot)
			return text(kTextSpeedUnchanged, _status);
		Common::Array<byte> status;
		Common::Array<byte> choice, suffix;
		if (slot > kSpeedOptionCount || !text(kTextSpeedResultPrefix, status) ||
				!text((GameTextId)(kTextSpeedFastOption + slot - 1), choice) ||
				!text(kTextSpeedResultSuffix, suffix))
			return false;
		status.push_back(choice);
		status.push_back(suffix);
		_status.swap(status);
		_state.character.speed = kSpeedFast - (slot - 1);
		return true;
	}

	if (mapped) {
		const Common::CustomEventType action = event.customType;
		if (action >= kInputActionMoveUp && action <= kInputActionMoveUpLeft) {
			const uint16 direction = action - kInputActionMoveUp + kDirectionUp;
			_state.character.lastDirection = direction;
			_state.character.direction = _state.character.direction == direction ? (uint16)kDirectionNone : direction;
			return true;
		}
		if (action >= kInputActionMacroAltA && action <= kInputActionMacroAltJ) {
			const byte slot = action - kInputActionMacroAltA + 1;
			const Common::Array<byte> *value = _keys.read(slot);
			if (!value)
				return true;
			if (!value->empty()) {
				_editor.replace(*value, true);
			} else {
				Common::Array<byte> prefix, suffix;
				if (!text(kTextUndefinedUserKeyPrefix, prefix) || !text(kTextUndefinedUserKeySuffix, suffix))
					return false;
				prefix.push_back('A' + slot - 1);
				prefix.push_back(suffix);
				_status.swap(prefix);
			}
			return true;
		}

		switch (action) {
		case kInputActionClearCommand:
			_editor.clear();
			return true;
		case kInputActionRecallCommand:
			_editor.recall();
			return true;
		case kInputActionRestartGame:
		case kInputActionQuitGame:
			return confirmGameAction(action == kInputActionRestartGame);
		case kInputActionHelp:
			return showHelp();
		case kInputActionDefineKeys:
			return defineKeys();
		case kInputActionInventory:
			return showInventory();
		case kInputActionLookWatch:
			return _route.showWatch();
		case kInputActionPause:
			return _route.pauseGame();
		case kInputActionSaveGame:
		case kInputActionRestoreGame:
			chooseNativeSave(action == kInputActionSaveGame);
			return true;
		case kInputActionWearHelmet:
		case kInputActionRemoveHelmet:
			return helmet(action == kInputActionWearHelmet);
		case kInputActionSubmitCommand:
			ascii = 13;
			break;
		case kInputActionEraseCharacter:
			ascii = 8;
			break;
		default:
			return true;
		}
	} else if (ascii < ' ') {
		// In the command editor only mapped actions submit or erase.
		return true;
	}
	_editor.feed(ascii, _command);
	return true;
}

bool EarthriseEngine::helmet(bool wear) {
	GameTextId first;
	uint count = 1;
	bool success = false;
	if (wear) {
		if (_state.flags[kFlagHelmetWorn]) {
			first = kTextWearHelmetAlreadyWorn;
		} else if (!_state.inventory[kInventoryHelmet]) {
			first = kTextWearHelmetMissing;
		} else if (_state.flags[kFlagMultiuse41] && _state.character.room != 75) {
			first = kTextWearHelmetSeatedFirst;
			count = 2;
		} else if (!_state.inventory[kInventoryOxygenBottle]) {
			first = kTextWearHelmetWithoutBottleFirst;
			count = 5;
		} else {
			first = kTextWearHelmetSuccessFirst;
			count = 4;
			success = true;
		}
	} else if (!_state.flags[kFlagHelmetWorn] || !_state.inventory[kInventoryHelmet]) {
		first = kTextRemoveHelmetUnavailable;
	} else if (_state.flags[kFlagMultiuse41]) {
		first = kTextRemoveHelmetSeatedFirst;
		count = 3;
	} else {
		first = kTextRemoveHelmetSuccessFirst;
		count = 2;
		success = true;
	}
	if (!readRoomPassage(first, count))
		return false;
	// WEAR commits before SAYIT, REMOVE after the player's acknowledgment.
	if (success && wear)
		_state.flags[kFlagHelmetWorn] = true;
	if (!waitRoomDialog())
		return false;
	if (success && !wear)
		_state.flags[kFlagHelmetWorn] = false;
	return true;
}

} // End of namespace Earthrise
