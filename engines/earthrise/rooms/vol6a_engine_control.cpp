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

// ROOM111 engine controls, beams and firing switch.

namespace Earthrise {

namespace {

enum {
	kScreenFrames = 2,
	kPulseFrames = 8,
	kDoorFrames = 8,
	kPulseBank = kScreenFrames,
	kLeftOrBottomDoorBank = kPulseBank + kPulseFrames,
	kRightDoorBank = kLeftOrBottomDoorBank + kDoorFrames,
	kVerticalBeamImage = kRightDoorBank + kDoorFrames,
	kHorizontalBeamImage = kVerticalBeamImage + 1
};

} // End of anonymous namespace

bool Route::prepareEngineControl(uint16 from) {
	_beam.y = 26 + 2 * turboRandomRealDecile(_state.randomSeed);
	_beamStep.y = turboRandomRealBelowHalf(_state.randomSeed) ? 2 : -2;
	_beam.x = 30 + 2 * turboRandomRealDecile(_state.randomSeed);
	_beamStep.x = turboRandomRealBelowHalf(_state.randomSeed) ? 2 : -2;
	_enginePulse = 1;
	if (!loadHeldImages("R111S", kScreenFrames, 12, 7, 1, true) || !loadHeldImages("R111PB", kPulseFrames, 182, 3, 1, true) ||
			!loadHeldImages("R111DL", kDoorFrames, 20, 58, 1, false) || !loadHeldImages("R111DR", kDoorFrames, 20, 60, 1, false) ||
			!loadHeldImages("R111FFV", 1, 2, 65, 1, true) || !loadHeldImages("R111FFH", 1, 206, 2, 1, true))
		return false;
	setDepthBands(1, 114, 127);
	_state.left = 7;
	_state.right = 141;
	_state.bottom = 143;
	CharacterState &actor = _state.character;
	if (from == 110 || from == 113) {
		actor.setPosition(from == 110 ? 7 : 141, 75);
	} else if (from == 122) {
		actor.setPositionAndDirection(74, 143, kDirectionUp);
	}
	return true;
}

bool Route::drawEngineControlEntry(byte code) {
	if ((code != kFirstDoorCode && !draw(_room.pixels, _images[kLeftOrBottomDoorBank + kDoorFrames - 1].icon, 12, 60)) ||
			(code != kSecondDoorCode && !draw(_room.pixels, _images[kRightDoorBank + kDoorFrames - 1].icon, 135, 58)))
		return false;
	return !_state.flags[kFlagRoom111SmallDoorOpen] || (drawRoomIcon("R111DB1", 71, 145) && loadRoomAttributes("R111ATRO"));
}

bool Route::updateControlBeams() {
	if (_state.flags[kFlagMainEngineStarted]) {
		if (++_enginePulse > kPulseFrames)
			_enginePulse = 1;
		if (!draw(_work, _images[kPulseBank + _enginePulse - 1].icon, 34, 54))
			return false;
	}
	if (++_state.panelCounter > 5) {
		_state.panelCounter = 0;
		_state.panelFrame = kScreenFrames + 1 - _state.panelFrame;
	}
	if ((!_state.flags[kFlagEngineCableRepaired] && !draw(_work, _images[_state.panelFrame - 1].icon, 93, 99)) ||
			(!_state.flags[kFlagNavigationRepaired] && !draw(_work, _images[kScreenFrames - _state.panelFrame].icon, 101, 99)))
		return false;
	copy(_room.pixels, _work, _beam.x, 23, 1, 65);
	copy(_room.pixels, _work, 27, _beam.y, 102, 2);
	_beam.x += _beamStep.x;
	_beam.y += _beamStep.y;
	if (_beam.x == 28 || _beam.x == 128)
		_beamStep.x = -_beamStep.x;
	if (_beam.y == 22 || _beam.y == 86)
		_beamStep.y = -_beamStep.y;
	return draw(_work, _images[kVerticalBeamImage].icon, _beam.x, 23) &&
			draw(_work, _images[kHorizontalBeamImage].icon, 27, _beam.y);
}

void Route::publishControlBeams() {
	if (!_state.flags[kFlagEngineCableRepaired])
		copy(_work, _live, 93, 99, 6, 7);
	if (!_state.flags[kFlagNavigationRepaired])
		copy(_work, _live, 101, 99, 6, 7);
	copy(_work, _live, _beam.x - 2, 23, 5, 65);
	copy(_work, _live, 27, _beam.y - 2, 102, 6);
	if (_state.flags[kFlagMainEngineStarted])
		copy(_work, _live, 34, 54, 91, 3);
}

bool Route::loadControlDoor(bool left) {
	const char *prefix = left ? "R111DL" : "R111DB";
	if (!strcmp(_images[kLeftOrBottomDoorBank].name, left ? "R111DL1" : "R111DB1"))
		return true;
	for (uint i = 0; i < kDoorFrames; ++i) {
		if (!loadHeldImage(_images[kLeftOrBottomDoorBank + i], numberedResourceName(prefix, i + 1), roomResourceArchive(111),
				left ? 20 : 34, left ? 58 : 19, 1, false))
			return false;
	}
	return true;
}

bool Route::moveEngineControl() {
	CharacterState &actor = _state.character;
	if ((int16)actor.y > (int16)_state.bottom)
		actor.room = 122;
	if ((int16)actor.y >= 70 && (int16)actor.y <= 81) {
		if ((int16)actor.x > (int16)_state.right)
			actor.room = 113;
		if ((int16)actor.x < (int16)_state.left)
			actor.room = 110;
	}
	if (actor.room != 111)
		return changeRoom();
	const byte code = actorSpecial();
	if (code != _doorCode && (code == kFirstDoorCode || _doorCode == kFirstDoorCode) && !loadControlDoor(true))
		return false;
	return updateDoorPair(code, kLeftOrBottomDoorBank, kDoorFrames, 12, 60, 135, 58);
}

bool Route::engineControlCommand(ParsedCommand &parsed) {
	const bool atEngine = atPosition(59, 88, 5);
	const bool atSmallDoor = atPosition(91, 132, 3);
	if (parsed.matches("START")) {
		if (!atEngine)
			return sayOverRoomWork(farText());
		if (!parsed.addWord("BUTTON"))
			return false;
	}
	const bool look = parsed.matches("LOOK");
	if (parsed.matches("BUTTON")) {
		if (!atEngine && !atSmallDoor)
			return sayOverRoomWork(kTextRoom111ButtonFarFirst, 2);
		if (look)
			return atSmallDoor ? sayOverRoomWork(kTextRoom111ButtonSmallLook) : sayOverRoomWork(kTextRoom111ButtonEngineLookFirst, 3);
		if (parsed.matches("PRESS")) {
			if (atSmallDoor) {
				if (!loadControlDoor(false))
					return false;
				const bool opening = !_state.flags[kFlagRoom111SmallDoorOpen];
				_state.flags[kFlagRoom111SmallDoorOpen] = opening;
				IconData mask;
				if (!_resources.loadIcon(roomResourceArchive(111), opening ? "R111ATRO" : "R111ATRC", mask))
					return false;
				resetWorkFromRoom();
				if (!opening && !drawAttributes(mask, mask.x / 2, mask.y))
					return false;
				if (!playDoorToCompletion(kLeftOrBottomDoorBank, kDoorFrames, 71, 145, opening,
						opening ? kSoundCueOpenNormal : kSoundCueCloseNormal, 0, 0))
					return false;
				return !opening || drawAttributes(mask, mask.x / 2, mask.y);
			}
			if (_state.flags[kFlagMainEngineStarted])
				return sayOverRoomWork(kTextRoom111EngineAlready);
			if (!sayOverRoomWork(kTextRoom111EnginePress))
				return false;
			if (!_state.flags[kFlagEngineCableRepaired] || !_state.flags[kFlagNavigationRepaired])
				return sayOverRoomWork(kTextRoom111EngineBlockedFirst, 2);
			if (!sayOverRoomWork(kTextRoom111EngineRumbleFirst, 3))
				return false;
			if (!scoreAndPublish(40, kScoreStartEngine) || !sayOverRoomWork(kTextRoom111EngineCompleteFirst, 4))
				return false;
			_state.flags[kFlagMainEngineStarted] = true;
			return true;
		}
	}
	if (look && parsed.matches("SCREENS")) {
		if (!atPosition(94, 93, 8))
			return sayOverRoomWork(farText());
		const GameTextId lines[] = {
			kTextRoom111ScreensFirst,
			_state.flags[kFlagEngineCableRepaired] ? kTextRoom111ScreensEngineNominal : kTextRoom111ScreensEngineFailure,
			kTextRoom111ScreensSecond,
			_state.flags[kFlagNavigationRepaired] ? kTextRoom111ScreensNavigationNominal : kTextRoom111ScreensNavigationFailure
		};
		return _host.readRoomLines(lines, ARRAYSIZE(lines)) && waitOverRoomWork(0, false);
	}
	if (look && parsed.matches("TUNNEL"))
		return sayOverRoomWork(kTextRoom111TunnelLookFirst, _state.flags[kFlagMainEngineStarted] ? 8 : 4);
	if (_state.flags[kFlagMainEngineStarted] && look && parsed.matches("BEAMS"))
		return sayOverRoomWork(kTextRoom111BeamsLook);
	return commonCommand(parsed);
}

} // End of namespace Earthrise
