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

#include "earthrise/route.h"
#include "earthrise/earthrise.h"
#include "earthrise/audio.h"
#include "earthrise/random.h"
#include "common/util.h"

namespace Earthrise {

// Shared movement and scenery pass, also called from scripted room actions.
// Keep scenery updates, actor composition and publication in their native order.

namespace {

// Shared movement also handles room-specific checks and animation during
// nested door and scripted actions. These small constants belong to that
// shared pass; their values are not global terrain or resource identities.
// Room/routine-specific values of the native special attribute.
enum {
	kLadderMountCode = 1,
	kLadderExitCode = 2,
	kLadderDropCode = 3,
	kLadderBlockedCode = 4,
	kForcefieldBarrierCode = 4,
	kSecurityBarrierCode = 2
};

// Entry fills consecutive native image slots. MOVE reuses their decoded pixels.
// ROOM5 loads R5D(7), R5PAN(6), R5OPEN(5), in that order.
// ROOM6 loads R6DL(7), R6DR(7), R6CPB(6), R6CPA(4), in that order.
enum {
	kRoom5PanelBank = 7,
	kRoom6ComputerBBank = 14,
	kRoom6ComputerABank = 20
};

// The resident FAR routine compares signed word distances after a 16-bit NEG.
int16 wordDistance(uint16 a, uint16 b) {
	uint16 difference = a - b;
	return (int16)((difference & 0x8000) ? (uint16)(0 - difference) : difference);
}

void nextFrame(uint16 &counter, uint16 &frame, uint16 period, int limit, uint16 reset = 0) {
	if (++counter >= period) {
		counter = reset;
		if ((int16)++frame > limit)
			frame = 1;
	}
}

} // End of anonymous namespace

byte Route::attribute(int xPacked, int y) const {
	const byte row = (byte)y;
	const uint offset = (row & 3) * 8192 + (row >> 2) * 160 + (byte)xPacked;
	return offset < _room.attributes.size() ? _room.attributes[offset] : 0xFF;
}

byte Route::actorSpecial() const {
	return (attribute(_state.character.x + 4, _state.character.y + footOffset()) >> 1) & 7;
}

bool Route::atPosition(uint16 xPacked, uint16 y, int radius) const {
	return wordDistance(_state.character.x, xPacked) <= radius && wordDistance(_state.character.y, y) <= radius;
}

bool Route::canWalk(int x, int foot, uint16 direction) const {
	const bool right = direction >= kDirectionRight && direction <= kDirectionDownRight;
	const int left = direction < kDirectionLeft ? 2 : right ? 4 : 0;
	const int last = direction < kDirectionLeft || right ? 7 : 3;
	for (int dx = left; dx <= last; ++dx)
		if (attribute(x + dx, foot) & 1)
			return false;
	if (direction >= kDirectionUpRight && direction <= kDirectionUpLeft) {
		const int edge = foot + (direction == kDirectionUpRight || direction == kDirectionUpLeft ? -1 : 1);
		return !(attribute(x, edge) & 1) && !(attribute(x + 5, edge) & 1) && !(attribute(x + 10, edge) & 1);
	}
	return true;
}

bool Route::drawStars(uint count, const IconData &icon, bool repair) {
	for (uint i = 0; i < count; ++i) {
		const int x = _stars[i].x, y = _stars[i].y;
		if (repair)
			copy(_room.pixels, _work, x - 1, y, 2, 1);
		if (_room.priorityAt(2 * x, y) == 15 && !draw(_work, icon, x, y))
			return false;
	}
	return true;
}

void Route::publishStars(uint count) {
	for (uint i = 0; i < count; ++i)
		copy(_work, _live, _stars[i].x - 1, _stars[i].y, 2, 1);
}

uint Route::advancePanel(uint16 period, int limit, uint16 reset) {
	nextFrame(_state.panelCounter, _state.panelFrame, period, limit, reset);
	return _state.panelFrame - 1;
}

uint Route::nextStationPanel() {
	return advancePanel(4, kTunnelPanelFrames, 1);
}

bool Route::drawPanel(Common::Rect &panel, uint frame, int xPacked, int y, int widthPacked, int height) {
	// Some panels publish a larger rectangle than the artwork after MOVEIT draws the actor.
	panel = Common::Rect(2 * xPacked, y, 2 * (xPacked + widthPacked), y + height);
	return draw(_work, _images[frame].icon, xPacked, y);
}

bool Route::updateScenery(Common::Rect &panel) {
	if (_state.roomNumber == 77 || _state.roomNumber == 78) {
		const bool outer = _state.roomNumber == 77;
		return !_breltPanel || drawPanel(panel, nextStationPanel(), outer ? 96 : 56, outer ? 88 : 89, 12, 10);
	}
	if (_state.roomNumber == 126)
		return drawPanel(panel, 15 + advancePanel(5, 4, 1), 28, 110, 5, 11);
	if (_state.roomNumber == 37 || _state.roomNumber == 115)
		return drawPanel(panel, nextStationPanel(), 110, 90, 12, 10);
	if (_state.roomNumber == 79 || _state.roomNumber == 81 || _state.roomNumber == 82)
		return drawProjectionWater(false);
	if (_state.roomNumber == 117)
		return updateMachinery();
	if (_state.roomNumber == 113)
		return updateNavigationComputer();
	if (_state.roomNumber == 84 && !_state.flags[kFlagProjectionMotorStopped] && _state.flags[kFlagMotorPanelOpen])
		return drawPanel(panel, 11 + advancePanel(5, 4), 49, 138, 3, 11);
	if (_state.roomNumber == 111)
		return updateControlBeams();
	if (_state.roomNumber == 39)
		return updateAntennaWork();
	if (_bedroom)
		return drawBedroomMirror();
	if (_state.roomNumber == 88 || _state.roomNumber == 95) {
		const bool hall = _state.roomNumber == 88;
		return drawPanel(panel, (hall ? 12 : 18) + nextStationPanel(), hall ? 126 : 106, 89, 11, 9);
	}
	if (_state.roomNumber == 99 || _state.roomNumber == 100) {
		const bool west = _state.roomNumber == 99;
		return drawPanel(panel, 6 + nextStationPanel(), west ? 96 : 54, west ? 88 : 83, 11, 9);
	}
	if (_state.roomNumber == 36)
		return drawPanel(panel, 10 + advancePanel(5, 4, 1), 115, 100, 3, 14);
	if (_state.roomNumber == 31)
		return drawPanel(panel, advancePanel(5, 4), 100, 130, 25, 21);
	if (_state.roomNumber == 130)
		return updateMineWork();
	if (_state.roomNumber == 4)
		return drawPanel(panel, advancePanel(5, 5), 31, 95, 7, 14);
	if (_state.roomNumber == 19 && _state.flags[kFlagForcefieldsActive])
		return drawExcavationField();
	if (_state.roomNumber == 110)
		return updateGlittenWork();
	if (_state.roomNumber == 35)
		return updateRadioRoom();
	if (_state.roomNumber == 57)
		return updateSpider();
	if (_state.roomNumber == 70 || _state.roomNumber == 71)
		return updateZeldRoom();
	if (_state.roomNumber == 62) {
		const uint frame = advancePanel(5, 5, 1);
		return draw(_work, _images[6 + frame].icon, 16, 114) && draw(_work, _images[11 + frame].icon, 140, 113);
	}
	if (_state.roomNumber == 48)
		return updateSecurityConsole();
	if (_state.roomNumber == 12)
		return updateLandingSlime();
	if (_state.roomNumber == 3)
		return updateFlightDeck();
	if (_state.roomNumber == 2)
		return updateAirlockStars();
	if (_state.roomNumber == 1)
		return updateBridge();
	if (_tunnel)
		return drawPanel(panel, nextStationPanel(), _tunnel->panelX, _tunnel->panelY, 12, 10);
	if (_state.roomNumber == 50 || _state.roomNumber == 68)
		return drawPanel(panel, 6 + nextStationPanel(), 54, 83, 12, 10);
	if (_state.roomNumber == 52) {
		const uint frame = advancePanel(5, 6);
		return draw(_work, _images[6 + frame].icon, 122, 122) && draw(_work, _images[12 + frame].icon, 131, 129);
	}
	if (_state.roomNumber == 5)
		return drawPanel(panel, kRoom5PanelBank + advancePanel(5, 6), 67, 94, 9, 7);
	if (_state.roomNumber != 6)
		return true;
	nextFrame(_state.room6ComputerACounter, _state.room6ComputerAFrame, 11, 4);
	if (!_state.room6ComputerACounter && _state.room6ComputerAFrame == 4) {
		_clearTunes = true;
		_cues.push_back(kSoundCueRoom6Computer);
	}
	if (!draw(_work, _images[kRoom6ComputerABank + _state.room6ComputerAFrame - 1].icon, 89, 110))
		return false;
	nextFrame(_state.room6ComputerBCounter, _state.room6ComputerBFrame, 6, 6);
	if (!draw(_work, _images[kRoom6ComputerBBank + _state.room6ComputerBFrame - 1].icon, 72, 86))
		return false;
	const GraphicsColors &colors = _resources.colors();
	for (uint i = 0; i < 6; ++i) {
		const int x = 155 + 2 * turboRandom(_state.randomSeed, 6);
		const int y = 102 + 2 * turboRandom(_state.randomSeed, 8);
		_room.pixels[y * kScreenWidth + x] = turboRandom(_state.randomSeed, 2) ?
				colors.canonicalIndicatorOff : colors.canonicalIndicatorOn;
	}
	copy(_room.pixels, _work, 77, 102, 7, 16);
	return true;
}

bool Route::moveActor() {
	if (!_ready)
		return false;
	CharacterState &character = _state.character;
	const uint16 dir = character.direction < kDirectionCount ? character.direction : (uint16)kDirectionNone;
	// Native MOVE cadence: one at fast, two at normal, three at slow.
	const uint16 cadence = character.speed < 11 ? 11 - character.speed : 0;
	_state.moved = ++_state.moveCounter >= cadence;
	if (_state.moved) {
		_state.moveCounter = 0;
		if (character.beeIn > kBeeInJar0 && character.beeIn < kBeeDeadInCylinder50)
			++_state.beeCounter;
	}
	const int x = character.x + directionDeltaX(dir), y = character.y + directionDeltaY(dir);
	const int sample = dir < kDirectionLeft ? 5 : dir >= kDirectionRight && dir <= kDirectionDownRight ? 7 : 2;
	const int foot = y + footOffset();
	_state.specialCode = (attribute(x + sample, foot) >> 1) & 7;
	const bool blocked = _state.flags[kFlagOnLadder] ? _state.specialCode == kLadderBlockedCode : !canWalk(x, foot, dir);
	if (blocked ||
			(_state.roomNumber == 19 && _state.flags[kFlagForcefieldsActive] && _state.specialCode == kForcefieldBarrierCode) ||
			(_state.specialCode == kSecurityBarrierCode && ((_state.roomNumber == 41 && _state.flags[kFlagStationGateClosed]) ||
			(_state.roomNumber == 42 && !_state.inventory[kInventoryBadge])))) {
		character.direction = kDirectionNone;
	} else if (_state.moved) {
		character.setPosition(x, y);
	}
	// COMSUBS repairs the previous actor before modifying room work, then
	// publishes the player followed by the updated room rectangles.
	const int oldX = (int16)_state.previousX - 1, oldY = (int16)_state.previousY - 2;
	copy(_room.pixels, _work, oldX, oldY, 13, 37);
	if (wordDistance(_state.previousX, character.x) > 1 || wordDistance(_state.previousY, character.y) > 2)
		copy(_room.pixels, _live, oldX, oldY + 1, 13, 36);
	_state.previousX = character.x;
	_state.previousY = character.y;
	Common::Rect panel;
	if (!updateScenery(panel))
		return false;
	if (character.direction && _state.moved && ++character.figureCount > (_state.inHub ? 8 : 7))
		character.figureCount = 1;
	if (!renderPlayerFigure(_figures, _state, _room, _work))
		return false;
	if (_state.roomNumber == 130 && _state.flags[kFlagTymakAlive] &&
			!compositeFigure3D(_room, _images[kTymakBank + _tymakFrame - 1].icon, _tymakX, _tymakY, 7, _work))
		return false;
	copy(_work, _live, (int16)character.x - 1, (int16)character.y - 2, 12, 37);
	if (!panel.isEmpty()) {
		restoreLiveFromWork(panel);
	} else if (_state.roomNumber == 79 || _state.roomNumber == 81 || _state.roomNumber == 82) {
		return drawProjectionWater(true);
	} else if (_state.roomNumber == 117) {
		copy(_work, _live, 125, 113, 10, 16);
		copy(_work, _live, 79, 33, 13, 13);
		copy(_work, _live, 144, 1, 8, 64);
	} else if (_state.roomNumber == 113) {
		publishNavigationComputer();
	} else if (_state.roomNumber == 111) {
		publishControlBeams();
	} else if (_state.roomNumber == 130) {
		copy(_work, _live, 151, 83, 3, 11);
		if (_state.flags[kFlagTymakAlive])
			copy(_work, _live, _tymakX - 1, _tymakY - 2, 24, 19);
	} else if (_state.roomNumber == 1) {
		publishBridge();
	} else if (_bedroom) {
		copy(_work, _live, _bedroom->mirrorX, _bedroom->mirrorY, _bedroom->sideMirror() ? 7 : 10, _bedroom->sideMirror() ? 31 : 24);
	} else if (_state.roomNumber == 39 && _state.flags[kFlagAntennaPowered]) {
		copy(_work, _live, 94, 109, 11, 14);
		if (_state.flags[kFlagMultiuse42])
			copy(_work, _live, 35, 100, 24, 46);
	} else if (_state.roomNumber == 19 && _state.flags[kFlagForcefieldsActive]) {
		publishExcavationField();
	} else if (_state.roomNumber == 48) {
		copy(_work, _live, 57, 73, 38, 6);
		copy(_work, _live, 58, 79, 35, 18);
	} else if (_state.roomNumber == 12 && _state.flags[kFlagMainEngineStarted] && _state.flags[kFlagSlimeAlive]) {
		copy(_work, _live, 86, 94, 14, 7);
	} else if (_state.roomNumber == 3) {
		publishFlightDeck();
	} else if (_state.roomNumber == 2) {
		publishAirlockStars();
	} else if (_state.roomNumber == 110) {
		if (_state.flags[kFlagGlittenAlive])
			copy(_work, _live, 65, 85, 29, 49);
		copy(_work, _live, 96, 88, 12, 10);
	} else if (_state.roomNumber == 70 || _state.roomNumber == 71) {
		const bool hall = _state.roomNumber == 70;
		if (hall && _state.flags[kFlagZeldAlive] && _zeldY)
			copy(_work, _live, _zeldX - 1, _zeldY - 1, 30, 36);
		copy(_work, _live, hall ? 96 : 63, hall ? 88 : 89, 12, 10);
	} else if (_state.roomNumber == 62) {
		copy(_work, _live, 16, 114, 7, 15);
		copy(_work, _live, 140, 113, 18, 20);
	} else if (_state.roomNumber == 52) {
		copy(_work, _live, 122, 122, 15, 4);
		copy(_work, _live, 131, 129, 6, 6);
	} else if (_state.roomNumber == 35) {
		copy(_work, _live, 75, 75, 8, 18);
		copy(_work, _live, 42, 98, 3, 21);
		copy(_work, _live, 11, 120, 9, 26);
	} else if (_state.roomNumber == 6) {
		copy(_work, _live, 89, 110, 8, 7);
		copy(_work, _live, 72, 86, 46, 14);
		copy(_work, _live, 77, 102, 7, 16);
	}
	return true;
}

bool Route::walkManually(uint16 direction, uint steps) {
	if (!steps)
		return true;
	_state.character.direction = _state.character.lastDirection = direction;
	// MOVEMANUAL runs MOVEIT without MOVE's input or speed delay.
	// Pace its drawing so intermediate poses reach the display.
	while (steps--) {
		do {
			if (!_host.waitRoomDeadline(_host._screenDeadline) || !moveActor())
				return false;
			_host.advanceScreenDeadline(_host.gameTime());
			_host.present();
		} while (!_state.moved);
	}
	_state.character.direction = kDirectionNone;
	return true;
}

bool Route::updateLadder() {
	CharacterState &character = _state.character;
	if (!_state.flags[kFlagOnLadder] && _state.specialCode == kLadderMountCode) {
		character.y -= 2;
		_state.flags[kFlagOnLadder] = true;
	} else if (_state.flags[kFlagOnLadder] && _state.specialCode == kLadderExitCode) {
		character.x += directionDeltaX(character.direction) * 8;
		character.y += directionDeltaY(character.direction) * 8;
		_state.flags[kFlagOnLadder] = false;
	} else if (_state.flags[kFlagOnLadder] && _state.specialCode == kLadderDropCode) {
		character.y += 4;
		character.direction = kDirectionNone;
		character.lastDirection = kDirectionDown;
		_state.flags[kFlagOnLadder] = false;
	} else {
		return true;
	}
	return moveActor();
}

} // End of namespace Earthrise
