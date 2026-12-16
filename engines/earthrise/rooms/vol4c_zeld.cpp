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

// ROOM70 Zeld encounter and archive door. ROOM71 is the adjoining passage.

namespace Earthrise {

bool Route::prepareZeldRoom(uint16 from) {
	CharacterState &actor = _state.character;
	if (_state.roomNumber == 71) {
		if (!loadHeldImages("R71D", 14, 38, 53, 1, true) || !loadHeldImages("TPANEL", kTunnelPanelFrames, 22, 9, 1, true, "VOLUMEX"))
			return false;
		_state.right = 149;
		_state.bottom = 106;
		memset(_state.depth + 1, 7, sizeof(_state.depth) - 1);
		if (from == 70 || from == 73)
			actor.setPosition(from == 70 ? 148 : 108, from == 70 ? 97 : 105);
		return true;
	}
	if ((_state.flags[kFlagZeldAlive] && !loadHeldImages("R70M", 6, 56, 34, 1, false)) ||
			!loadHeldImages("TPANEL", kTunnelPanelFrames, 22, 9, 1, true, "VOLUMEX") ||
			!loadHeldImages("TDOORR", kTopDoorFrames, 12, 54, 1, true, "VOLUMEX"))
		return false;
	_state.left = 2;
	_state.right = 149;
	memset(_state.depth, 7, sizeof(_state.depth));
	if (from == 68 || from == 71)
		actor.setPositionAndDirection(from == 68 ? 146 : 3, 95, from == 68 ? kDirectionLeft : kDirectionRight);
	_zeldX = 10;
	_zeldY = _state.flags[kFlagZeldAlive] ? actor.y + 3 : 0;
	_zeldPulse = 1;
	return true;
}

bool Route::drawZeldRoomEntry() {
	IconData mask;
	if (_state.roomNumber == 71) {
		return _state.flags[kFlagArchiveDoorOpen] || (_resources.loadIcon(roomResourceArchive(71), "R71ATRC", mask) &&
				drawAttributes(mask, 103, 87) && draw(_room.pixels, _images[13].icon, 103, 87));
	}
	if (!_state.flags[kFlagZeldAlive]) {
		const int position = (int16)_state.character.zeldCorpsePosition;
		const int x = position % 170, y = 80 + position / 170;
		IconData corpse;
		if (!_resources.loadIcon(roomResourceArchive(70), "R70DT6", corpse) || !draw(_room.pixels, corpse, x, y, 7) ||
				!_resources.loadIcon(roomResourceArchive(70), "R70ATRD", mask) || !drawAttributes(mask, x, y))
			return false;
	}
	return (actorSpecial() == kDoorApproachCode || draw(_room.pixels, _images.back().icon, 143, 78)) &&
			drawHeld(_room.pixels, "TPANEL1", 96, 88);
}

bool Route::updateZeldRoom() {
	const bool hall = _state.roomNumber == 70;
	if (hall && _state.flags[kFlagZeldAlive] && _zeldY && ++_zeldPulse == 3) {
		_zeldPulse = 1;
		const CharacterState &actor = _state.character;
		const uint y = (_zeldX < 63 && actor.y < 90 ? 90 : actor.y) + 4;
		if (y != _zeldY)
			_zeldY += y > _zeldY ? 1 : -1;
		if (actor.x <= 141)
			++_zeldX;
		copy(_room.pixels, _work, _zeldX - 1, _zeldY - 1, 30, 36);
		if (!draw(_work, _images[(_zeldX % 8) % 6].icon, _zeldX, _zeldY, 7))
			return false;
	}
	const uint bank = hall ? _images.size() - 11 : 14;
	return draw(_work, _images[bank + nextStationPanel()].icon, hall ? 96 : 63, hall ? 88 : 89);
}

bool Route::operateArchiveDoor(bool opening) {
	IconData mask;
	if (!_resources.loadIcon(roomResourceArchive(71), opening ? "R71ATRO" : "R71ATRC", mask))
		return false;
	resetWorkFromRoom();
	if (!publishCue(opening ? kSoundCueOpenLock : kSoundCueCloseLock))
		return false;
	for (uint step = 1; step <= 13; ++step) {
		const IconData &frame = _images[opening ? 13 - step : step].icon;
		if (!draw(_room.pixels, frame, 103, 87) || !draw(_work, frame, 103, 87))
			return false;
		if (!waitForStep())
			return false;
		copy(_work, _live, 103, 87, 19, 53);
	}
	return drawAttributes(mask, 103, 87);
}

bool Route::moveZeldRoom() {
	CharacterState &actor = _state.character;
	if (_state.roomNumber == 70) {
		if (_state.flags[kFlagZeldAlive] && (int16)_zeldY > 0 && (int16)(actor.x - _zeldX) < 25)
			return zeldAttack();
		const byte code = actorSpecial();
		if (code != _doorCode && !operateTopDoor(143, 78, code == kDoorApproachCode, false))
			return false;
		_doorCode = code;
		if ((int16)actor.x < (int16)_state.left) {
			actor.room = 71;
		} else if ((int16)actor.x > (int16)_state.right) {
			actor.room = 68;
			if (!operateTopDoor(143, 78, false, true))
				return false;
		}
	} else {
		if ((int16)actor.x > (int16)_state.right)
			actor.room = 70;
		if ((int16)actor.y > (int16)_state.bottom)
			actor.room = 73;
	}
	return finishRoomMove();
}

bool Route::zeldCommand(const ParsedCommand &parsed) {
	const CharacterState &actor = _state.character;
	if (_state.roomNumber == 71) {
		if (parsed.matches("LOOK BUTTON")) {
			if (ABS((int)actor.x - 61) > 5 || ABS((int)actor.y - 91) > 5)
				return sayOverRoomWork(farText());
			return sayOverRoomWork(kTextRoom71LookButtonFirst, 3);
		}
		if (parsed.matches("PRESS BUTTON")) {
			if (atPosition(51, 87, 3))
				return sayOverRoomWork(kTextRoom71LockedButtonFirst, 2);
			if (!atPosition(121, 103, 3))
				return sayOverRoomWork(kTextRoom71FarButtonFirst, 2);
			_state.flags[kFlagArchiveDoorOpen] = !_state.flags[kFlagArchiveDoorOpen];
			return operateArchiveDoor(_state.flags[kFlagArchiveDoorOpen]);
		}
	} else {
		const bool alive = _state.flags[kFlagZeldAlive];
		if (parsed.matchesExactly("LOOK")) {
			GameTextId ids[] = {
				kTextRoom70LookFirst, kTextRoom70LookSecond,
				kTextRoom70LookThird, kTextRoom70LookFourth,
				alive ? kTextRoom70LookLiveFirst : kTextRoom70LookDeadFirst,
				alive ? kTextRoom70LookLiveSecond : kTextRoom70LookDeadSecond,
				kTextRoom70LookLiveThird
			};
			return _host.readRoomLines(ids, alive ? 7 : 6) && waitOverRoomWork(0, false);
		}
		if (alive && parsed.matches("SHOOT ZELD LASER")) {
			if (!_state.inventory[kInventoryLaser])
				return sayOverRoomWork(kTextRoom70MissingLaser);
			if (!sayOverRoomWork(kTextRoom70LaserShot))
				return false;
			return _host.readRoomPassage(kTextRoom70LaserNoEffectFirst, 3) && waitOverRoomWork(0, false, kSoundCueLaser);
		}
		if (parsed.matches("LOOK ZELD"))
			return alive ? sayOverRoomWork(kTextRoom70LookZeldLiveFirst, 4) : sayOverRoomWork(kTextRoom70LookZeldDeadFirst, 2);
		if (parsed.matches("TAKE ZELD") || parsed.matches("SEARCH ZELD"))
			return sayOverRoomWork(alive ? kTextRoom70TakeZeldLive : kTextRoom70TakeZeldDead);
		if (parsed.matches("LOOK PANEL")) {
			if (ABS((int)actor.x - 96) > 8 || ABS((int)actor.y - 90) > 8)
				return sayOverRoomWork(farText());
			return sayOverRoomWork(kTextRoom70PanelStatusFirst, 3);
		}
		if (parsed.matches("FREE BEE") || parsed.matches("OPEN JAR") ||
				parsed.matches("LET BEE GO") || parsed.matches("RELEASE BEE")) {
			if (!_state.inventory[kInventoryBee])
				return sayOverRoomWork(kTextRoom70MissingBee);
			return alive ? releaseBee() : sayOverRoomWork(kTextRoom70ReleaseAgainFirst, 2);
		}
	}
	return commonCommand(parsed);
}

bool Route::showZeldFace(const IconData faces[], byte &step, bool final) {
	const uint count = final ? 1 : 6;
	_host._lines.resize(count);
	for (uint i = 0; i < count; ++i) {
		if (!_host.text(final ? kTextRoom70FatalFinal : (GameTextId)(kTextRoom70FatalTerminalFirst + i), _host._lines[i]))
			return false;
	}
	if (final && !publishCue(kSoundCueTaps))
		return false;
	const Common::Rect window = _host.present(1, final);
	const int x = (int16)_state.character.lastLocationX, y = (int16)_state.character.lastLocationY;
	uint32 next = _host.gameTime() + 70;
	for (;;) {
		bool acknowledged;
		if (!_host.waitDialogFrame(next, acknowledged))
			return false;
		if (acknowledged)
			break;
		next += 70;
		if (++step == 20)
			step = 1;
		if (step < 10) {
			copy(_room.pixels, _work, x, y, 12, 18);
			if (!draw(_work, faces[step - 1], x, y, 7))
				return false;
			copy(_work, _live, x, y, 12, 18);
			_host.present(1, final);
		}
	}
	_host._lines.clear();
	restoreLiveFromWork(window);
	_host.present();
	return true;
}

bool Route::zeldAttack() {
	const int x = _zeldX, y = _zeldY - 4;
	const bool helmet = _state.flags[kFlagHelmetWorn];
	_host.clearTunes(_host.gameTime());
	IconData body[10];
	IconData faces[9];
	const char *archive = roomResourceArchive(70);
	for (uint i = 0; i < ARRAYSIZE(body); ++i) {
		if (!_resources.loadIcon(archive, numberedResourceName(helmet ? "R70E" : "R70EH", i + 1), body[i]))
			return false;
		if (i == 0) {
			resetWorkFromRoom();
			if (!draw(_work, body[0], x, y, 7))
				return false;
			copy(_work, _live, x, y, 46, 36);
			_host.present();
		}
	}
	if (!sayOverRoomWork(kTextRoom70FatalWarning, 1, 1))
		return false;
	for (uint i = 1; i < ARRAYSIZE(body); ++i) {
		copy(_room.pixels, _work, x, y, 46, 36);
		if (!draw(_work, body[i], x, y, 7))
			return false;
		copy(_work, _live, x, y, 46, 36);
		if (!_host.roomHold(130))
			return false;
	}
	if (!draw(_room.pixels, body[9], x, y, 7) || !draw(_work, body[9], x, y, 7))
		return false;
	_state.character.lastLocationX = x + 31;
	_state.character.lastLocationY = _zeldY + 13;
	byte face = 0;
	if (!loadFrames(archive, helmet ? "R70B" : "R70BH", faces, ARRAYSIZE(faces)))
		return false;
	return showZeldFace(faces, face, false) && showZeldFace(faces, face, true) && _host.postGameMenu();
}

} // End of namespace Earthrise
