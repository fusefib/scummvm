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

#include "common/config-manager.h"
#include "common/util.h"

namespace Stos {

namespace Grandad2 {

bool Grandad2Game::hasBlockingMessage() const {
	return _panel >= kFixedRowsMessage && _panel <= kRewindMessage;
}

bool Grandad2Game::hasGuardedSelection() const {
	return _panel == kRoomGet || _panel == kUse || _panel == kDialogue ||
	       _panel == kSaveConfirm || _panel == kLoadConfirm;
}

void Grandad2Game::clearMovementInput() {
	_directionKeys = 0;
	_directionPad = 0;
	_animationVbl = 0;
}

void Grandad2Game::interruptInput() {
	clearMovementInput();
	_heldConfirmButtons = 0;
	_awaitConfirmRelease = false;
	if (_endingMode || hasBlockingMessage() || hasGuardedSelection()) {
		_modalPresented = false;
		_sceneDirty = true;
	}
}

void Grandad2Game::pause(bool paused) {
	_paused = paused;
	_annotationDirty |= _showActiveTarget;
	if (!paused) {
		_showActiveTarget = ConfMan.getBool("grandad_active_target");
		_annotationDirty |= _showActiveTarget;
	}
	interruptInput();
}

bool Grandad2Game::handleInterruption(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_FOCUS_GAINED:
	case Common::EVENT_FOCUS_LOST:
		_hasFocus = event.type == Common::EVENT_FOCUS_GAINED;
		_annotationDirty |= _showActiveTarget;
		if (!_hasFocus)
			interruptInput();
		return true;
	case Common::EVENT_MAINMENU:
	case Common::EVENT_SCREEN_CHANGED:
		interruptInput();
		return true;
	default:
		return false;
	}
}

// The first nine bits track the keypad independently of the arrow keys.
static const int kArrowShift = 9;

static byte arrowDirection(Common::KeyCode key) {
	switch (key) {
	case Common::KEYCODE_UP:
		return Grandad::kStickUp;
	case Common::KEYCODE_DOWN:
		return Grandad::kStickDown;
	case Common::KEYCODE_LEFT:
		return Grandad::kStickLeft;
	case Common::KEYCODE_RIGHT:
		return Grandad::kStickRight;
	default:
		return 0;
	}
}

static uint16 movementKey(Common::KeyCode key) {
	return Grandad::keypadBit(key) | (arrowDirection(key) << kArrowShift);
}

static Common::KeyCode padKey(int button) {
	switch (button) {
	case Common::JOYSTICK_BUTTON_DPAD_UP:
		return Common::KEYCODE_UP;
	case Common::JOYSTICK_BUTTON_DPAD_DOWN:
		return Common::KEYCODE_DOWN;
	case Common::JOYSTICK_BUTTON_DPAD_LEFT:
		return Common::KEYCODE_LEFT;
	case Common::JOYSTICK_BUTTON_DPAD_RIGHT:
		return Common::KEYCODE_RIGHT;
	default:
		return Common::KEYCODE_INVALID;
	}
}

byte Grandad2Game::heldDirections() const {
	return Grandad::directions(_directionKeys, _directionPad | (_directionKeys >> kArrowShift));
}

// Track each source independently so overlapping presses cannot skip a panel.
static byte confirmButton(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_KEYDOWN:
	case Common::EVENT_KEYUP:
		switch (event.kbd.keycode) {
		case Common::KEYCODE_SPACE:
			return 1;
		case Common::KEYCODE_RETURN:
			return 2;
		case Common::KEYCODE_KP_ENTER:
			return 4;
		default:
			return 0;
		}
	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_LBUTTONUP:
		return 8;
	case Common::EVENT_JOYBUTTON_DOWN:
	case Common::EVENT_JOYBUTTON_UP:
		return event.joystick.button == Common::JOYSTICK_BUTTON_A ? 16 : 0;
	default:
		return 0;
	}
}

static Common::KeyCode selectionKey(const Common::Event &event) {
	if (event.type == Common::EVENT_KEYDOWN && !event.kbdRepeat)
		return event.kbd.keycode;
	if (event.type == Common::EVENT_JOYBUTTON_DOWN) {
		if (event.joystick.button == Common::JOYSTICK_BUTTON_B)
			return Common::KEYCODE_UNDO;
		return padKey(event.joystick.button);
	}
	return Common::KEYCODE_INVALID;
}

void Grandad2Game::handleEvent(const Common::Event &event) {
	if (handleInterruption(event) || _paused || _endingMode)
		return;
	if (_titleMode && event.type == Common::EVENT_KEYDOWN && event.kbd.keycode != Common::KEYCODE_SPACE)
		return;
	if (event.type == Common::EVENT_KEYUP)
		_directionKeys &= ~movementKey(event.kbd.keycode);
	if (event.type == Common::EVENT_JOYBUTTON_UP)
		_directionPad &= ~arrowDirection(padKey(event.joystick.button));

	const byte button = confirmButton(event);
	const byte held = _heldConfirmButtons;
	const bool down = event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_LBUTTONDOWN ||
	                  event.type == Common::EVENT_JOYBUTTON_DOWN;
	if (down)
		_heldConfirmButtons |= button;
	else
		_heldConfirmButtons &= ~button;
	const bool keyRepeat = event.type == Common::EVENT_KEYDOWN && event.kbdRepeat;
	const bool confirm = button && down && !held && !keyRepeat;

	if (_titleMode) {
		if (_hasFocus && confirm)
			_opening.press(_title.paletteWords(), _music.isPlaying());
	} else if (hasBlockingMessage()) {
		acknowledgeMessage(confirm, event.type == Common::EVENT_KEYDOWN && !keyRepeat && !held);
	} else if (_awaitConfirmRelease) {
		_awaitConfirmRelease = _heldConfirmButtons != 0;
	} else if (hasGuardedSelection()) {
		if (_modalPresented)
			handleSelection(selectionKey(event), confirm);
	} else if (!(down && button && ((held & button) || keyRepeat))) {
		handlePlayInput(event);
	}
}

