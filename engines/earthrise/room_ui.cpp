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

void EarthriseEngine::advanceAudio(uint32 now) {
	_music.advance(now - _lastAudio);
	_lastAudio = now;
}

void EarthriseEngine::advanceScreenDeadline(uint32 now) {
	if ((int32)(now - _screenDeadline) > 250)
		_screenDeadline = now;
	do {
		_screenDeadline += (1000 + _screenRemainder) / 60;
		_screenRemainder = (1000 + _screenRemainder) % 60;
	} while ((int32)(now - _screenDeadline) >= 0);
}

bool EarthriseEngine::collectRoomKeys() {
	Common::Event event;
	while (_system->getEventManager()->pollEvent(event)) {
		if (event.type == Common::EVENT_QUIT || event.type == Common::EVENT_RETURN_TO_LAUNCHER)
			return false;
		if (isMovementInput(event))
			_movementKeys.push(event);
		if (_roomReplaced)
			return false;
	}
	advanceAudio(gameTime());
	// The host can load another scene even when pollEvent returns false.
	return !_roomReplaced && !shouldQuit();
}

bool EarthriseEngine::waitRoomDeadline(uint32 deadline) {
	for (;;) {
		if (!collectRoomKeys())
			return false;
		const int32 remaining = deadline - gameTime();
		if (remaining <= 0)
			return true;
		_system->delayMillis(MIN<int32>(10, remaining));
	}
}

bool EarthriseEngine::roomHold(uint milliseconds) {
	_clockValid = false;
	present();
	return waitRoomDeadline(gameTime() + milliseconds);
}

bool EarthriseEngine::holdStaticPanel(uint period) {
	if (!roomHold(period))
		return false;
	while (_movementKeys.empty()) {
		_system->updateScreen();
		if (!waitRoomDeadline(gameTime() + period))
			return false;
	}
	return true;
}

bool EarthriseEngine::roomMove() {
	const uint32 now = gameTime();
	scheduleRoomStep(now);
	if ((int32)(now - _screenDeadline) >= 0) {
		advanceScreenDeadline(now);
		present();
	}
	if (!waitRoomDeadline(_deadline) || !readMoveInput())
		return false;
	// KEYPROCS LOAD returns to this MOVE's room caller. Host load retires it.
	return !_roomReplaced && (_state.restored || _route.moveActor()) && publishRoomEffects();
}

bool EarthriseEngine::readRoomLines(const GameTextId ids[], uint count) {
	_lines.clear();
	for (uint i = 0; i < count; ++i) {
		Common::Array<byte> line;
		if (!text(ids[i], line))
			return false;
		_lines.push_back(Common::move(line));
	}
	return true;
}

bool EarthriseEngine::waitRoomDialog(int topRow, bool accent) {
	_clockValid = false;
	present(topRow, accent);
	return acknowledgeRoomDialog();
}

bool EarthriseEngine::waitDialogFrame(uint32 deadline, bool &acknowledged) {
	acknowledged = false;
	for (;;) {
		if (!collectRoomKeys())
			return false;
		if (!_movementKeys.empty()) {
			byte ascii;
			uint16 scan;
			if (readModalKey(_movementKeys.pop(), ascii, scan) && acceptsSayItInput(ascii, scan)) {
				acknowledged = true;
				return true;
			}
			continue;
		}
		const int32 wait = deadline - gameTime();
		if (wait <= 0)
			return true;
		_system->delayMillis(MIN<int32>(10, wait));
	}
}

bool EarthriseEngine::acknowledgeRoomDialog() {
	for (;;) {
		if (!collectRoomKeys())
			return false;
		if (_movementKeys.empty()) {
			_system->updateScreen();
			_system->delayMillis(10);
			continue;
		}
		byte ascii;
		uint16 scan;
		if (!readModalKey(_movementKeys.pop(), ascii, scan))
			continue;
		if (_menuOpen) {
			if (!_menu.feed(ascii, scan)) {
				present();
				continue;
			}
			_menuOpen = false;
		} else if (!acceptsSayItInput(ascii, scan)) {
			continue;
		}
		_lines.clear();
		present();
		return true;
	}
}

bool EarthriseEngine::showRoomWarning(GameTextId first, uint count) {
	if (!readRoomPassage(first, count)) {
		_lines.clear();
		return false;
	}
	const Common::Rect window = present(0, true);
	_route.restoreLiveFromWork(window);
	// These accented SAYIT warnings require a fresh key.
	if (!collectRoomKeys())
		return false;
	_movementKeys.clear();
	return acknowledgeRoomDialog();
}

bool EarthriseEngine::readRoomPassage(GameTextId first, uint count) {
	_lines.resize(0);
	return appendRoomPassage(first, count);
}

