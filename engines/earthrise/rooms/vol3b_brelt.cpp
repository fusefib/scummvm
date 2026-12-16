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

// ROOM77 and ROOM78 passage doors and the Brelt encounter.

namespace Earthrise {

bool Route::prepareBreltPassage() {
	const bool outer = _state.roomNumber == 77;
	if (!loadHeldImages("TPANEL", kTunnelPanelFrames, 22, 9, 1, true, "VOLUMEX") ||
			(outer && !loadHeldImages("TDOORR", kTopDoorFrames, 12, 54, 1, true, "VOLUMEX")))
		return false;
	_state.left = 2;
	_state.right = 149;
	memset(_state.depth, 7, sizeof(_state.depth));
	_breltPanel = true;
	return outer || loadHeldImages("TDOORL", kTopDoorFrames, 12, 54, 1, true, "VOLUMEX");
}

bool Route::drawBreltPassage() {
	const bool outer = _state.roomNumber == 77;
	if (!outer && _state.flags[kFlagBreltPresent]) {
		IconData brelt;
		if (!loadValidatedIcon(brelt, "R78O1", roomResourceArchive(78), 40, 22, 1, true) ||
				!draw(_room.pixels, brelt, 99, 108))
			return false;
	}
	return draw(_room.pixels, _images[kTunnelPanelFrames + kTopDoorFrames - 1].icon, outer ? 143 : 12, 78) &&
			draw(_room.pixels, _images[0].icon, outer ? 96 : 56, outer ? 88 : 89);
}

bool Route::enterBreltPassage(uint16 from, bool restore) {
	const bool outer = _state.roomNumber == 77;
	const bool west = outer ? from == 78 : from == 80 || from == 141;
	const bool east = outer ? from == 45 : from == 77;
	if (!restore)
		placePassageActor(west, east);
	if (!restore && (outer ? east : west) && actorSpecial() == kDoorApproachCode) {
		_host._status.clear();
		if (!_host.roomHold(500) || !operateTopDoor(outer ? 143 : 12, 78, true, true))
			return false;
	}
	_doorCode = actorSpecial();
	return true;
}

bool Route::moveBreltPassage() {
	const bool outer = _state.roomNumber == 77;
	const int doorX = outer ? 143 : 12;
	const byte code = actorSpecial();
	if (code != _doorCode && !operateTopDoor(doorX, 78, code == kDoorApproachCode, false))
		return false;
	_doorCode = code;
	CharacterState &actor = _state.character;
	if (actor.x < _state.left) {
		if (!outer && !operateTopDoor(doorX, 78, false, true))
			return false;
		actor.room = outer ? 78 : _state.flags[kFlagProjectionMotorStopped] ? 141 : 80;
	}
	if (actor.x > _state.right) {
		actor.room = outer ? 45 : 77;
		if (outer && !operateTopDoor(doorX, 78, false, true))
			return false;
	}
	return finishRoomMove();
}

bool Route::breltPassageCommand(ParsedCommand &parsed) {
	const bool outer = _state.roomNumber == 77;
	if (outer && parsed.matches("BODY") && !parsed.addWord("SUIT"))
		return false;
	if (outer && _state.flags[kFlagBreltPresent] && parsed.matches("SHOOT MONSTER LASER"))
		return sayOverRoomWork(kTextRoom77ShootMonsterFarFirst, 2);
	if (!outer && parsed.matches("LOOK BRELT"))
		return sayOverRoomWork(kTextRoom78LookBrelt);
	if (parsed.matches("LOOK WALL"))
		return sayOverRoomWork(outer ? kTextRoom77LookWallFirst : kTextRoom78LookWallFirst, 2);
	if (parsed.matches("LOOK AIRLOCK"))
		return sayOverRoomWork(outer ? kTextRoom77LookAirlock : kTextRoom78LookAirlock);
	if (parsed.matches("LOOK PANEL")) {
		if (outer && !atPosition(96, 90, 8))
			return sayOverRoomWork(farText());
		return sayOverRoomWork(outer ? kTextRoom77LookPanelFirst : kTextRoom78LookPanelFirst, outer ? 3 : 4);
	}
	if (outer) {
		const bool near = atPosition(92, 99, 15);
		if (near && parsed.matches("LOOK SUIT"))
			return sayOverRoomWork(kTextRoom77LookSuitFirst, 7);
		if (near && parsed.matches("LOOK HELMET"))
			return sayOverRoomWork(kTextRoom77LookHelmetFirst, 3);
		if (parsed.matches("LOOK FLOOR")) {
			const bool far = !near && (parsed.matches("HELMET") || parsed.matches("SUIT"));
			return sayOverRoomWork(far ? kTextRoom77LookFloorFar : kTextRoom77LookFloorFirst, far ? 1 : 2);
		}
	} else if (parsed.matches("LOOK DARTS") || parsed.matches("TAKE DARTS")) {
		return sayOverRoomWork(kTextRoom78LookDarts);
	}
	return commonCommand(parsed);
}

bool Route::faceBrelt() {
	const bool magnet = _state.flags[kFlagMagnetOn];
	const char *archive = roomResourceArchive(78);
	if (!publishCue(kSoundCueBrelt))
		return false;
	{
		IconData attack[18];
		const uint count = magnet ? 16 : 18;
		for (uint i = 0; i < count; ++i) {
			const uint width = magnet ? (i < 8 ? 52 : 54) : (i < 7 ? 60 : 36);
			const uint height = magnet ? (i < 8 ? 32 : 31) : (i < 7 ? 30 : 41);
			if (!loadValidatedIcon(attack[i], numberedResourceName(magnet ? "R78KM" : "R78DY", i + 1), archive,
					width, height, 1, true))
				return false;
		}
		_breltPanel = false;
		_state.character.figureCount = magnet ? 2 : 1;
		if (!walkManually(kDirectionLeft, 21))
			return false;
		if (magnet && !draw(_live, attack[0], 109, 95))
			return false;
		if (!sayOverRoomWork(magnet ? kTextRoom78MagnetWarningFirst : kTextRoom78FatalWarningFirst, magnet ? 3 : 2, 0, true))
			return false;
		if (!publishCue(kSoundCueBreltFire))
			return false;
		for (uint i = magnet ? 1 : 0; i < count; ++i) {
			const int x = magnet ? (i < 8 ? 109 : 105) : (i < 7 ? 106 : 123);
			if (!draw(_live, attack[i], x, 95))
				return false;
			if (magnet && i == 8) {
				if (!_host.roomHold(750) || !sayOverRoomWork(kTextRoom78MagnetDeflectedFirst, 3, 0, true))
					return false;
				if (!publishCue(kSoundCueBreltFire))
					return false;
			} else if (!_host.roomHold(magnet || i < 7 ? 42 : 142)) {
				return false;
			}
			if (!magnet && ((i == 6 && !_host.roomHold(300)) || (i == 11 && !_host.roomHold(170))))
				return false;
		}
	}
	return magnet ? driveOffBrelt() : dieFromDarts();
}

bool Route::driveOffBrelt() {
	const char *archive = roomResourceArchive(78);
	IconData hit[7];
	IconData retreat[3];
	IconData background;
	for (uint i = 0; i < ARRAYSIZE(hit); ++i)
		if (!loadValidatedIcon(hit[i], numberedResourceName("R78MD", i + 1), archive, 56, 31, 1, true))
			return false;
	for (uint i = 0; i < ARRAYSIZE(retreat); ++i)
		if (!loadValidatedIcon(retreat[i], numberedResourceName("R78MR", i + 1), archive, 40, 31, 1, false))
			return false;
	if (!loadValidatedIcon(background, "R78BACK1", archive, 56, 31, 1, true) ||
			!sayOverRoomWork(kTextRoom78MagnetRetreatFirst, 3, 0, true))
		return false;
	for (uint i = 0; i < ARRAYSIZE(hit); ++i)
		if (!draw(_live, hit[i], 99, 108) || !_host.roomHold(50))
			return false;
	if (!sayOverRoomWork(kTextRoom78MagnetRun, 1, 0, true))
		return false;
	copyPlane(_live, _room.pixels);
	if (!draw(_room.pixels, background, 99, 108))
		return false;
	resetWorkFromRoom();
	for (int x = 103; x <= 151; ++x) {
		const int width = MIN(21, 158 - x);
		copy(_room.pixels, _work, x - 1, 116, width, 25);
		const IconData &frame = retreat[(x - 101) % 3];
		if (!draw(_work, frame, x, 116, 7))
			return false;
		copy(_work, _live, x, 116, width, 25);
		if (!_host.roomHold(40))
			return false;
	}
	if (!loadValidatedIcon(background, "R78BACK2", archive, 34, 40, 1, true) ||
			!showRoomPatch(background, 121, 93, 17, 39))
		return false;
	if (!sayOverRoomWork(kTextRoom78BreltSurvivedFirst, 6))
		return false;
	_state.flags[kFlagBreltPresent] = _state.flags[kFlagMagnetOn] = false;
	scoreOnce(20, kScoreDriveOffBrelt);
	return true;
}

bool Route::dieFromDarts() {
	{
		IconData fall[6];
		for (uint i = 0; i < ARRAYSIZE(fall); ++i)
			if (!loadValidatedIcon(fall[i], numberedResourceName("R78FA", i + 1), roomResourceArchive(78), 54, 35, 1, true))
				return false;
		if (!sayOverRoomWork(kTextRoom78FatalFall, 1, 0, true))
			return false;
		for (uint i = 0; i < ARRAYSIZE(fall); ++i)
			if (!draw(_live, fall[i], 123, 95) || !_host.roomHold(130))
				return false;
		copyPlane(_live, _work);
	}
	if (!sayOverRoomWork(kTextRoom78BreltFatalFirst, 6, 0, true))
		return false;
	if (!_host.readRoomPassage(kTextRoom78FatalFinal, 1))
		return false;
	return publishCue(kSoundCueTaps) && waitOverRoomWork(1, false) && _host.postGameMenu();
}

} // End of namespace Earthrise