void Grandad2Game::handleSelection(Common::KeyCode key, bool confirm) {
	if (_panel == kRoomGet || _panel == kUse) {
		if (confirm)
			acceptInventory();
		else
			navigateInventory(key);
	} else if (!confirm) {
		navigateChoice(key);
	} else if (_panel == kDialogue) {
		_panel = kWalking;
		resolveChoice(_cursor);
		finishAction();
	} else {
		acceptHostChoice();
	}
}

void Grandad2Game::navigateInventory(Common::KeyCode key) {
	const bool dismiss = _panel == kInventory && (key == Common::KEYCODE_SPACE || key == Common::KEYCODE_RETURN);
	if (key == Common::KEYCODE_ESCAPE || dismiss || (_panel == kUse && key == Common::KEYCODE_UNDO)) {
		_panel = kWalking;
	} else if (key == Common::KEYCODE_UP || key == Common::KEYCODE_DOWN) {
		if (_menuItemCount)
			_cursor = (_cursor + (key == Common::KEYCODE_UP ? _menuItemCount - 1 : 1)) % _menuItemCount;
	} else {
		return;
	}
	_sceneDirty = true;
}

void Grandad2Game::navigateChoice(Common::KeyCode key) {
	// Unlike inventory lists, choices clamp and require a redraw before confirmation.
	const int count = _panel == kDialogue ? ARRAYSIZE(_conversation->options) : 2;
	if (_panel != kDialogue && (key == Common::KEYCODE_ESCAPE || key == Common::KEYCODE_UNDO)) {
		_panel = kWalking;
	} else if (key == Common::KEYCODE_UP && _cursor > 0) {
		--_cursor;
	} else if (key == Common::KEYCODE_DOWN && _cursor < count - 1) {
		++_cursor;
	} else {
		return;
	}
	_modalPresented = false;
	_sceneDirty = true;
}

void Grandad2Game::handlePlayInput(const Common::Event &event) {
	const bool walking = !_fatalMode && _panel == kWalking;
	if (event.type == Common::EVENT_KEYDOWN) {
		if (event.kbdRepeat)
			return;
		const uint16 direction = movementKey(event.kbd.keycode);
		if (walking && direction) {
			_directionKeys |= direction;
			_message.clear();
			return;
		}
		clearMovementInput();
		handleKey(event.kbd.keycode);
	} else if (event.type == Common::EVENT_JOYBUTTON_DOWN) {
		const Common::KeyCode key = padKey(event.joystick.button);
		if (walking && key != Common::KEYCODE_INVALID) {
			_directionPad |= arrowDirection(key);
			_message.clear();
			return;
		}
		clearMovementInput();
		if (key != Common::KEYCODE_INVALID)
			handleKey(key);
		else if (event.joystick.button == Common::JOYSTICK_BUTTON_A)
			handleKey(_panel == kWalking ? Common::KEYCODE_SPACE : Common::KEYCODE_RETURN);
	} else if (event.type == Common::EVENT_LBUTTONDOWN) {
		clearMovementInput();
		if (_fatalMode)
			handleKey(Common::KEYCODE_RETURN);
		else if (_panel == kWalking || _panel == kMenu) {
			_panel = kMenu;
			_cursor = _state.actionSlot;
			_sceneDirty = true;
		}
	}
}

void Grandad2Game::handleTerminalKey(Common::KeyCode key) {
	if (key == Common::KEYCODE_ESCAPE) {
		_panel = kWalking;
		_textEntryBuffer.clear();
		_message.clear();
	} else if (key == Common::KEYCODE_BACKSPACE && !_textEntryBuffer.empty()) {
		_textEntryBuffer.deleteLastChar();
	} else if (key == Common::KEYCODE_RETURN || key == Common::KEYCODE_KP_ENTER) {
		resolveTextEntry(_textEntryBuffer);
		finishAction();
	} else if (key >= Common::KEYCODE_0 && key <= Common::KEYCODE_9 && _textEntryBuffer.size() < 4) {
		_textEntryBuffer += static_cast<char>('0' + key - Common::KEYCODE_0);
	}
	_sceneDirty = true;
}

void Grandad2Game::handleKey(Common::KeyCode key) {
	if (_fatalMode) {
		if (key == Common::KEYCODE_RETURN || key == Common::KEYCODE_KP_ENTER ||
		    key == Common::KEYCODE_SPACE || key == Common::KEYCODE_ESCAPE)
			startNewGame();
	} else if (_panel == kUserCode || _panel == kCommandCode) {
		handleTerminalKey(key);
	} else if (_panel == kInventory) {
		navigateInventory(key);
	} else if (_panel == kMenu) {
		if (key == Common::KEYCODE_ESCAPE || key == Common::KEYCODE_SPACE)
			_panel = kWalking;
		else if (key == Common::KEYCODE_UP)
			_cursor = (_cursor + kActionCount - 1) % kActionCount;
		else if (key == Common::KEYCODE_DOWN)
			_cursor = (_cursor + 1) % kActionCount;
		else if (key == Common::KEYCODE_RETURN || key == Common::KEYCODE_KP_ENTER)
			executeMenuAction();
		_sceneDirty = true;
	} else if (key == Common::KEYCODE_SPACE || key == Common::KEYCODE_TAB) {
		_panel = kMenu;
		_cursor = _state.actionSlot;
		_sceneDirty = true;
	}
}

} // namespace Grandad2

} // namespace Stos
