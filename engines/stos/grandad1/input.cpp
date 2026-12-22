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

#include "stos/presenter.h"

#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/util.h"

namespace Stos {

namespace Grandad1 {

enum Stick {
	kStickUp    = 1,
	kStickDown  = 2,
	kStickLeft  = 4,
	kStickRight = 8
};

static uint16 keypadBit(Common::KeyCode key) {
	// Keep diagonals independent of separately held cardinal keys.
	if (key < Common::KEYCODE_KP1 || key > Common::KEYCODE_KP9 || key == Common::KEYCODE_KP5)
		return 0;
	return 1 << (key - Common::KEYCODE_KP1);
}

static byte directions(uint16 keys) {
	byte stick = 0;
	if (keys & ((1 << 0) | (1 << 3) | (1 << 6)))
		stick |= kStickLeft;
	if (keys & ((1 << 2) | (1 << 5) | (1 << 8)))
		stick |= kStickRight;
	if (keys & ((1 << 6) | (1 << 7) | (1 << 8)))
		stick |= kStickUp;
	if (keys & ((1 << 0) | (1 << 1) | (1 << 2)))
		stick |= kStickDown;

	// Resolve opposite directions only after combining all held inputs.
	if ((stick & kStickLeft) && (stick & kStickRight))
		stick &= ~(kStickLeft | kStickRight);
	if ((stick & kStickUp) && (stick & kStickDown))
		stick &= ~(kStickUp | kStickDown);
	return stick;
}

static bool isConfirmKey(Common::KeyCode key) {
	return key == Common::KEYCODE_RETURN || key == Common::KEYCODE_KP_ENTER || key == Common::KEYCODE_SPACE;
}

static bool isFirePress(const Common::Event &event) {
	return event.type == Common::EVENT_LBUTTONDOWN ||
	       (event.type == Common::EVENT_JOYBUTTON_DOWN && event.joystick.button == Common::JOYSTICK_BUTTON_A);
}

static bool isConfirmPress(const Common::Event &event) {
	return isFirePress(event) || (event.type == Common::EVENT_KEYDOWN && isConfirmKey(event.kbd.keycode));
}

static bool isConfirmRelease(const Common::Event &event) {
	return event.type == Common::EVENT_LBUTTONUP ||
	       (event.type == Common::EVENT_JOYBUTTON_UP && event.joystick.button == Common::JOYSTICK_BUTTON_A) ||
	       (event.type == Common::EVENT_KEYUP && isConfirmKey(event.kbd.keycode));
}

static Common::KeyCode navigationKey(Common::KeyCode key) {
	// The D-pad is mapped to keypad keys, even when a menu is open.
	switch (key) {
	case Common::KEYCODE_KP8: return Common::KEYCODE_UP;
	case Common::KEYCODE_KP2: return Common::KEYCODE_DOWN;
	case Common::KEYCODE_KP4: return Common::KEYCODE_LEFT;
	case Common::KEYCODE_KP6: return Common::KEYCODE_RIGHT;
	default: return key;
	}
}

void Grandad1Game::resetHeldInput() {
	_shockAwaitRelease = false;
	_fireButtons = 0;
	_directionKeys = 0;
	_spaceHeld = false;
	_titleSpacePending = false;
	_narrativeAwaitRelease = false;
	_actionAwaitRelease = false;
	if (_panel == kInventory || _panel == kReplies || !_message.empty()) {
		_inventoryPresented = false;
		_sceneDirty = true;
	}
}

void Grandad1Game::pause(bool paused) {
	_music.pause(paused);
	_paused = paused;
	resetHeldInput();
	if (!paused) {
		const bool showTarget = ConfMan.getBool("grandad_active_target");
		_sceneDirty |= _showActiveTarget != showTarget;
		_showActiveTarget = showTarget;
	}
}

uint16 Grandad1Game::updateHeldInput(Common::Event &event) {
	const bool keyDown = event.type == Common::EVENT_KEYDOWN;
	const bool keyUp = event.type == Common::EVENT_KEYUP;
	uint16 direction = keyDown || keyUp ? keypadBit(event.kbd.keycode) : 0;
	if (keyUp)
		_directionKeys &= ~direction;
	if ((keyDown && !direction) || event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_JOYBUTTON_DOWN)
		_directionKeys = 0;
	if (_titleMode || _panel != kWalking || _fatalMode || _endingMode || _introTick == 2 || !_message.empty()) {
		_directionKeys = 0;
		if (keyDown)
			event.kbd.keycode = navigationKey(event.kbd.keycode);
		direction = 0;
	}

	if (event.type == Common::EVENT_LBUTTONDOWN)
		_fireButtons |= 1;
	else if (event.type == Common::EVENT_LBUTTONUP)
		_fireButtons &= ~1;
	else if (event.type == Common::EVENT_JOYBUTTON_DOWN && event.joystick.button == Common::JOYSTICK_BUTTON_A)
		_fireButtons |= 2;
	else if (event.type == Common::EVENT_JOYBUTTON_UP && event.joystick.button == Common::JOYSTICK_BUTTON_A)
		_fireButtons &= ~2;
	else if ((keyDown || keyUp) && event.kbd.keycode == Common::KEYCODE_SPACE)
		_spaceHeld = keyDown;
	return direction;
}

bool Grandad1Game::handleShockEvent(const Common::Event &event) {
	// A press during the flashes must be released before the death message.
	if (isConfirmRelease(event) && !_fireButtons && !_spaceHeld)
		_shockAwaitRelease = false;
	if (_shockStep < kShockSteps || !_shockPresented) {
		if (isConfirmPress(event))
			_shockAwaitRelease = true;
		return true;
	}
	return _shockAwaitRelease;
}

void Grandad1Game::handleEvent(const Common::Event &input) {
	if (input.type == Common::EVENT_FOCUS_LOST || input.type == Common::EVENT_MAINMENU ||
	    input.type == Common::EVENT_SCREEN_CHANGED) {
		resetHeldInput();
		return;
	}
	if (_paused)
		return;

	Common::Event event = input;
	if (event.type == Common::EVENT_KEYDOWN) {
		// NumLock digits take precedence over D-pad aliases in the cellar.
		if (_panel == kSecurityCode && event.kbd.ascii >= '0' && event.kbd.ascii <= '9')
			event.kbd.keycode = static_cast<Common::KeyCode>(Common::KEYCODE_0 + event.kbd.ascii - '0');
		const Common::KeyCode key = event.kbd.keycode;
		if (event.kbdRepeat && (isConfirmKey(key) || key == Common::KEYCODE_TAB || key == Common::KEYCODE_ESCAPE))
			return;
	}

	const uint16 direction = updateHeldInput(event);
	if (_shockStep >= 0 && handleShockEvent(event))
		return;
	if (_titleMode) {
		// The title samples fire on the next VBL but remembers a Space tap.
		if (event.type == Common::EVENT_KEYDOWN && event.kbd.keycode == Common::KEYCODE_SPACE)
			_titleSpacePending = true;
		return;
	}
	if (handleNarrativeEvent(event))
		return;
	if (_actionAwaitRelease) {
		const bool cancel = event.type == Common::EVENT_KEYUP && event.kbd.keycode == Common::KEYCODE_ESCAPE;
		if ((cancel || isConfirmRelease(event)) && !_fireButtons && !_spaceHeld)
			_actionAwaitRelease = false;
		return;
	}
	if (handleInventoryEvent(event) || handleGameMessage(event))
		return;

	if (event.type == Common::EVENT_KEYDOWN) {
		if (!direction)
			handleKey(event.kbd.keycode);
		else if (!event.kbdRepeat)
			_directionKeys |= direction;
	} else if (isFirePress(event)) {
		if (_panel != kWalking)
			handleKey(Common::KEYCODE_RETURN);
		else {
			_actionAwaitRelease = true;
			openMenu();
		}
	}
}

void Grandad1Game::moveFromKeypad() {
	const byte stick = directions(_directionKeys);
	const int y = (stick & kStickDown) ? 1 : (stick & kStickUp) ? -1 : 0;
	if (stick & kStickRight)
		move(kDirRight, y);
	else if (stick & kStickLeft)
		move(kDirLeft, y);
	else if (y)
		move(y > 0 ? kDirDown : kDirUp);
}

void Grandad1Game::handleTextEntryKey(Common::KeyCode key) {
	if (key == Common::KEYCODE_ESCAPE) {
		_panel = kWalking;
		_textEntryBuffer.clear();
		_message.clear();
	} else if (key == Common::KEYCODE_BACKSPACE && !_textEntryBuffer.empty()) {
		_textEntryBuffer = _textEntryBuffer.substr(0, _textEntryBuffer.size() - 1);
	} else if (key == Common::KEYCODE_RETURN || key == Common::KEYCODE_KP_ENTER) {
		acceptTextEntry();
		return;
	} else if (key >= Common::KEYCODE_0 && key <= Common::KEYCODE_9 &&
	           _textEntryBuffer.size() < 6) {
		_textEntryBuffer += static_cast<char>('0' + key - Common::KEYCODE_0);
		if (_textEntryBuffer.size() == 6) {
			acceptTextEntry();
			return;
		}
	}
	_sceneDirty = true;
}

void Grandad1Game::handleChoiceKey(Common::KeyCode key) {
	if (key == Common::KEYCODE_ESCAPE) {
		// Clear Lucy's pending reply as well as the visible question.
		_panel = kWalking;
		_choiceKind = kChoiceNone;
		_message.clear();
		_actionAwaitRelease = true;
	} else if (key == Common::KEYCODE_UP) {
		_choiceCursor = (_choiceCursor + choiceCount() - 1) % choiceCount();
	} else if (key == Common::KEYCODE_DOWN) {
		_choiceCursor = (_choiceCursor + 1) % choiceCount();
	} else if (isConfirmKey(key)) {
		acceptChoice();
		return;
	}
	_sceneDirty = true;
}

void Grandad1Game::openMenu() {
	_music.playPsgPreset();
	_panel = kMenu;
	_menuIndex = _state.verbIndex;
	_sceneDirty = true;
}

void Grandad1Game::handleMenuKey(Common::KeyCode key) {
	if (key == Common::KEYCODE_ESCAPE || key == Common::KEYCODE_SPACE) {
		_panel = kWalking;
	} else if (key == Common::KEYCODE_UP) {
		_menuIndex = (_menuIndex + 5) % 6;
	} else if (key == Common::KEYCODE_DOWN) {
		_menuIndex = (_menuIndex + 1) % 6;
	} else if (key == Common::KEYCODE_RETURN || key == Common::KEYCODE_KP_ENTER) {
		executeMenuAction();
		return;
	}
	_sceneDirty = true;
}

void Grandad1Game::handleKey(Common::KeyCode key) {
	if (_panel == kSecurityCode) {
		handleTextEntryKey(key);
	} else if (_panel == kReplies) {
		handleChoiceKey(key);
	} else if (_panel == kMenu) {
		handleMenuKey(key);
	} else if (key == Common::KEYCODE_SPACE || key == Common::KEYCODE_TAB) {
		openMenu();
	} else {
		switch (key) {
		case Common::KEYCODE_RIGHT: move(kDirRight); break;
		case Common::KEYCODE_LEFT:  move(kDirLeft);  break;
		case Common::KEYCODE_UP:    move(kDirUp);    break;
		case Common::KEYCODE_DOWN:  move(kDirDown);  break;
		default: break;
		}
	}
}

bool Grandad1Game::handleInventoryEvent(const Common::Event &event) {
	if (_panel != kInventory)
		return false;
	const bool key = event.type == Common::EVENT_KEYDOWN;
	const bool accept = isConfirmPress(event);
	const bool cancel = key && event.kbd.keycode == Common::KEYCODE_ESCAPE;
	if (!_inventoryPresented) {
		if (accept || cancel)
			_actionAwaitRelease = true;
		return true;
	}
	const int first = firstInventorySlot();
	// Inventory navigation stops at the ends. The verb menu wraps.
	if (cancel || (accept && (_state.verbIndex == kVerbInventory || first == inventorySize()))) {
		_music.playPsgPreset();
		_panel = kWalking;
		_actionAwaitRelease = true;
		_sceneDirty = true;
	} else if (accept) {
		acceptInventory();
	} else if (key && _state.verbIndex != kVerbInventory && first != inventorySize()) {
		if (event.kbd.keycode == Common::KEYCODE_UP && _inventoryCursor > first)
			--_inventoryCursor;
		else if (event.kbd.keycode == Common::KEYCODE_DOWN && _inventoryCursor < inventorySize() - 1)
			++_inventoryCursor;
		else
			return true;
		_inventoryPresented = false;
		_sceneDirty = true;
	}
	return true;
}

bool Grandad1Game::handleNarrativeEvent(const Common::Event &event) {
	if (_introTick != 2 && !_endingMode)
		return false;
	if (_narrativeAwaitRelease) {
		if (!_fireButtons && !_spaceHeld)
			_narrativeAwaitRelease = false;
		return true;
	}
	if (!_narrativePresented)
		return true;
	const bool key = event.type == Common::EVENT_KEYDOWN && !event.kbdRepeat &&
		(event.kbd.ascii || (event.kbd.keycode >= Common::KEYCODE_SPACE &&
		 event.kbd.keycode <= Common::KEYCODE_z) || event.kbd.keycode == Common::KEYCODE_RETURN ||
		 event.kbd.keycode == Common::KEYCODE_KP_ENTER || event.kbd.keycode == Common::KEYCODE_ESCAPE);
	if (key || isFirePress(event)) {
		_music.playPsgPreset();
		if (_endingMode) {
			returnToTitle();
		} else {
			_introTick = 3;
			_sceneDirty = true;
		}
	}
	return true;
}

bool Grandad1Game::handleGameMessage(const Common::Event &event) {
	if (_message.empty() || _panel == kReplies || _panel == kSecurityCode)
		return false;
	if (_sceneDirty || (event.type == Common::EVENT_KEYDOWN && event.kbdRepeat))
		return true;
	const bool anyKey = _liftArrival || (_choiceKind == kChoiceLucyButter && _panel != kQuestion);
	const bool typedKey = anyKey && event.type == Common::EVENT_KEYDOWN &&
		(event.kbd.ascii || (event.kbd.keycode >= Common::KEYCODE_SPACE && event.kbd.keycode <= Common::KEYCODE_z));
	if (!typedKey && !isConfirmPress(event))
		return true;

	_music.playPsgPreset();
	_messageWindow = kSayWindow;
	_actionAwaitRelease = _fireButtons || _spaceHeld ||
		event.kbd.keycode == Common::KEYCODE_RETURN || event.kbd.keycode == Common::KEYCODE_KP_ENTER;
	if (_liftArrival) {
		// Remove the panel before changing the barrel.
		beginRoomFrame();
		_presenter->submit(_screen.rawSurface());
		_presenter->flush();
		_state.replaceHotspotCode(9, 8);
		_liftArrival = false;
		_message.clear();
	} else if (_fatalMode || _endingMode) {
		returnToTitle();
	} else if (_choiceKind != kChoiceNone) {
		acknowledgeDialogue();
	} else {
		_message.clear();
	}
	_sceneDirty = true;
	return true;
}

void Grandad1Game::beginInventory(Verb verb) {
	// GET offers all discovered objects. Check proximity after selection.
	if (verb == kVerbGet) {
		State::RoomItems &items = _state.roomItems[_state.currentRoom];
		Common::sort(items, ARRAYEND(items));
		memcpy(_state.currentRoomItems, items, sizeof(_state.currentRoomItems));
	} else {
		_state.inventory.sort();
	}
	_panel = kInventory;
	_inventoryCursor = firstInventorySlot();
	_inventoryPresented = false;
	_actionAwaitRelease = true;
	_sceneDirty = true;
}

void Grandad1Game::acceptInventory() {
	_music.playPsgPreset();
	_state.selectedItem = inventoryItems()[_inventoryCursor];
	if (_state.verbIndex == kVerbGet)
		_state.selectionIndex = _inventoryCursor;
	_panel = kWalking;
	_actionAwaitRelease = true;
	executeRoomAction(static_cast<Verb>(_state.verbIndex));
}

void Grandad1Game::executeMenuAction() {
	_music.playPsgPreset();
	_actionAwaitRelease = true;
	_panel = kWalking;
	_state.verbIndex = _menuIndex;
	const Verb verb = static_cast<Verb>(_menuIndex);
	switch (verb) {
	case kVerbLook:
		executeRoomAction(verb);
		break;
	case kVerbGet:
	case kVerbUse:
	case kVerbInventory:
		beginInventory(verb);
		break;
	case kVerbSaveGame:
	case kVerbLoadGame:
		_panel = kReplies;
		_choiceKind = verb == kVerbSaveGame ? kChoiceEngineSaveConfirm : kChoiceEngineLoadConfirm;
		_choiceCursor = 0;
		_sceneDirty = true;
		break;
	}
}

} // namespace Grandad1

} // namespace Stos
