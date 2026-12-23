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
		_room.show(5810, true);
		_room.show(5811, true);
		_room.show(5815, true);
		transmit(20);
		_sound.music("ENDGAME1.MID");
		_case.open(now());
	} else {
		if (_case.sample == kStone)
			transmit(16);
		_flight.start(_case.sample, now());
		after(15000, kChopper);
	}
}

void Game::tickCase() {
	if (_case.closes(now())) {
		_case.verified = false;
		post(kCloseCase);
	} else if (_case.reminder(now())) {
		post(_case.warned ? kCaseExpired : kCaseWarning);
	}
}

void Game::analyzer(int id) {
	if (id == 5810 && (_held == kDiamond || _held == kStone)) {
		const int item = _held;
		_state.remove(item);
		_held = 0;
		_room.show(5810, false);
		if (item == kDiamond || !_case.verified) {
			_room.show(5817, false);
			_room.show(5818, false);
			movie("ENDGAME", item == kDiamond ? "DIAMTEST.SMK" : "ROCKTEST.SMK", kPlayThrough);
			after(500, kCaseLight);
		}
		_case.insert(item, now());
		_room.show(item == kStone ? 5813 : 5814, true);
		_room.show(item == kStone ? 5821 : 5822, true);
	} else if ((id == 5821 || id == 5822) && !_held && _case.sample && _state.give(_case.sample)) {
		_held = _case.sample;
		_case.sample = 0;
		_room.show(5810, true);
		_room.show(5813, false);
		_room.show(5814, false);
		_room.show(5821, false);
		_room.show(5822, false);
		if (!_case.verified) {
			_deadline = 0;
			_room.show(5817, false);
		}
	}
	_dirty = true;
}

void Game::tickFlight() {
	if (_flight.expire(now())) {
		stopSprite();
		_sound.silence(Sound::kTarget);
		_sound.play(10425, Sound::kVoice);
		if (_flight.outcome == Flight::kLostDiamond) {
			_state.give(kDiamond);
			_soundEnd = kEscapeDeath;
		} else {
			after(3000, kEscapeDeath);
		}
	}
}

void Game::shoot(int id) {
	if (_chargeTime || !_flight.shoot(id, _held))
		return;
	_deadline = 0;
	stopSprite();
	_sound.silence(Sound::kTarget);
	_sound.play(10119);
	_soundEnd = kResolveShot;
	_dirty = true;
}

void Game::endMessage(Message msg) {
	switch (msg) {
	case kBeachSprite:
		startSprite("M52E2000.SMK", 131, 240, "ENDGAME", kBeachPause);
		break;
	case kBeachPause:
		after(3000, kBeachSprite);
		break;
	case kCaseWarning:
		transmit(17);
		_sound.music("ENDGAME2.MID");
		_case.warned = true;
		_case.remindAt = now() + 60000;
		break;
	case kCaseExpired:
		transmit(18);
		_state.give(kStone);
		movie("GLOBAL", "KGDEATH.SMK", kAllowSkip, 0, 0);
		checkpoint();
		break;
	case kCaseLight:
		if (_case.verified || _case.sample)
			_room.show(_case.verified ? 5818 : 5817, true);
		break;
	case kCloseCase:
		_room.show(5818, false);
		if (!_case.sample)
			break;
		movie("ENDGAME", _case.sample == kStone ? "ROCKCLOS.SMK" : "DIAMCLS.SMK", kPlayThrough);
		if (_case.sample == kDiamond) {
			_room.show(5816, true);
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
		startSprite("CHOPPER2.SMK", 0, 28, "ENDGAME");
		break;
	case kResolveShot:
		_room.show(5713, false);
		_room.show(5714, false);
		_room.show(5712, false);
		if (_flight.outcome == Flight::kHitHelicopter) {
			movie("ENDGAME", "EBLOWUP1.SMK", kPlayThrough);
			_sound.play(10423, Sound::kVoice);
			after(15000, kLastWords);
		} else {
			_state.remove(kLaserReady);
			_sound.music("");
			movie("ENDGAME", "EBLOWUP2.SMK", kPlayThrough);
			_held = 0;
			after(3000, kRescue);
		}
		break;
	case kLastWords:
		_sound.play(10424, Sound::kVoice);
		_soundEnd = kEscapeDeath;
		break;
	case kEscapeDeath:
		// 57 West returns the stone before ShowPointer puts the
		// carried item back into the first free inventory slot.
		if (_held)
			_state.remove(_held);
		_state.give(kStone);
		if (_held)
			_state.give(_held);
		_held = 0;
		_sound.silence(Sound::kTarget);
		movie("GLOBAL", "KGDEATH.SMK", kAllowSkip, 0, 0);
		checkpoint();
		break;
	case kRescue:
		transmit(19);
		after(3000, kAmyRuns);
		break;
	case kAmyRuns:
		startSprite("AMYRUN.SMK", 89, 236, "ENDGAME", kAmyGone);
		after(20000, kFinish);
		break;
	case kAmyGone:
		after(2000, kFinish);
		break;
	case kFinish:
		_sound.music("");
		post(kCredits);
		break;
	default:
		break;
	}
	_dirty = true;
}

} // End of namespace CongoMac
} // End of namespace SlickRock
