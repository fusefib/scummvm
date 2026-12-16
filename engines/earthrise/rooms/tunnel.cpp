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

// Tunnel layouts for rooms 32-34, 40, 43-44, 46-47, 49, 51, 53-54, 60-61, 66-67, 76, 102, 106-107, 114, 116,
// 123-124, 127-128 and 132-135. Rooms 68, 70, 77, 78, 88 and 110 also use the top door.

namespace Earthrise {

const Route::Tunnel *Route::findTunnel(uint16 room) {
	// Named corridors call the resident TUNNEL. ROOM40 uses its artwork
	// and top-door routine, then checks the station ladder itself.
	static const Tunnel kTunnels[] = {
		{33, 35, 32, "COM3", 56, 89, 12, 78},
		{32, 33, 76, "COM2", 110, 90, 0, 0},
		{76, 32, 45, "COM1", 96, 88, 143, 78},
		{46, 45, 47, "SEC1", 56, 89, 12, 78},
		{47, 46, 48, "SEC2", 96, 88, 143, 78},
		{44, 43, 45, "LA1", 96, 88, 143, 78},
		{43, 42, 44, "LA2", 56, 89, 12, 78},
		{49, 45, 50, "GOB1", 56, 89, 12, 78},
		{51, 50, 52, "OB3", 96, 88, 143, 78},
		{53, 50, 54, "G3", 56, 89, 12, 78},
		{54, 53, 57, "G4", 96, 88, 143, 78},
		{60, 45, 61, "RL1", 56, 89, 12, 78},
		{61, 60, 62, "RL2", 96, 88, 143, 78},
		{66, 45, 37, "AO1", 56, 89, 12, 78},
		{67, 37, 68, "AO3", 96, 88, 143, 78},
		{102, 100, 108, "Q1", 96, 88, 143, 78},
		{106, 108, 107, "G1", 56, 89, 12, 78},
		{107, 106, 105, "G2", 96, 88, 143, 78},
		{132, 133, 108, "KM1", 96, 88, 143, 78},
		{133, 136, 132, "KM2", 56, 89, 12, 78},
		{134, 136, 135, "KM4", 56, 89, 12, 78},
		{135, 134, 100, "KM3", 96, 88, 143, 78},
		{34, 108, 109, "ER1", 56, 89, 12, 78},
		{123, 108, 124, "CR1", 56, 89, 12, 78},
		{124, 123, 125, "CR2", 96, 88, 143, 78},
		{127, 128, 108, "M1", 96, 88, 143, 78},
		{128, 129, 127, "M2", 56, 89, 12, 78},
		{114, 108, 115, "P1", 56, 89, 12, 78},
		{116, 115, 117, "P3", 96, 88, 143, 78},
		{40, 13, 41, "", 65, 87, 120, 77}
	};
	for (uint i = 0; i < ARRAYSIZE(kTunnels); ++i) {
		if (kTunnels[i].room == room)
			return &kTunnels[i];
	}
	return nullptr;
}

bool Route::prepareTunnelPanels(uint16 from) {
	const uint16 room = _tunnel->room;
	const bool right = (room == 61 && from == 60) || (room == 127 && from == 128);
	const bool left = (room == 60 && from == 61) || (room == 128 && from == 127);
	// Only the four bends retain the preceding scene while preparing the panel bank.
	if (!right && !left)
		_state.roomNumber = room;
	// VOL4A selects this neighbor before TUNNEL, and retains it across LOAD.
	_tunnelRight = room == 54 && _state.flags[kFlagSkylightBroken] ? 55 : _tunnel->right;
	_images.reserve(_tunnel->doorX ? kTunnelPanelFrames + kTopDoorFrames : kTunnelPanelFrames);
	if (!loadHeldImages("TPANEL", kTunnelPanelFrames, 22, 9, 1, true, "VOLUMEX"))
		return false;
	_state.left = 3;
	_state.right = 146;
	memset(_state.depth, 7, sizeof(_state.depth));
	// The bend is announced over the preceding room before LOADROOM.
	if (!left && !right)
		return true;
	const GameTextId lines[] = { kTextTunnelCurvePrefix, right ? kTextTunnelCurveRight : kTextTunnelCurveLeft };
	return _host.sayRoomText(lines, ARRAYSIZE(lines));
}

void Route::beginTunnelEntry(uint16 from, byte code) {
	_tunnelCode = code;
	if (_tunnel->doorX && _tunnelCode == kDoorApproachCode &&
			from == (_tunnel->leftDoor() ? _tunnel->left : _tunnelRight)) {
		_tunnelPhase = kTunnelEntryDelay;
		_doorStep = -1;
		_doorFrame = kTopDoorFrames - 1;
	}
}

uint16 Route::tunnelDoorDelay() const {
	if (_tunnelPhase == kTunnelEntryDelay)
		return (_state.roomNumber == 40 ? 250 : 100) + 250; // Caller, then OPENTDOOR.
	if (_tunnelPhase == kTunnelOpening || _tunnelPhase == kTunnelClosing)
		return 100;
	return 0;
}

bool Route::drawTunnelDoorFrame(bool commit) {
	// The six held panels precede the five door frames.
	const IconData &frame = _images[kTunnelPanelFrames + _doorFrame - 1].icon;
	const int x = _tunnel->doorX, y = _tunnel->doorY;
	if (commit)
		return draw(_room.pixels, frame, x, y) && draw(_work, frame, x, y);
	return draw(_live, frame, x, y);
}

bool Route::advanceTimedTunnelDoor(bool voiceActive) {
	if (_tunnelPhase == kTunnelEntryDelay) {
		_tunnelPhase = kTunnelOpening;
		if (!voiceActive)
			_cues.push_back(kSoundCueOpenNormal);
		return drawTunnelDoorFrame();
	}
	if (_doorFrame != (_doorStep < 0 ? 1 : kTopDoorFrames)) {
		_doorFrame += _doorStep;
		return drawTunnelDoorFrame();
	}
	// The endpoint has had its full 100 ms on screen.
	if (!drawTunnelDoorFrame(true))
		return false;
	const bool closing = _tunnelPhase == kTunnelClosing;
	_tunnelPhase = kTunnelNoDoor;
	if (closing)
		return changeRoom();
	_tunnelCode = actorSpecial();
	return true;
}

bool Route::moveTunnel(bool voiceActive) {
	if (_state.restored)
		return changeRoom();
	if (!moveActor())
		return false;
	if (_tunnelPhase == kTunnelMovingDoor) {
		if (!_state.moved)
			return true;
		if (_doorFrame != (_doorStep < 0 ? 1 : kTopDoorFrames)) {
			_doorFrame += _doorStep;
			return drawTunnelDoorFrame();
		}
		if (!drawTunnelDoorFrame(true))
			return false;
		_tunnelPhase = kTunnelNoDoor;
	} else {
		if (_state.character.room != _state.roomNumber)
			return changeRoom();
		const byte code = actorSpecial();
		const byte previous = _tunnelCode;
		_tunnelCode = code;
		const bool doorEdge = _state.roomNumber == 40 ?
				(previous == kSpecialNone && code == kDoorApproachCode) ||
				(previous == kDoorApproachCode && code == kSpecialNone) : previous != code;
		if (_tunnel->doorX && doorEdge) {
			_doorStep = code == kDoorApproachCode ? -1 : 1;
			_doorFrame = code == kDoorApproachCode ? 4 : 2;
			_tunnelPhase = kTunnelMovingDoor;
			if (!voiceActive)
				_cues.push_back(code == kDoorApproachCode ? kSoundCueOpenNormal : kSoundCueCloseNormal);
			return drawTunnelDoorFrame();
		}
	}
	return _state.roomNumber == 40 ? finishStationAccessMove(voiceActive) : finishTunnelIteration(voiceActive);
}

bool Route::finishTunnelIteration(bool voiceActive) {
	CharacterState &actor = _state.character;
	const int16 x = (int16)actor.x;
	bool closeDoor = false;
	if (x < (int16)_state.left) {
		actor.room = _tunnel->left;
		closeDoor = _tunnel->leftDoor();
	}
	if (x > (int16)_state.right) {
		actor.room = _tunnelRight;
		closeDoor = _tunnel->doorX && !_tunnel->leftDoor();
	}
	if (closeDoor)
		return closeTimedTunnelDoor(voiceActive);
	return finishRoomMove();
}

bool Route::operateTopDoor(int xPacked, int y, bool opening, bool timed) {
	const SoundCueCode sound = opening ? kSoundCueOpenNormal : kSoundCueCloseNormal;
	return playDoorToCompletion(_images.size() - kTopDoorFrames, kTopDoorFrames, xPacked, y, opening,
			_host._music.voiceActive(1) ? kSoundCueNone : sound, 0, 0, timed ? 100 : 0);
}

bool Route::closeTimedTunnelDoor(bool voiceActive) {
	// The destination is assigned before CLOSETDOOR. The live plane
	// still holds the actor from the last MOVE in the source room.
	_tunnelPhase = kTunnelClosing;
	_doorStep = 1;
	_doorFrame = 2;
	if (!voiceActive)
		_cues.push_back(kSoundCueCloseNormal);
	return drawTunnelDoorFrame();
}

} // End of namespace Earthrise