bool EarthriseEngine::appendRoomPassage(GameTextId first, uint count) {
	// The numbered lines of a passage are consecutive in the text catalog.
	const uint start = _lines.size();
	_lines.resize(start + count);
	for (uint i = 0; i < count; ++i) {
		if (!text((GameTextId)(first + i), _lines[start + i])) {
			_lines.resize(start + i);
			return false;
		}
	}
	return true;
}

bool Route::sayOverRoomWork(GameTextId first, uint count, int row, bool accent) {
	return _host.readRoomPassage(first, count) && waitOverRoomWork(row, accent);
}

bool Route::waitOverRoomWork(int row, bool accent, SoundCueCode cue) {
	const Common::Rect window = _host.present(row, accent);
	// SAYIT restores this rectangle from work once the opaque dialog closes.
	restoreLiveFromWork(window);
	if (cue != kSoundCueNone && !publishCue(cue))
		return false;
	return _host.acknowledgeRoomDialog();
}

bool EarthriseEngine::sayRoomText(GameTextId first, uint count, int topRow, bool accent) {
	return readRoomPassage(first, count) && waitRoomDialog(topRow, accent);
}

bool EarthriseEngine::sayRoomText(const GameTextId ids[], uint count, int topRow, bool accent) {
	return readRoomLines(ids, count) && waitRoomDialog(topRow, accent);
}

bool EarthriseEngine::roomMenu(GameTextId title, GameTextId firstChoice, uint count,
		int x, int y, byte &selection) {
	Common::String name;
	return text(title, name) && runRoomMenu(name, firstChoice, count, x, y, selection);
}

bool EarthriseEngine::runRoomMenu(const Common::String &title, GameTextId firstChoice, uint count,
		int x, int y, byte &selection) {
	if (!openRoomMenu(title, firstChoice, count, x, y) || !waitRoomDialog())
		return false;
	selection = _menu.acceptedSlot();
	return true;
}

bool EarthriseEngine::openRoomMenu(const Common::String &title, GameTextId firstChoice, uint count,
		int x, int y) {
	Common::Array<Common::String> slots(count);
	for (uint i = 0; i < count; ++i)
		if (!text((GameTextId)(firstChoice + i), slots[i]))
			return false;
	_menuOpen = _menu.configure(title, slots, x, y);
	return _menuOpen;
}

bool EarthriseEngine::initializeNewGame() {
	const uint16 from = _state.roomNumber;
	_state.character.room = 5;
	const char *archive = roomResourceArchive(5);
	if (from && strcmp(roomResourceArchive(from), archive) && !_resources.canOpenIconIndex(archive))
		return false;
	Common::Array<byte> recall;
	if (!text(kTextInitialRecallCommand, recall))
		return false;
	initializePlayer(_state);
	_editor.initializeRecall(Common::move(recall));
	UserKeyDefinitions definitions;
	definitions.resize(kUserKeyCount);
	_keys.restore(definitions);
	_keys.flushConfiguration();
	_command.clear();
	clearTunes(gameTime());
	return true;
}

bool EarthriseEngine::confirmGameAction(bool restart) {
	byte selection;
	const int origin = restart ? 0 : 2;
	if (!roomMenu(restart ? kTextRestartTitle : kTextQuitTitle,
			restart ? kTextRestartCancelOption : kTextQuitCancelOption, 2, origin, origin, selection))
		return false;
	if (!restart) {
		_state.gameOver = selection == 2;
		if (_state.gameOver)
			return true;
	} else if (selection != 2) {
		return true;
	}
	if (!text(restart ? kTextRestartConfirmed : kTextQuitCancelled, _status))
		return false;
	present();
	if (restart) {
		if (!initializeNewGame())
			return false;
		_state.restored = true;
	}
	return true;
}

bool EarthriseEngine::postGameMenu() {
	_state.gameOver = true;
	Common::Array<byte> prefix, middle, suffix;
	if (!text(kTextPostGameScorePrefix, prefix) || !text(kTextPostGameScoreMiddle, middle) ||
			!text(kTextPostGameScoreSuffix, suffix))
		return false;
	for (;;) {
		Common::String title((const char *)prefix.data(), prefix.size());
		title += Common::String::format("%d", (int)(int16)_state.character.score);
		title += Common::String((const char *)middle.data(), middle.size());
		title += Common::String((const char *)suffix.data(), suffix.size());
		byte selection;
		if (!runRoomMenu(title, kTextPostGameNewOption, 3, 0, 10, selection))
			return false;
		if (selection == 3) {
			quitGame();
			return true;
		}
		if (selection == 2 && chooseNativeSave(false)) {
			_state.gameOver = false;
			_state.restored = false;
			_status.clear();
			return _route.enter(_state.character.room, 0, true);
		}
		if (selection == 1) {
			if (!initializeNewGame())
				return false;
			_status.clear();
			return _route.enter(5, 0, false);
		}
	}
}

} // End of namespace Earthrise
