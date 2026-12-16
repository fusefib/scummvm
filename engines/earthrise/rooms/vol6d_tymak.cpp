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

// ROOM130 Tymak encounter, UV lamp and equipment hatch.

namespace Earthrise {

bool Route::prepareMine(uint16 from) {
	_tymakX = _state.flags[kFlagTymakAlive] ? 71 : 1;
	_tymakY = _state.flags[kFlagTymakAlive] ? 161 : 1;
	_tymakFrame = 1;
	memset(_state.depth + 1, 7, 111);
	memset(_state.depth + 112, 5, 11);
	memset(_state.depth + 123, 3, 57);
	// VOL6D reused hatch slots for the live Tymak. Both can appear in the same MOVE.
	_images.reserve(_state.flags[kFlagTymakAlive] ? kTymakBank + 6 : kTymakBank);
	if (!loadHeldImages("R130DTO", 8, 30, 40, 1, true) || !loadHeldImages("R130DR", 7, 18, 60, 1, true) ||
			!loadHeldImages("R130SC", 4, 6, 11, 1, true))
		return false;
	if (_state.flags[kFlagTymakAlive]) {
		const char *archive = roomResourceArchive(130);
		_images.resize(kTymakBank + 6);
		for (uint i = 0; i < 6; ++i) {
			HeldImage &image = _images[kTymakBank + i];
			if (!loadHeldImage(image, numberedResourceName("R130M", i + 1), archive, 44, 15, 1, false) ||
					!validateFigurePixels(image.icon))
				return false;
		}
	}
	_state.top = 5;
	_state.right = 142;
	CharacterState &actor = _state.character;
	if (from == 129) {
		actor.setPosition(142, 73);
	} else if (from == 131) {
		actor.setPosition(64, 46);
	} else if (from == 85) {
		actor.setPosition(20, 5);
	}
	return true;
}

bool Route::drawMineEntry(byte code) {
	if (code != kDoorApproachCode && !draw(_room.pixels, _images[14].icon, 142, 55))
		return false;
	return _state.flags[kFlagMineHatchOpen] || (draw(_room.pixels, _images[7].icon, 61, 40) && loadRoomAttributes("R130ATRC"));
}

bool Route::updateMineWork() {
	advancePanel(5, 4, 1);
	if (!draw(_work, _images[14 + _state.panelFrame].icon, 151, 83))
		return false;
	if (!_state.flags[kFlagTymakAlive])
		return true;
	if (_state.moved) {
		const bool ladder = _state.flags[kFlagOnLadder];
		const int targetX = ladder ? 14 : (int16)_state.character.x - 5;
		const int targetY = ladder ? 93 : (int16)_state.character.y + 20;
		const int speed = ladder ? 1 : 2;
		if (_tymakY < targetY)
			_tymakY += speed;
		else if (_tymakY > targetY)
			_tymakY -= speed;
		if (ABS(targetY - _tymakY) < 2)
			_tymakY = targetY;
		if (_tymakX < targetX && (_tymakX < 128 || _tymakY < 97))
			++_tymakX;
		else if (_tymakX > targetX)
			--_tymakX;
	}
	if (++_tymakFrame > 6)
		_tymakFrame = 1;
	copy(_room.pixels, _work, _tymakX - 1, _tymakY - 2, 24, 19);
	return true;
}

bool Route::moveMine(bool voiceActive) {
	if (!updateLadder())
		return false;
	CharacterState &actor = _state.character;
	if (_state.flags[kFlagTymakAlive] && (int)actor.x - 5 == _tymakX && (int)actor.y + 20 == _tymakY)
		return tymakAttack();
	if (!daemon())
		return false;
	if (decompressing())
		return true;
	if ((int16)actor.y < (int16)_state.top)
		actor.room = 85;
	if ((int16)actor.y < 46 && (int16)actor.x > 44)
		actor.room = 131;
	if ((int16)actor.x > (int16)_state.right) {
		while (_host._music.voiceActive(1)) {
			_host.present();
			if (!_host.waitRoomDeadline(_host.gameTime() + 10))
				return false;
		}
		actor.room = 129;
	}
	if (actor.room != 130 || _state.restored)
		return changeRoom();
	const byte code = actorSpecial();
	if ((!_doorCode && code == kDoorApproachCode) || (_doorCode == kDoorApproachCode && !code)) {
		SoundCueCode cue = voiceActive && _state.flags[kFlagTymakAlive] ? kSoundCueNone : code ? kSoundCueOpenNormal : kSoundCueCloseNormal;
		if (!playDoorToCompletion(8, 7, 142, 55, code != kSpecialNone, cue))
			return false;
	}
	_doorCode = code;
	return true;
}

bool Route::operateMineHatch() {
	const bool open = !_state.flags[kFlagMineHatchOpen];
	_state.flags[kFlagMineHatchOpen] = open;
	IconData hatch;
	if (!_resources.loadIcon(roomResourceArchive(130), open ? "R130ATRO" : "R130ATRC", hatch))
		return false;
	resetWorkFromRoom();
	if (!open && !drawAttributes(hatch, hatch.x / 2, hatch.y))
		return false;
	if (!playDoorToCompletion(0, 8, 61, 40, open, open ? kSoundCueOpenNormal : kSoundCueCloseNormal, 15, 40))
		return false;
	return !open || drawAttributes(hatch, hatch.x / 2, hatch.y);
}

bool Route::mineCommand(const ParsedCommand &parsed) {
	if (parsed.matchesExactly("LOOK") || parsed.matches("LOOK MINE"))
		return sayOverRoomWork(kTextRoom130LookFirst, _state.flags[kFlagTymakAlive] ? 9 : 6);
	if (parsed.matches("PRESS BUTTON")) {
		if (ABS((int)_state.character.x - 72) > 5 || ABS((int)_state.character.y - 48) > 5)
			return sayOverRoomWork(farText());
		return operateMineHatch();
	}
	if (parsed.matches("POINT LIGHT TYMAK"))
		return sayOverRoomWork(kTextRoom130PointLightFirst, _state.inventory[kInventoryLamp] ? 2 : 1);
	if (parsed.matches("POINT LAMP TYMAK")) {
		// VOL6D:16C9 checks the lamp even when the Tymak is already dead.
		if (!_state.inventory[kInventoryLamp])
			return sayOverRoomWork(kTextRoom130NoLamp);
		if (!_state.flags[kFlagLampOn])
			return sayOverRoomWork(kTextRoom130LampOffFirst, 2);
		return shineLampOnTymak();
	}
	if (parsed.matches("LOOK MONSTER"))
		return sayOverRoomWork(_state.flags[kFlagTymakAlive] ? kTextRoom130LiveMonsterFirst : kTextRoom130DeadMonsterFirst,
				_state.flags[kFlagTymakAlive] ? 3 : 2);
	return commonCommand(parsed);
}

bool Route::shineLampOnTymak() {
	const char *archive = roomResourceArchive(130);
	const CharacterState &actor = _state.character;
	IconData figure;
	if (!_resources.loadIcon(archive, _state.flags[kFlagOnLadder] ? "R130VL" : "R130VF", figure))
		return false;
	resetWorkFromRoom();
	if (!compositeFigure3D(_room, figure, actor.x, actor.y, 7, _work))
		return false;
	copy(_work, _live, actor.x, actor.y, 12, 33);
	if (!sayOverRoomWork(kTextRoom130UvIntroFirst, 2, 2))
		return false;
	_host.clearTunes(_host.gameTime());
	IconData death[20];
	if (!loadFrames(archive, "R130MD", death, ARRAYSIZE(death)))
		return false;
	for (uint i = 0; i < ARRAYSIZE(death); ++i) {
		copy(_room.pixels, _work, _tymakX, _tymakY, 22, 15);
		if (!compositeFigure3D(_room, death[i], _tymakX, _tymakY, 7, _work))
			return false;
		copy(_work, _live, _tymakX, _tymakY, 22, 15);
		if (!_host.roomHold(100))
			return false;
	}
	if (!_host.roomHold(500) || !sayOverRoomWork(kTextRoom130UvResultFirst, 3, 2) ||
			!sayOverRoomWork(kTextRoom130UvLampOffFirst, 2, 2))
		return false;
	_state.flags[kFlagLampOn] = _state.flags[kFlagTymakAlive] = false;
	copy(_room.pixels, _work, actor.x, actor.y, 12, 33);
	if (!_host.roomMove())
		return false;
	copy(_work, _live, actor.x, actor.y, 12, 33);
	scoreOnce(20, kScoreDefeatTymak);
	return true;
}

bool Route::tymakAttack() {
	const char *archive = roomResourceArchive(130);
	const int x = (int16)_state.character.x, y = (int16)_state.character.y;
	IconData victims[26];
	if (!_resources.loadIcon(archive, "R130DT1", victims[0]))
		return false;
	resetWorkFromRoom();
	_tymakFrame = 0;
	for (uint i = 0; i <= ARRAYSIZE(victims); ++i) {
		if (i == 1) {
			if (!sayOverRoomWork(kTextRoom130CausticInitial, 1, 2))
				return false;
			if (!loadFrames(archive, "R130DT", victims + 1, ARRAYSIZE(victims) - 1, 2))
				return false;
			if (!sayOverRoomWork(kTextRoom130CausticPreFirst, 2, 2))
				return false;
		}
		copy(_room.pixels, _work, x, y, 10, 33);
		copy(_room.pixels, _work, _tymakX, _tymakY, 22, 15);
		if (++_tymakFrame > 6)
			_tymakFrame = 1;
		if (!compositeFigure3D(_room, victims[i ? i - 1 : 0], x, y, 7, _work) ||
				!compositeFigure3D(_room, _images[kTymakBank + _tymakFrame - 1].icon, _tymakX, _tymakY, 7, _work))
			return false;
		copy(_work, _live, x, y, 10, 33);
		copy(_work, _live, _tymakX, _tymakY, 22, 15);
		if (!_host.roomHold(150))
			return false;
	}
	if (!sayOverRoomWork(kTextRoom130CausticPostFirst, 4, 2))
		return false;
	return publishCue(kSoundCueTaps) && sayOverRoomWork(kTextRoom130CausticTerminal, 1, 3, true) && _host.postGameMenu();
}

} // End of namespace Earthrise
