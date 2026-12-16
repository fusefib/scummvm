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
#include "earthrise/random.h"

// ROOM110 Glitten encounter and right-hand door.

namespace Earthrise {

bool Route::prepareGlittenHall(uint16 from, bool restore) {
	if (!loadHeldImages("TPANEL", kTunnelPanelFrames, 22, 9, 1, true, "VOLUMEX") ||
			(_state.flags[kFlagGlittenAlive] && (!loadHeldImages("R110GL", 3, 58, 49, 1, true) || !loadHeldImages("R110GLE", 4, 18, 9, 1, true))))
		return false;
	_state.left = 2;
	_state.right = 149;
	memset(_state.depth, 7, sizeof(_state.depth));
	_glitterCounter = 20;
	_edgeCounter = 18;
	if (!restore)
		placePassageActor(from == 109, from == 111);
	return loadHeldImages("TDOORR", kTopDoorFrames, 12, 54, 1, true, "VOLUMEX");
}

bool Route::drawGlittenHall() {
	if (!_state.flags[kFlagGlittenAlive] && (!drawRoomIcon("R110DEAD", 65, 80) || !loadRoomAttributes("R110ATR1")))
		return false;
	return draw(_room.pixels, _images.back().icon, 143, 78) && draw(_room.pixels, _images[0].icon, 96, 88);
}

bool Route::finishGlittenEntry(uint16 from) {
	if (from == 111 && actorSpecial() == kDoorApproachCode) {
		if (!_host.roomHold(500) || !operateTopDoor(143, 78, true, true))
			return false;
	}
	if (_state.flags[kFlagGlittenAlive])
		_cues.push_back(kSoundCueGlitten);
	_doorCode = actorSpecial();
	return true;
}

bool Route::updateGlittenWork() {
	if (!_state.flags[kFlagGlittenAlive])
		return draw(_work, _images[nextStationPanel()].icon, 96, 88);
	// Both clocks count down on each MOVEIT. A blank selector leaves the
	// previous pixels in work, including where the edge covers the body.
	static const byte kGlitterFrames[] = {1, 1, 2, 2, 3, 3, 2, 2, 1, 1};
	static const byte kEdgeFrames[] = {1, 2, 3, 4, 3, 2, 1};
	if (--_glitterCounter < 0)
		_glitterCounter = 20 + turboRandomRealScaled(_state.randomSeed, 40);
	if (--_edgeCounter < 0)
		_edgeCounter = 20 + turboRandomRealScaled(_state.randomSeed, 30);
	const uint body = _glitterCounter < (int)ARRAYSIZE(kGlitterFrames) ? kGlitterFrames[_glitterCounter] : 0;
	if (body || _edgeCounter < (int)ARRAYSIZE(kEdgeFrames)) {
		if (_images.size() != 18 || (body && !draw(_work, _images[5 + body].icon, 65, 85)))
			return false;
		if (_edgeCounter < (int)ARRAYSIZE(kEdgeFrames) &&
				!draw(_work, _images[8 + kEdgeFrames[_edgeCounter]].icon, 65, body ? body + 84 : 85))
			return false;
	}
	return draw(_work, _images[nextStationPanel()].icon, 96, 88);
}

bool Route::moveGlittenHall() {
	const byte code = actorSpecial();
	if (code != _doorCode && !operateTopDoor(143, 78, code == kDoorApproachCode, false))
		return false;
	_doorCode = code;
	CharacterState &actor = _state.character;
	if ((int16)actor.x < (int16)_state.left)
		actor.room = 109;
	if ((int16)actor.x > (int16)_state.right) {
		actor.room = 111;
		if (!operateTopDoor(143, 78, false, true))
			return false;
	}
	// VOL5B tests the creature before ROOMDONE, even after the closing door.
	if (_state.flags[kFlagGlittenAlive] && (int16)actor.x > 51)
		return glittenAttack();
	return actor.room == 110 ? daemon() : changeRoom();
}

bool Route::glittenAttack() {
	if (!sayOverRoomWork(kTextRoom110FatalWarningFirst, 2, 2))
		return false;
	const int y = (int16)_state.character.y;
	if (y != 95 && !walkManually(y > 95 ? kDirectionUp : kDirectionDown, y > 95 ? y - 95 : 95 - y))
		return false;
	if (!walkManually(kDirectionRight, 1) || !sayOverRoomWork(kTextRoom110FatalWhisperFirst, 2, 2))
		return false;
	for (uint i = 2; i <= 3; ++i)
		if (!drawHeld(_live, numberedResourceName("R110GL", i), 65, 85) || !_host.roomHold(100))
			return false;
	IconData fatal[15];
	if (!loadFrames(roomResourceArchive(110), "R110D", fatal, ARRAYSIZE(fatal)))
		return false;
	for (uint i = 0; i < ARRAYSIZE(fatal); ++i) {
		if (!draw(_work, fatal[i], 54, 84))
			return false;
		copy(_work, _live, 54, 84, 41, 51);
		if (!_host.roomHold(i < 6 ? 20 : 70))
			return false;
	}
	if (!sayOverRoomWork(kTextRoom110FatalResultFirst, 4, 1))
		return false;
	return publishCue(kSoundCueTaps) && sayOverRoomWork(kTextRoom110FatalTerminal, 1, 1, true) && _host.postGameMenu();
}

bool Route::glittenCommand(const ParsedCommand &parsed) {
	const bool alive = _state.flags[kFlagGlittenAlive];
	if (parsed.matches("LOOK AIRLOCK"))
		return sayOverRoomWork(kTextRoom110Airlock);
	if (parsed.matches("LOOK PANEL")) {
		if (!atPosition(96, 90, 8))
			return sayOverRoomWork(farText());
		const GameTextId lines[] = {
			kTextRoom110PanelFirst, kTextRoom110PanelSecond,
			alive ? kTextRoom110PanelLive : kTextRoom110PanelAbsent
		};
		return _host.readRoomLines(lines, ARRAYSIZE(lines)) && waitOverRoomWork(0, false);
	}
	if (parsed.matches("LOOK GLITTEN"))
		return sayOverRoomWork(alive ? kTextRoom110GlittenLiveFirst : kTextRoom110GlittenAbsentFirst, 3);
	if (parsed.matchesExactly("LOOK")) {
		const GameTextId lines[] = {
			kTextRoom110LookFirst, kTextRoom110LookSecond,
			kTextRoom110LookThird, kTextRoom110LookFourth,
			alive ? kTextRoom110LookLive : kTextRoom110LookAbsent
		};
		return _host.readRoomLines(lines, ARRAYSIZE(lines)) && waitOverRoomWork(0, false);
	}
	if (parsed.matches("TALK GLITTEN"))
		return sayOverRoomWork(alive ? kTextRoom110TalkLive : kTextRoom110TalkAbsent);
	if (parsed.matches("SHOOT GLITTEN LASER")) {
		if (!_state.inventory[kInventoryLaser])
			return sayOverRoomWork(kTextRoom110MissingLaser);
		if (!alive)
			return sayOverRoomWork(kTextRoom110AbsentCreature);
		if (!sayOverRoomWork(kTextRoom110LaserReplyFirst, 2) || !_host.readRoomPassage(kTextRoom110LaserResultFirst, 3))
			return false;
		return waitOverRoomWork(0, false, kSoundCueLaser);
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
