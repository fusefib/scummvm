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

// ROOM48 security office, console chair and laser puzzle.

namespace Earthrise {

namespace {

enum { kOfficeDoor = 0, kForcefield = 6, kConsoleTop = 10, kConsoleBody = 18 };

} // End of anonymous namespace

bool Route::prepareSecurityOffice(uint16 from) {
	_state.left = 2;
	for (uint row = 0; row < kDepthRowCount; ++row)
		_state.depth[row] = row < 120 ? 10 : row < 139 ? 8 : 6;
	_images.reserve(kConsoleBody + 7);
	if (!loadHeldImages("R48D", 6, 26, 59, 1, true) || !loadHeldImages("R48FF", 4, 12, 8, 1, true) ||
			!loadHeldImages("R48CT", 8, 76, 6, 1, true) || !loadHeldImages("R48CB", 7, 70, 18, 1, false))
		return false;
	for (uint i = 0; i < 7; ++i)
		if (!validateFigurePixels(_images[kConsoleBody + i].icon))
			return false;
	if (from == 47)
		_state.character.setPositionAndDirection(3, 85, kDirectionRight);
	_consoleTopPulse = _consoleBodyPulse = _forcefieldPulse = 0;
	return true;
}

bool Route::drawSecurityOfficeEntry(byte code) {
	if (!draw(_room.pixels, _images[kOfficeDoor + (code == kFirstDoorCode ? 0 : 5)].icon, 4, 64) ||
			!draw(_room.pixels, _images[kForcefield].icon, 152, 89) ||
			!draw(_room.pixels, _images[kConsoleTop].icon, 57, 73) ||
			!draw(_room.pixels, _images[kConsoleBody].icon, 58, 79))
		return false;
	if ((_state.flags[kFlagSecurityDoorDamaged] && !drawRoomIcon("R48O1", 120, 100)) ||
			(!_state.flags[kFlagForcefieldsActive] && !drawRoomIcon("R48LP18", 146, 88)))
		return false;
	if (_state.flags[kFlagMultiuse41]) {
		IconData chair;
		const char *name = _state.flags[kFlagHelmetWorn] ? "R48S3" : "R48S2";
		return loadValidatedIcon(chair, name, roomResourceArchive(48), 28, 20, 1, true) &&
				draw(_room.pixels, chair, 60, 133);
	}
	return true;
}

bool Route::updateSecurityConsole() {
	// MOVEIT advances the two console strips even inside the resident door.
	_consoleTopPulse = (_consoleTopPulse + 1) % 20;
	_consoleBodyPulse = (_consoleBodyPulse + 1) % 28;
	if (_consoleBodyPulse == 12)
		_cues.push_back(kSoundCueRoom48Console);
	return draw(_work, _images[kConsoleTop + _consoleTopPulse / 5].icon, 57, 73) &&
			draw(_work, _images[kConsoleBody + _consoleBodyPulse / 4].icon, 58, 79);
}

bool Route::moveSecurityOffice() {
	if (_state.moved && _state.flags[kFlagForcefieldsActive]) {
		if (_forcefieldPulse % 3 == 2 && !draw(_live, _images[kForcefield + _forcefieldPulse / 3].icon, 152, 89))
			return false;
		_forcefieldPulse = (_forcefieldPulse + 1) % 12;
	}
	const byte code = _state.specialCode;
	if (_doorCode != code) {
		static const Door kSecurityOfficeDoor = {kOfficeDoor, 4, 64, 15, 61, kFirstDoorCode, 6};
		return beginDoor(kSecurityOfficeDoor, code == kFirstDoorCode);
	}
	return finishSecurityOfficeMove();
}

bool Route::finishSecurityOfficeMove() {
	if (_state.character.x < _state.left)
		_state.character.room = 47;
	return finishRoomMove();
}

bool Route::useSecurityChair(bool sit) {
	CharacterState &actor = _state.character;
	if (sit && _state.flags[kFlagMultiuse41])
		return sayOverRoomWork(kTextRoom48AlreadySeated);
	if (!sit && !_state.flags[kFlagMultiuse41])
		return sayOverRoomWork(kTextRoom48AlreadyStanding);
	if (sit && !atPosition(63, 136, 12))
		return sayOverRoomWork(kTextRoom48ChairFarFirst, 2);

	IconData chair;
	const char *name = sit ? (_state.flags[kFlagHelmetWorn] ? "R48S3" : "R48S2") : "R48S1";
	if (!loadValidatedIcon(chair, name, roomResourceArchive(48), 28, 20, 1, true))
		return false;
	if (sit) {
		actor.lastLocationX = actor.x;
		actor.lastLocationY = actor.y;
		actor.setPosition(140, 40);
	} else {
		actor.setPosition(actor.lastLocationX, actor.lastLocationY);
	}
	resetWorkFromRoom();
	if (!draw(_room.pixels, chair, 60, 133))
		return false;
	copy(_room.pixels, _work, 60, 133, 14, 20);
	if (!sit && !_host.roomMove())
		return false;
	copy(_work, _live, 54, 125, 60, 60);
	_state.flags[kFlagMultiuse41] = sit;
	return true;
}

bool Route::readSecurityMemo() {
	if (!_state.inventory[kInventoryGlasses])
		return sayOverRoomWork(kTextRoom48MemoMissingGlasses);
	IconData memo;
	if (!loadValidatedIcon(memo, "R48VIEW", roomResourceArchive(48), 194, 113, 1, true))
		return false;
	resetWorkFromRoom();
	if (!draw(_live, memo, 24, 41) || !sayOverRoomWork(kTextRoom48MemoReadFirst, 2, 1))
		return false;
	copy(_work, _live, 24, 41, 97, 113);
	scoreOnce(5, kScoreReadSecurityMemo);
	return true;
}

bool Route::fireSecurityLaser(LaserTarget target) {
	const bool reflection = target == kGlass;
	const bool panel = target == kForcefieldPanel;
	const uint count = reflection ? 17 : panel ? 18 : 12;
	const char *prefix = reflection ? "R48LG" : panel ? "R48LP" : "R48LD";
	const char *archive = roomResourceArchive(48);
	Common::Array<IconData> frames(count);
	for (uint i = 0; i < count; ++i) {
		const int width = reflection ? (i < 9 ? 86 : i < 15 ? 40 : 34) : panel ? (i < 7 ? 108 : 26) : 56;
		const int height = reflection ? 38 : panel ? (i < 7 ? 8 : 42) : 16;
		if (!loadValidatedIcon(frames[i], numberedResourceName(prefix, i + 1), archive, width, height, 1, true, kImageAction))
			return false;
	}
	CharacterState &actor = _state.character;
	const int targetY = reflection ? 112 : 90;
	if (!walkManually(actor.x > 102 ? kDirectionLeft : kDirectionRight, ABS((int)actor.x - 102)) ||
			!walkManually(actor.y > targetY ? kDirectionUp : kDirectionDown, ABS((int)actor.y - targetY)) ||
			!walkManually(kDirectionRight, 1))
		return false;
	_state.previousX = actor.x;
	_state.previousY = actor.y;
	const int x = reflection ? 97 : panel ? 105 : 104;
	const int y = reflection ? 110 : panel ? 102 : 98;
	if (!draw(_live, frames[0], x, y) || !sayOverRoomWork(reflection ? kTextRoom48ReflectionIntro :
			panel ? kTextRoom48PanelLaserIntro : kTextRoom48DoorLaserIntro, 1, 2))
		return false;
	if (!publishCue(kSoundCueLaser))
		return false;
	for (uint i = 1; i < count; ++i) {
		const bool atPanel = panel && i >= 7;
		if (!draw(_live, frames[i], atPanel ? 146 : x, atPanel ? 88 : y) ||
				!_host.roomHold(reflection ? 70 : atPanel ? 50 : 40))
			return false;
	}
	if (reflection) {
		frames.clear();
		if (!sayOverRoomWork(kTextRoom48ReflectionAfterFirst, 6, 1))
			return false;
		return publishCue(kSoundCueTaps) && sayOverRoomWork(kTextRoom48ReflectionTerminal, 1, 0, true) && _host.postGameMenu();
	}
	if (panel) {
		if (!draw(_room.pixels, frames.back(), 146, 88) || !draw(_work, frames.back(), 146, 88) ||
				!sayOverRoomWork(kTextRoom48PanelLaserAfterFirst, 2, 2))
			return false;
		_state.flags[kFlagForcefieldsActive] = false;
		scoreOnce(12, kScoreDisableForcefields);
	} else {
		if (!sayOverRoomWork(kTextRoom48DoorLaserAfterFirst, 3, 1))
			return false;
		_state.flags[kFlagSecurityDoorDamaged] = true;
		IconData hole;
		if (!loadValidatedIcon(hole, "R48O1", archive, 16, 13, 1, true))
			return false;
		resetWorkFromRoom();
		if (!draw(_room.pixels, hole, 120, 100) || !draw(_work, hole, 120, 100))
			return false;
		scoreOnce(3, kScoreDamageSecurityDoor);
	}
	return true;
}

bool Route::securityOfficeCommand(ParsedCommand &parsed) {
	const CharacterState &actor = _state.character;
	const bool seated = _state.flags[kFlagMultiuse41];
	if (parsed.matches("SIT"))
		return useSecurityChair(true);
	if (parsed.matches("STAND") || parsed.matches("GET UP"))
		return useSecurityChair(false);
	if (parsed.matches("LOOK PANEL")) {
		if (seated)
			return sayOverRoomWork(kTextRoom48PanelSeatedFirst, 2);
		if (_state.flags[kFlagForcefieldsActive])
			return sayOverRoomWork(kTextRoom48PanelPrefixFirst, 3);
		const GameTextId lines[] = {
			kTextRoom48PanelPrefixFirst, kTextRoom48PanelPrefixSecond, kTextRoom48PanelDamagedThird,
			kTextRoom48PanelDamagedFourth, kTextRoom48PanelDamagedFifth, kTextRoom48PanelDamagedSixth,
			kTextRoom48PanelDamagedSeventh
		};
		return _host.readRoomLines(lines, ARRAYSIZE(lines)) && waitOverRoomWork(0, false);
	}
	if (parsed.matches("LOOK DOOR"))
		return _state.flags[kFlagSecurityDoorDamaged] ? sayOverRoomWork(kTextRoom48DoorDamagedFirst, 3) : sayOverRoomWork(kTextRoom48DoorIntactFirst, 5);
	if (parsed.matches("BREAK DOOR"))
		return sayOverRoomWork(kTextRoom48BreakDoor);
	if (parsed.matches("BREAK GLASS"))
		return sayOverRoomWork(kTextRoom48BreakGlass);

	static const struct { const char *phrase; GameTextId text; byte lines; } kAccessResponses[] = {
		{"OPEN DOOR", kTextRoom48OpenDoorRefusal, 1}, {"LOOK LOCK", kTextRoom48LockPrefix, 2},
		{"REMOVE LOCK", kTextRoom48RemoveLock, 1}, {"TURN KNOB", kTextRoom48TurnKnobFirst, 2}
	};
	for (uint i = 0; i < ARRAYSIZE(kAccessResponses); ++i) {
		if (parsed.matches(kAccessResponses[i].phrase)) {
			if (ABS((int)actor.x - 122) > 15 || ABS((int)actor.y - 105) > 15)
				return sayOverRoomWork(farText());
			return sayOverRoomWork(kAccessResponses[i].text, kAccessResponses[i].lines);
		}
	}
	if (parsed.matches("FIRE LASER")) {
		if (!_state.inventory[kInventoryLaser])
			return sayOverRoomWork(kTextRoom48LaserMissing);
		if (!actor.lampPower)
			return sayOverRoomWork(kTextRoom48LaserEmpty);
		if (_state.flags[kFlagHelmetWorn])
			return sayOverRoomWork(kTextRoom48LaserHelmetFirst, 3);
		if (parsed.matches("THROUGH DOOR"))
			return sayOverRoomWork(kTextRoom48LaserThroughDoorFirst, 2);
		const bool door = parsed.matches("DOOR");
		const bool panel = parsed.matches("PANEL HOLE");
		if (door || panel || parsed.matches("GLASS") || parsed.matches("PANEL")) {
			if (actor.x < 98)
				return sayOverRoomWork(kTextRoom48LaserPosition);
			if (door && _state.flags[kFlagSecurityDoorDamaged])
				return sayOverRoomWork(kTextRoom48DoorAlreadyDamagedFirst, 2);
			if (!door && panel && !_state.flags[kFlagForcefieldsActive])
				return sayOverRoomWork(kTextRoom48PanelAlreadyDamagedFirst, 2);
			if (!door && panel && !_state.flags[kFlagSecurityDoorDamaged])
				return sayOverRoomWork(kTextRoom48PanelDoorIntact);
			return fireSecurityLaser(door ? kDoorLock : panel ? kForcefieldPanel : kGlass);
		}
	}
	if (_state.flags[kFlagSecurityDoorDamaged] && parsed.matches("LOOK HOLE"))
		return sayOverRoomWork(kTextRoom48LookHoleFirst, 3);
	if (parsed.matches("SHOOT LOCK")) {
		const GameTextId lines[] = {kTextRoom48LockPrefix, kTextRoom48ShootLockSecond, kTextRoom48ShootLockThird};
		return _host.readRoomLines(lines, ARRAYSIZE(lines)) && waitOverRoomWork(0, false);
	}
	if (parsed.matches("BULLETIN") && !parsed.addWord("BOARD"))
		return false;
	if (parsed.matches("LOOK MEMO GLASSES") || parsed.matches("LOOK BOARD GLASSES"))
		return readSecurityMemo();
	if (parsed.matches("LOOK MEMO"))
		return sayOverRoomWork(kTextRoom48MemoUnreadableFirst, 2);
	const bool look = parsed.matches("LOOK TERMINAL");
	if (look || parsed.matches("USE TERMINAL") || parsed.matches("TERMINAL ON")) {
		if (seated)
			return useSecurityTerminal();
		return sayOverRoomWork(look ? kTextRoom48LookTerminalStanding : kTextRoom48UseTerminalStanding, 1, 1);
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
