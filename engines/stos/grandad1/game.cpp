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

namespace Stos {

namespace Grandad1 {

Grandad1Game::Grandad1Game(bool launchFromSave, Audio::Mixer *mixer)
	: _presenter(nullptr), _launchFromSave(launchFromSave),
	  _screen(320, 200, Graphics::PixelFormat::createFormatCLUT8()), _ui(_screen, _font), _music(mixer),
	  _titlePhase(kTitleWaitInput), _titleFrame(0), _titleHoldTicks(0), _titleMode(false),
	  _titlePresented(false), _paused(false), _sceneDirty(false) {
	resetTransientUi();
	resetHeldInput();
}

void Grandad1Game::resetTransientUi() {
	_panel = kWalking;
	_choiceKind = kChoiceNone;
	_messageWindow = kSayWindow;
	_message.clear();
	_textEntryBuffer.clear();
	_choiceCursor = _menuIndex = _inventoryCursor = 0;
	_inventoryPresented = false;
	_endingMode = _fatalMode = _liftArrival = false;
	_introTick = 3;
	_narrativePresented = false;
	_shockStep = -1;
	_shockPresented = false;
	_actionAwaitRelease = _narrativeAwaitRelease = _shockAwaitRelease = false;
	_titleSpacePending = false;
}

void Grandad1Game::say(TextId text) {
	_message = _text.get(text);
	_sceneDirty = true;
}

void Grandad1Game::electricShock(bool animate) {
	_fatalMode = true;
	_messageWindow = kShockWindow;
	say(kTextElectricShock);
	if (animate) {
		_shockStep = 0;
		_shockPresented = false;
		_shockAwaitRelease = true;
		_actionAwaitRelease = false;
		_music.setEnvelope(8, 75);
	}
}

bool Grandad1Game::checkBattery() {
	if (_state.wheelchairBatteryCharge >= 10)
		return false;
	if (_state.inventory.contains(kItemBattery)) {
		_state.inventory.remove(kItemBattery);
		if (_state.selectedItem == kItemBattery)
			_state.selectedItem = kItemNone;
		_state.wheelchairBatteryCharge = 3100;
		say(kTextAutomaticBattery);
	} else {
		_fatalMode = true;
		say(kTextBatteryFlat);
	}
	return true;
}

void Grandad1Game::tick() {
	if (_paused)
		return;
	if (_titleMode) {
		tickTitle();
		return;
	}
	if (_introTick == 2 || _endingMode) {
		if (_narrativePresented && !_fireButtons && !_spaceHeld)
			_narrativeAwaitRelease = false;
		return;
	}
	if (!_fatalMode && _panel == kWalking && _message.empty())
		tickPlay();
	if (_shockStep >= 0 && _shockStep < kShockSteps && _shockPresented) {
		++_shockStep;
		_shockPresented = false;
		_sceneDirty = true;
		if (_shockStep == kShockSteps)
			_music.playPsgPreset();
	}
}

void Grandad1Game::tickPlay() {
	if (_state.score < 0 && !(_state.currentRoom == kRoomMaze && !_state.darkRoomLightOn)) {
		_state.score = 0;
		_sceneDirty = true;
	}
	if (checkBattery())
		return;
	// Show the plot after two gameplay ticks with the first room on screen.
	if (_introTick >= 0 && _introTick < 2)
		++_introTick;
	if (_introTick == 2 || _state.gameComplete) {
		_endingMode = _introTick != 2;
		_narrativePresented = false;
		_narrativeAwaitRelease = _fireButtons || _spaceHeld;
		_sceneDirty = true;
	} else if (_directionKeys && !_sceneDirty) {
		moveFromKeypad();
	}
}

void Grandad1Game::render() {
	if (!_sceneDirty)
		return;
	if (_titleMode)
		renderTitle();
	else
		renderGameScene();
	_presenter->submit(_screen.rawSurface());
	_sceneDirty = false;
}

void Grandad1Game::executeRoomAction(Verb verb) {
	_state.syncTargetCode();
	_sceneDirty = true;
	switch (verb) {
	case kVerbLook:
		look();
		break;
	case kVerbGet:
		get();
		break;
	case kVerbUse:
		use();
		break;
	default:
		break;
	}
}

} // namespace Grandad1

} // namespace Stos
