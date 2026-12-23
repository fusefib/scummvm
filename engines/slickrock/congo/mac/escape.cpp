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

#include "slickrock/congo/mac/game.h"

namespace SlickRock {
namespace CongoMac {

void Game::drawLaser() {
	if (!_tool.find(5900)) {
		_tool.clear();
		_tool.add(_res, 5900);
	}
	const bool chip = _held == kLaserChip || _held == kLaserReady;
	const bool diamond = _held == kLaserDiamond || _held == kLaserReady;
	_tool.show(5900, true);
	_tool.show(5902, chip);
	_tool.show(5903, diamond);
	_tool.show(5904, diamond && !_chargeTime);
	_tool.show(5905, chip);
	_tool.show(5906, diamond && _chargeTime);
	_tool.show(5907, chip);
	_tool.show(5908, diamond);
	_tool.draw(_canvas);
}

void Game::eject(int id) {
	const bool chip = id == 5907;
	const int slot = _state.slot(_held);
	if (slot < 0 || !_state.give(chip ? kChip : kDiamond))
		return;
	_held = _held == kLaserReady ? (chip ? kLaserDiamond : kLaserChip) : kLaser;
	_state.slots[slot] = _held;
	_dirty = true;
	cursor(_held + 50);
}

void Game::loadCase() {
	if (_view == 5803) {
		_sample = 0;
		_state.set(27, false);
		_room.show(5810, true);
		_room.show(5811, true);
		_room.show(5815, true);
		transmit(20);
		_sound.music("ENDGAME1.MID");
		after(60000, kCaseWarning);
	} else {
		_state.set(17, false);
		_state.set(18, false);
		after(15000, kChopper);
	}
}

void Game::analyzer(int id) {
	if (id == 5810 && (_held == kDiamond || _held == kStone)) {
		_sample = _held;
		_state.remove(_held);
		_held = 0;
		_room.show(5810, false);
		_room.show(5815, false);
		if (_sample == kDiamond) {
			movie("ENDGAME", "DIAMTEST.SMK", kPlayThrough);
			_state.set(27);
			_room.show(5818, true);
			after(15000, kCloseCase);
		} else if (!_state.has(27)) {
			movie("ENDGAME", "ROCKTEST.SMK", kPlayThrough);
			_room.show(5817, true);
			after(500, kRejectStone);
		}
		_room.show(_sample == kStone ? 5813 : 5814, true);
		_room.show(_sample == kStone ? 5821 : 5822, true);
	} else if ((id == 5821 || id == 5822) && !_held && _sample && _state.give(_sample)) {
		_held = _sample;
		_sample = 0;
		_room.show(5810, true);
		_room.show(5813, false);
		_room.show(5814, false);
		_room.show(5821, false);
		_room.show(5822, false);
		// Taking back the diamond leaves its test result valid until
		// the original close timer expires. The stone can replace it.
		if (!_state.has(27)) {
			_room.show(5817, false);
			_room.show(5815, true);
			after(60000, kCaseWarning);
		}
	}
	_dirty = true;
}

void Game::shoot(int id) {
	if (_chargeTime)
		return;
	if (id == 5713 && (_held == kLaserDiamond || _held == kLaserReady)) {
		_state.set(17);
	} else if (id == 5712 && _held == kLaserReady) {
		_state.set(18);
		_state.remove(kLaserReady);
	} else {
		return;
	}
	_held = 0;
	_sound.silence(Sound::kTarget);
	_sound.play(10119);
	if (_state.has(18)) {
		movie("ENDGAME", "EBLOWUP2.SMK", kPlayThrough);
		after(3000, kRescue);
	}
	_dirty = true;
}

void Game::endMessage(Message msg) {
	switch (msg) {
	case kCaseWarning:
		transmit(17);
		_sound.music("ENDGAME2.MID");
		after(60000, kCaseExpired);
		break;
	case kCaseExpired:
		transmit(18);
		post(kEscapeDeath);
		break;
	case kRejectStone:
		_room.show(5817, true, 1);
		after(60000, kCaseWarning);
		break;
	case kCloseCase:
		_state.set(27, false);
		if (!_sample) {
			_room.show(5818, false);
			_room.show(5815, true);
			after(60000, kCaseWarning);
			break;
		}
		movie("ENDGAME", _sample == kStone ? "ROCKCLOS.SMK" : "DIAMCLS.SMK", kPlayThrough);
		if (_sample == kDiamond) {
			_state.set(24);
			transmit(16);
		}
		go(kEnd, 8, kWest);
		break;
	case kChopper:
		startSprite("CHOPPE1A.SMK", 350, 28, "ENDGAME", kChopperNear);
		break;
	case kChopperNear:
		_room.show(5713, true);
		_room.show(5712, false);
		_room.show(5714, true);
		startSprite("CHOPPE1B.SMK", 350, 28, "ENDGAME", kChopperFar);
		break;
	case kChopperFar:
		_room.show(5713, false);
		_room.show(5714, false);
		_room.show(5712, true);
		if (_state.has(17)) {
			_room.show(5712, false);
			movie("ENDGAME", "EBLOWUP1.SMK", kPlayThrough);
			_sound.play(10423, Sound::kVoice);
			after(15000, kEscapeDeath);
		} else {
			startSprite("CHOPPER2.SMK", 0, 28, "ENDGAME");
			after(_state.has(24) ? 60000 : 90000, kEscapeDeath);
		}
		break;
	case kEscapeDeath:
		if (_state.has(24) || _sample == kDiamond)
			_state.give(kDiamond);
		_state.give(kStone);
		_state.set(24, false);
		_state.set(27, false);
		_sample = 0;
		_sound.silence(Sound::kTarget);
		movie("GLOBAL", "KGDEATH.SMK", kAllowSkip, 0, 0);
		checkpoint();
		break;
	case kRescue:
		transmit(19);
		after(3000, kAmyRuns);
		break;
	case kAmyRuns:
		startSprite("AMYRUN.SMK", 89, 236, "ENDGAME", kFinish);
		break;
	case kFinish:
		_sound.music("");
		movie("ENDGAME", "CREDITS.SMK", kAllowSkip, 172, 0);
		post(kMenu);
		break;
	default:
		break;
	}
	_dirty = true;
}

} // End of namespace CongoMac
} // End of namespace SlickRock
