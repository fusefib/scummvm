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

#include "engines/engine.h"
#include "stos/presenter.h"

namespace Stos {

namespace Grandad2 {

Grandad2Game::Grandad2Game(bool launchFromSave, Audio::Mixer *mixer)
	: _presenter(nullptr), _launchFromSave(launchFromSave),
	  _screen(320, 200, Graphics::PixelFormat::createFormatCLUT8()),
	  _back(320, 200, Graphics::PixelFormat::createFormatCLUT8()), _ui(_screen, _font),
	  _music(mixer), _samples(mixer), _ambientRandom("grandad2-ambient"), _titleMode(true), _paused(false),
	  _hasFocus(true), _showActiveTarget(false), _annotationDirty(false), _refreshAfterMessage(false),
	  _spriteX(0), _spriteY(0), _spriteFrame(1), _spriteDepth(0) {
	resetTransientUi();
}

void Grandad2Game::resetTransientUi() {
	clearMovementInput();
	_keepArrivalFrame = false;
	_heldConfirmButtons = 0;
	_modalPresented = _awaitConfirmRelease = false;
	_panel = kWalking;
	_cursor = 0;
	_menuItemCount = 0;
	_conversation = nullptr;
	_conversationPage = 0;
	_message.clear();
	_textEntryBuffer.clear();
	_userCode.clear();
	_fatalMode = _endingMode = _sceneDirty = false;
}

void Grandad2Game::tick() {
	if (_paused)
		return;
	if (_titleMode) {
		tickTitle();
		return;
	}

	// Each movement poll spans two VBLs. Show the previous step before the next poll.
	if (_fatalMode || _endingMode || _panel != kWalking || _awaitConfirmRelease || !_message.empty() || _sceneDirty) {
		_animationVbl = 0;
		return;
	}
	if (++_animationVbl < 2)
		return;
	_animationVbl = 0;
	const int previousPhase = _animation.phase;
	_animation.advance();
	if (pollMovement()) {
		_ambient.poll(_state.currentRoom, _samples, _ambientRandom);
		if (_refreshAfterMessage || foregroundChanged(previousPhase))
			_sceneDirty = true;
	}
}

void Grandad2Game::say(TextId message, Panel panel) {
	captureSceneBackdrop();
	clearMovementInput();
	_panel = panel;
	_conversationPage = 0;
	_modalPresented = _awaitConfirmRelease = false;
	_message = _text[message];
	_sceneDirty = true;
}

void Grandad2Game::acknowledgeMessage(bool confirm, bool freshKey) {
	// Any fresh key dismisses the operator's refusal.
	if (!_modalPresented || !(confirm || (_panel == kNoBadgeMessage && freshKey)))
		return;

	_modalPresented = false;
	_sceneDirty = true;
	switch (_panel) {
	case kFatalMessage:
	case kRewindMessage:
		advanceRecovery();
		return;
	case kNoBadgeMessage:
		_panel = kWalking;
		_message.clear();
		enterRoom(kRoomAztec, 10, 2, Grandad::kDirDown);
		return;
	case kDialogueIntroduction:
		_panel = kDialogue;
		_cursor = _state.choiceIndex = 0;
		break;
	case kParkConversation:
		if (++_conversationPage < kJakePages) {
			_message = _text[jakePage(_conversationPage)];
			return;
		}
		_panel = kWalking;
		break;
	default:
		_panel = kWalking;
		break;
	}
	_message.clear();
	_awaitConfirmRelease = true;
}

void Grandad2Game::shortMessage(TextId message) {
	_panel = kWalking;
	_textEntryBuffer.clear();
	_message = _text[message];
	_sceneDirty = true;
}

void Grandad2Game::beginTextEntry(Panel panel) {
	_panel = panel;
	_textEntryBuffer.clear();
	_message = _text[panel == kUserCode ? kTextComputerReady : kTextLoggedOn];
	_sceneDirty = true;
}

void Grandad2Game::acceptHostChoice() {
	const bool save = _panel == kSaveConfirm;
	_panel = kWalking;
	_message.clear();
	clearMovementInput();
	_modalPresented = _awaitConfirmRelease = false;
	_sceneDirty = true;
	if (_cursor && g_engine) {
		// Capture the room without the menu in the thumbnail.
		render();
		_presenter->flush();
		if (save)
			g_engine->saveGameDialog();
		else
			g_engine->loadGameDialog();
	}
	// A successful load has already installed the new room.
	clearMovementInput();
	_heldConfirmButtons = 0;
	_awaitConfirmRelease = true;
	_sceneDirty = true;
}

void Grandad2Game::finishAction() {
	if (_panel != kFatalMessage && _panel != kDialogueIntroduction && _panel != kUserCode && _panel != kCommandCode)
		_state.syncTargetCode();
	_sceneDirty = true;
}

void Grandad2Game::openInventory(Panel panel) {
	if (panel == kRoomGet) {
		_menuItemCount = _state.sortedRoomItems(_menuItems);
	} else {
		_menuItemCount = 0;
		for (int i = 0; i < Grandad::Inventory::kSlots; ++i) {
			const byte item = _state.inventory.slots[i];
			if (item)
				_menuItems[_menuItemCount++] = item;
		}
	}
	if (!_menuItemCount && panel != kInventory)
		return say(panel == kRoomGet ? kTextNothingToGet : kTextEmptyInventory);
	_panel = panel;
}

void Grandad2Game::acceptInventory() {
	const bool pickup = _panel == kRoomGet;
	_state.selectedItem = _menuItems[_cursor];
	_panel = kWalking;
	if (pickup) {
		get();
	} else {
		_state.syncTargetCode();
		useOrGive();
	}
	finishAction();
	_awaitConfirmRelease = !_endingMode;
}

void Grandad2Game::executeMenuAction() {
	_panel = kWalking;
	_state.actionSlot = _cursor;
	if (!checkAdmission())
		return;

	_cursor = 0;
	_modalPresented = false;
	_sceneDirty = true;
	switch (_state.actionSlot) {
	case kLookOrTalk:
		_message.clear();
		lookOrTalk();
		finishAction();
		break;
	case kGet:
		_message.clear();
		if (usesGetSelector()) {
			openInventory(kRoomGet);
		} else {
			get();
			finishAction();
		}
		break;
	case kUseOrGive:
		// Even a single carried item must be confirmed.
		_message.clear();
		openInventory(kUse);
		break;
	case kInventorySlot:
		openInventory(kInventory);
		break;
	case kSave:
	case kLoad:
		_panel = _state.actionSlot == kSave ? kSaveConfirm : kLoadConfirm;
		break;
	case kEngine:
		_state.engineOn = !_state.engineOn;
		break;
	}
}

} // namespace Grandad2

} // namespace Stos
