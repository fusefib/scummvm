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

#include "earthrise/input.h"

#include "earthrise/resident_ui.h"

namespace Earthrise {

static const int kMaxCommandLength = 38;

static bool acceptsEditorByte(byte value) {
	// COMSUBS:4330..433C checks the supported profile's 69-byte character
	// list at 4094. Caret is available through DOKEY, not ordinary typing.
	static const char kAllowed[] =
		"abcdefghijklmnopqrstuvwxyz"
		"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
		"0123456789 ',./?\\";
	for (uint index = 0; kAllowed[index]; ++index) {
		if ((byte)kAllowed[index] == value)
			return true;
	}
	return false;
}

CommandLineEditor::CommandLineEditor(GameState &state)
	: _commandString(state.character.commandString), _cursor(state.commandCursor), _hideTrailingCaret(false) {
}

void CommandLineEditor::initializeRecall(Common::Array<byte> command) {
	_lastCommand = Common::move(command);
	_cursor = 0;
	_hideTrailingCaret = false;
}

void CommandLineEditor::feed(byte ascii, Common::String &submitted) {
	if (ascii == 8) {
		if (_commandString[0]) {
			--_commandString[0];
			--_cursor;
			_hideTrailingCaret = false;
		}
		return;
	}
	if (ascii == 13) {
		if (_cursor <= 0)
			return;
		_cursor = 0;
		const char *text = (const char *)_commandString + 1;
		submitted = Common::String(text, Common::strnlen(text, _commandString[0]));
		// COMSUBS:4304..4309 assigns LASTCOM, then clears only the Pascal length.
		_lastCommand.assign(_commandString + 1, _commandString + 1 + _commandString[0]);
		_commandString[0] = 0;
		_hideTrailingCaret = false;
		return;
	}
	// MOVE uses GETKEY(0), preserving case (INPUT:0016..0037). SETCOM
	// compares words without changing the editor or LASTCOM.
	if (!acceptsEditorByte(ascii) || _cursor >= kMaxCommandLength ||
			_commandString[0] == kCommandStorageSize - 1)
		return;
	++_cursor;
	++_commandString[0];
	_commandString[_commandString[0]] = ascii;
	_hideTrailingCaret = false;
}

void CommandLineEditor::submitPendingCaret(Common::String &submitted) {
	// A pending defined-key marker submits before MOVE's ordinary key poll.
	// A lone marker clears itself without replacing LASTCOM.
	if (_cursor <= 0 || _cursor >= (int16)kCommandStorageSize ||
			_commandString[_cursor] != '^')
		return;
	if (_cursor <= _commandString[0]) {
		for (uint i = _cursor; i < _commandString[0]; ++i)
			_commandString[i] = _commandString[i + 1];
		--_commandString[0];
	}
	--_cursor;
	_hideTrailingCaret = false;
	feed(13, submitted);
}

void CommandLineEditor::replace(const Common::Array<byte> &command, bool hideTrailingCaret) {
	// COMSUBS:3F28..3F79 recalls a full Pascal string through SYSTEM:064E.
	// The 38-character CUR limit belongs to typed append, not assignment.
	const uint length = MIN<uint>(command.size(), kCommandStorageSize - 1);
	_commandString[0] = length;
	for (uint i = 0; i < length; ++i)
		_commandString[i + 1] = command[i];
	_cursor = length;
	// DOKEY retains the full string but omits its final marker only from
	// the displayed copy (KEYPROCS:2930..297C). Other replacements stay visible.
	_hideTrailingCaret = hideTrailingCaret && length && _commandString[length] == '^';
}

void CommandLineEditor::recall() {
	replace(_lastCommand);
}

void CommandLineEditor::clear() {
	_commandString[0] = 0;
	_cursor = 0;
	_hideTrailingCaret = false;
}

bool isMovementInput(const Common::Event &event) {
	if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)
		return event.customType >= kInputActionMoveUp && event.customType <= kInputActionMacroAltJ;
	if (event.type != Common::EVENT_KEYDOWN)
		return false;
	// BIOS modifier changes do not put a keystroke in the GETKEY queue.
	switch (event.kbd.keycode) {
	case Common::KEYCODE_LSHIFT:
	case Common::KEYCODE_RSHIFT:
	case Common::KEYCODE_LCTRL:
	case Common::KEYCODE_RCTRL:
	case Common::KEYCODE_LALT:
	case Common::KEYCODE_RALT:
	case Common::KEYCODE_MODE:
		return false;
	default:
		return true;
	}
}

bool acceptsSayItInput(byte ascii, uint16 scanCode) {
	// OUTPUT:0746..075C also governs PAUSE's code-zero accented SAYIT.
	return ascii == 13 || ascii == 32 || (ascii == 27 && scanCode == 0);
}

bool readModalKey(const Common::Event &event, byte &ascii, uint16 &scanCode) {
	scanCode = 0;
	if (event.type == Common::EVENT_KEYDOWN) {
		ascii = event.kbd.ascii & 0xFF;
		return true;
	}
	if (event.type != Common::EVENT_CUSTOM_ENGINE_ACTION_START)
		return false;
	switch (event.customType) {
	case kInputActionMoveUp:
		ascii = 27;
		scanCode = kMenuUpScan;
		return true;
	case kInputActionMoveDown:
		ascii = 27;
		scanCode = kMenuDownScan;
		return true;
	case kInputActionSubmitCommand:
		ascii = 13;
		return true;
	case kInputActionClearCommand:
		ascii = 27;
		return true;
	case kInputActionEraseCharacter:
		ascii = 8;
		return true;
	default:
		return false;
	}
}

} // End of namespace Earthrise
