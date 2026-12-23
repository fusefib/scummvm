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

#include "common/endian.h"

namespace SlickRock {
namespace CongoMac {

void Game::loadMines() {
	const int room = _state.place.room;
	if (room == 47 && _state.place.dir == kNorth) {
		_gong.expiresAt = 0;
		_state.set(5060, false);
		_state.set(5083, false);
	}
	if (room >= 28 && room <= 30) {
		if (_view == 3101)
			_state.set(5116);
		byte &way = _state.traps[room - 28];
		if (!way)
			way = 1 + _random.getRandomNumber(2);
		if (_state.place.dir == kSouth) {
			_choicesLeft = 0;
			_clue = -1;
			after(200, kShowChoice);
		}
	}
	if (room >= 35 && room <= 40)
		_sound.music("MDOCK.MID");
	else if (room >= 45 && room <= 46)
		_sound.music("MGEODE.MID");
	else if (room == 44)
		_sound.music("MPUZZLE.MID");
	else if (_state.has(5060))
		_sound.music("MGONG.MID");
	else
		_sound.music(room < 22 || room == 31 ? "MBASIC.MID" : "MWONDER.MID");

	switch (_view) {
	case 3055:
		_room.show(1, !_state.has(5098));
		break;
	case 3056:
	case 3110:
		_room.show(1, false);
		_room.show(3, true);
		break;
	case 3059:
		_room.show(1, _state.has(5126));
		_room.show(3, !_state.has(5126), _state.has(5124) ? 1 : 0);
		break;
	case 3061:
		_room.show(4, true, _state.has(5126) ? 1 : 0);
		_room.show(5, true, _state.has(5123) ? 1 : 0);
		_room.show(6, true, _state.has(5122) ? 1 : 0);
		break;
	case 3065:
	case 3066:
		_room.show(4, true, _state.has(_view == 3065 ? 5096 : 5095) ? 1 : 0);
		break;
	case 3068:
	case 3072:
		_room.show(6, _state.has(_view == 3068 ? 5120 : 5119));
		break;
	case 3075:
		_room.show(4, _state.has(5069));
		_room.show(3, true, _state.has(5067) ? 1 : 0);
		_room.show(2, !_state.has(5067));
		_room.show(1, _state.has(5067));
		if (_state.has(5056)) {
			after(20000, kGuardReturns);
		} else if (_state.has(5071)) {
			post(kGuardGesture);
		} else {
			if (!_state.has(5070))
				mineSprite(0x50fa, 4);
			after(_random.getRandomNumberRng(20, 30) * 1000, kGuardPace);
		}
		_state.set(5070);
		break;
	case 3076:
		_room.show(4, !_state.has(5077));
		_room.show(3, false);
		_state.set(5059, false);
		if (!_state.has(5077))
			cageAmy();
		break;
	case 3085:
		_room.show(6, _state.has(5075) && !_state.has(5077));
		_room.show(3, true, _state.has(5074) ? 0 : 1);
		_room.show(1, _state.has(5074));
		break;
	case 3086:
		_room.show(1, false);
		_room.show(2, !_state.has(5077));
		_room.show(8, _state.has(5077));
		break;
	case 3090:
		_room.show(3, !_state.has(5079));
		_room.show(4, !_state.has(5079));
		break;
	case 3095:
		_room.show(4, !_state.has(5079));
		break;
	case 3096:
		_room.show(3, !_state.has(5080));
		_room.show(4, !_state.has(5081));
		break;
	case 3097:
		_room.show(4, !_state.has(5077));
		_room.show(1, _state.has(5077));
		break;
	case 3113:
		_room.show(3, _state.has(5099), _state.has(5097) ? 1 : 0);
		break;
	case 3115:
	case 3116:
		_room.show(0, true, _state.has(5083) ? 1 : 0);
		// With the door open only the northern exit is accessible.
		_room.show(1, _view == 3115 ? _state.has(5083) : !_state.has(5083));
		if (_view == 3115)
			_room.show(3, _state.has(5082) && !_state.has(5085));
		break;
	case 3117:
		_room.show(3, true, _state.has(5121) ? 1 : 0);
		break;
	case 3120:
		_room.show(3, !_state.has(5088));
		_room.show(4, !_state.has(5087));
		break;
	case 3122:
		if (_state.has(5089)) {
			_state.set(5089, false);
			_sound.play(10415, Sound::kVoice);
		}
		break;
	case 3124:
		_room.show(1, _state.has(5083));
		_room.show(4, !_state.has(5083));
		break;
	case 3125:
		_room.show(4, _state.has(5055) && !_state.has(5091));
		break;
	case 3126:
		_room.show(0, true, _state.has(5093) ? 1 : 0);
		_room.show(3, !_state.has(5092));
		_room.show(4, _state.has(5092));
		break;
	case 3130:
		_room.show(0, true, _state.has(5093) ? 1 : 0);
		_room.show(1, _state.has(5093));
		_room.show(2, !_state.has(5093));
		_room.show(3, false);
		break;
	case 3135:
		mineMessage(kFire);
		break;
	case 3136:
		// At 38 south the raft is picture 3 and the water is hotspot 4.
		// The other two landings use the opposite numbering.
		_room.show(3, _state.has(5101));
		_room.show(4, !_state.has(5101));
		break;
	case 3143:
		_state.set(5101);
		if (!_state.has(5102)) {
			_state.set(5102);
			_sound.play(_state.slot(kGlasses) >= 0 ? 10164 : 10163);
			if (_state.slot(kGlasses) >= 0)
				changeItem(kGlasses, kBrokenGlasses);
		}
		break;
	case 3137:
		_room.show(4, !_state.has(5100));
		break;
	case 3147:
		_room.show(3, !_state.has(5103));
		_room.show(4, _state.has(5103));
		break;
	case 3151:
		if (!_state.has(5094))
			_sound.play(10166);
		_room.show(0, true, _state.has(5107) ? 1 : 0);
		break;
	case 3154:
		_room.show(3, !_state.has(5105));
		break;
	case 3159:
		_state.set(5050);
		// In 43 north the unlit passage triggers Grey on entry.
		// Solving the grid opens the door only after its movie ends.
		if (!_state.has(5094)) {
			_state.set(5009);
			_sound.play(10211, Sound::kVoice);
			_soundEnd = kGreyDeath;
		} else if (_state.has(5108) && !_state.has(5107)) {
			mineSprite(0x3f0e);
			_state.set(5107);
		}
		_room.show(3, !_state.has(5107));
		_room.show(1, _state.has(5107));
		_room.show(2, _state.has(5107));
		break;
	case 3163:
		setupBalls();
		break;
	case 3167:
		_state.set(5053);
		break;
	case 3171:
		_room.show(1, _state.has(5044));
		if (!_state.has(5109)) {
			_state.set(5109);
			startSprite("M46N2A00.SMK", 182, 86);
		}
		break;
	case 3173:
		if (_state.has(5043)) {
			_state.set(5043, false);
			movie("MINES", "KM46W1.SMK", kAllowSkip, 0, 28, 640, 340);
			_state.give(kDiamond);
			_state.set(5044);
		}
		if (!_state.has(5110)) {
			_state.set(5110);
			_sound.play(10466, Sound::kVoice);
		}
		_room.show(2, !_state.has(5044));
		break;
	}
	_dirty = true;
}

void Game::hallTransition(const byte *dest) {
	// mPickTransition selects the second half by the state of the
	// destination. The two paths past the geyser share the approach.
	const Location &p = _state.place;
	Common::String first((const char *)dest + 6, 14);
	const char *second = nullptr;
	if (p.room == 18 && p.dir == kNorth)
		second = _state.has(5126) ? "KM2018B2.SMK" : "KM2018B1.SMK";
	else if (p.room == 20 && p.dir == kEast)
		second = _state.has(5095) ? "KM1820B2.SMK" : "KM1820B1.SMK";
	else if (p.room == 22 && p.dir == kWest && _state.has(5075))
		first = "KM2422B.SMK";
	else if (p.room == 34 && p.dir == kSouth)
		second = _state.has(5083) ? "KM3534B1.SMK" : "KM3534B2.SMK";
	else if (p.room == 35 && p.dir == kNorth)
		second = _state.has(5093) ? "KM3435B2.SMK" : "KM3435B.SMK";
	else if (p.room == 38 && p.dir == kSouth)
		second = "KM4038B.SMK";
	else if (p.room == 40 && p.dir == kNorth) {
		first = "KM3841A.SMK";
		second = "KM3840B.SMK";
	} else if (p.room == 41 && p.dir == kNorth)
		second = _state.has(5107) ? "KM3841B2.SMK" : "KM3841B1.SMK";
	else if (p.room == 43 && p.dir == kNorth && _state.has(5107))
		first = "KM4143B.SMK";

	if (first.c_str()[0] && !first.hasPrefix("KMXXXX"))
		movie("MINES", first.c_str(), kPlayThrough, 0, 28, 640, 340);
	if (second)
		movie("MINES", second, kPlayThrough, 0, 28, 640, 340);
}

// Great Hall sprite records are a filename and a signed origin.
void Game::mineSprite(int offset, int index, Message end) {
	const byte *record = _res.data(offset + index * 20);
	const Common::String name((const char *)record, 12);
	const int x = READ_BE_INT16(record + 16);
	const int y = READ_BE_INT16(record + 18);
	if (end == kNone)
		movie("SMKSPRIT", name.c_str(), kPlayThrough, x, y);
	else
		startSprite(name.c_str(), x, y, "SMKSPRIT", end);
}

void Game::cageAmy() {
	// CODE 6, cM22S. A click during a fidget requests one call at
	// the next break. Only the pack across the cage draws Grey away.
	const bool call = _state.has(5059);
	const int which = _random.getRandomNumber(1);
	_state.set(5059, false);
	_room.show(3, false);
	mineSprite(0x502c, call ? which : which + 2, kAmyRest);
	const bool away = _state.has(5075);
	if (call && (away || _state.has(5069) || _state.slot(kPack) >= 0)) {
		_sound.play(10408 + which * 2 + (away ? 1 : 0), Sound::kVoice);
		_soundEnd = kAmyReply;
		_state.set(5056, away);
		_state.set(5071, !away);
	}
}

void Game::showClue(Message msg) {
	const int room = _state.place.room - 28;
	if (room < 0 || room >= 3 || _state.place.dir != kSouth)
		return;
	// Each room's seven movies are idle, look, good, bad, one,
	// two and three. Amy signs the number before judging it.
	const int base = 0x5760 + room * 140;
	if (msg == kNextChoice) {
		_room.show(2, true);
		_dirty = true;
		after(300, kShowChoice);
		return;
	}
	_room.show(2, false);
	if (msg == kRateChoice) {
		mineSprite(base, _state.traps[room] == _clue + 1 ? 2 : 3, kNextChoice);
	} else if (_clue < 0 || _random.getRandomNumber(3) == 3) {
		// cMTrapClue starts with a fidget and can repeat it between signs.
		_clue = 0;
		mineSprite(base, _random.getRandomNumber(1), kNextChoice);
	} else {
		_clue = nextChoice();
		mineSprite(base, 4 + _clue, kRateChoice);
	}
}

void Game::tunnel(int tube) {
	// Tube 5 follows the three mine switches. Tube 6 always uses
	// the right tunnel, which has a second nonfatal exit.
	int target = 50;
	if (tube == 5) {
		if (!_state.has(5095))
			target = 31;
		else if (_state.has(5096))
			target = 17;
		else if (_state.has(5097) && !_state.has(5055))
			target = 33;
		else
			target = 34;
	}
	const Common::String name = target == 50 ? "MTR" : Common::String::format("MTL%d", target);
	_sound.music("TUNNEL.MID");
	movie("BRANCH", "M47GOG.SMK", kPlayThrough);
	if (!_state.has(5111)) {
		_state.set(5111);
		_sound.play(10419, Sound::kVoice);
	}
	const int exit = movie("BRANCH", name + ".SMK", kPlayThrough, 124, 108, 400, 200, 1, (name + ".JMP").c_str());
	if (exit == 0) {
		const int facing = target == 17 || target == 50 ? kWest : target == 31 ? kNorth : kEast;
		go(kHall, target == 50 ? 34 : target, facing);
	} else if (target == 50 && exit == 2) {
		go(kHall, 24, kWest);
	} else {
		die();
	}
}

void Game::mineGate(bool open) {
	if (_view == 3085) {
		_room.show(1, false);
		_room.show(3, true, 0);
		mineSprite(0x4f42, open ? 2 : 1);
		_state.set(5074, open);
		_room.show(3, true, open ? 0 : 1);
		_room.show(1, open);
		if (open)
			after(2000, kCloseGate);
		return;
	}
	if (_view == 3056 || _view == 3110) {
		mineSprite(_view == 3056 ? 0x54f0 : 0x4936, open ? 0 : 1);
		_room.show(1, open);
		_room.show(3, !open);
		if (open)
			after(5000, kCloseGate);
		return;
	}
	if (_view == 3117) {
		mineSprite(0x489c, open ? 1 : 0);
		_state.set(5121, open);
		_room.show(3, true, open ? 1 : 0);
		if (open)
			after(4000, kCloseGate);
		else
			_deadline = 0;
		return;
	}
	const bool first = _view == 3068;
	const int flag = first ? 5120 : 5119;
	if (_state.has(flag) == open)
		return;
	_state.set(flag, open);
	mineSprite(first ? 0x52c0 : 0x5220, open ? 1 : 0);
	_room.show(6, open);
	if (open)
		after(first ? 5000 : 4000, kCloseGate);
	else
		_deadline = 0;
}

void Game::guardAttack() {
	if (_view == 3085) {
		mineSprite(0x4f42);
		_room.show(5, true, 1);
		mineSprite(0x4f42, 3);
		_room.show(4, true, 1);
		mineSprite(0x4f42, 5);
	} else {
		if (!_state.has(5071))
			mineSprite(0x50fa, 5);
		mineSprite(0x50fa, 8);
	}
	die();
}

void Game::tickGong() {
	switch (_gong.check(now(), _state.place, _state.has(5083))) {
	case Gong::kWaiting:
		return;
	case Gong::kGone:
		_state.set(5060, false);
		if (_state.place.room < 34 || _state.place.room == 47)
			_state.set(5083, false);
		if (_view == 3116)
			loadMines();
		return;
	case Gong::kDoor:
		_state.set(5084);
		after(300, kGreyArrives);
		break;
	case Gong::kAtGong:
		after(200, kGreyCharge);
		break;
	case Gong::kAmbush:
		_deadline = 0;
		_sound.play(10154);
		_sound.play(10213, Sound::kVoice);
		_soundEnd = kGreySwipe;
		break;
	}
	_state.set(5008);
	_state.set(5009);
}

void Game::tickClacker() {
	if ((int32)(now() - _clacker) < 0)
		return;
	_clacker = now() + 3000;
	const bool up = !_state.has(5124);
	_state.set(5124, up);
	if (_state.place.room == 18) {
		_sound.play(up ? 10130 : 10131);
		if (_view == 3059) {
			_room.show(3, true, up ? 1 : 0);
			_dirty = true;
		}
	}
}

void Game::mineSwitch(int id) {
	if (_view == 3061) {
		if (_state.has(5126) || _held)
			return;
		if (id == 7) {
			mineSprite(0x5360, _state.has(5122) ? 1 : 0);
			_state.set(5122, !_state.has(5122));
		} else if (id == 8 && _state.has(5122)) {
			mineSprite(0x5388, _state.has(5123) ? 1 : 0);
			_state.set(5123, !_state.has(5123));
			_state.set(5124, false);
			_clacker = now() + 500;
		} else if (id == 9 && !_state.has(5122)) {
			const bool engage = _state.has(5124);
			mineSprite(0x53b0, engage ? 0 : 1);
			_state.set(5126, engage);
			if (engage)
				_state.set(5123, false);
		} else {
			_sound.play(_state.has(5066) ? 10406 : 10407, Sound::kVoice);
			_state.set(5066);
		}
	} else if (_view == 3113 && !_state.has(5099)) {
		if (_held == kFemur) {
			_state.remove(kFemur);
			_state.set(5099);
		}
	} else if (!_held) {
		const int flag = _view == 3065 ? 5096 : _view == 3066 ? 5095 : 5097;
		const int switchIndex = (flag - 5095) * 2 + (_state.has(flag) ? 1 : 0);
		mineSprite(0x5ab6, switchIndex);
		mineSprite(0x5b2e, switchIndex);
		_state.set(flag, !_state.has(flag));
	}
}

void Game::mineTrap(int id) {
	const int room = _state.place.room;
	const int choice = id - 1;
	if (choice == _state.traps[room - 28]) {
		movie("MINES", Common::String::format("KM%d%d.SMK", room, room == 30 ? 27 : room + 1), kPlayThrough);
		go(kHall, room == 30 ? 27 : room + 1, kWest);
	} else {
		movie("MINES", Common::String::format("KM%dD%d.SMK", room, choice), kPlayThrough);
		movie("MINES", "PDEATH.SMK", kPlayThrough, 0, 12, 640, 344);
		_state.traps[room - 28] = 0;
		die();
	}
}

bool Game::mines(int id) {
	if (_state.has(5084)) {
		if (id == 2 && !_held)
			_state.set(5086);
		return true;
	}
	if (_view == 3075 && _state.has(5067) && id < -1) {
		guardAttack();
		return true;
	}
	if (id < -1)
		return false;
	const int room = _state.place.room;
	if (room >= 28 && room <= 30 && _state.place.dir == kWest && id >= 2 && id <= 4) {
		mineTrap(id);
		return true;
	}
	switch (_view) {
	case 3055:
		if (id == 1 && pickUp(kFemur))
			_state.set(5098);
		break;
	case 3056:
	case 3110:
		if (id == (_view == 3056 ? 2 : 3) && !_held) {
			mineGate(true);
			return true;
		}
		return id != 1;
	case 3059:
		return !_state.has(5126);
	case 3061:
	case 3065:
	case 3066:
	case 3113:
		if (id >= 4)
			mineSwitch(id);
		break;
	case 3068:
	case 3072: {
		const int flag = _view == 3068 ? 5120 : 5119;
		if (id == 1)
			return !_state.has(flag);
		if (_held == kGreyHand && id == (_view == 3068 ? 4 : 5))
			mineGate(!_state.has(flag));
		break;
	}
	case 3075:
	case 3085: {
		const bool gate = _view == 3075;
		const int hung = gate ? 5069 : 5075;
		if (id == 1)
			return false;
		if (id == (gate ? 4 : 6) && _state.has(hung) && pickUp(kPack)) {
			_state.set(hung, false);
		} else if (_held == kPack && id == (gate ? 3 : 5)) {
			_state.remove(kPack);
			_state.set(hung);
			if (gate && !_state.has(5071))
				after(3000, kGuardReturns);
		} else if (!_held && gate && id == 3 && !_state.has(5067)) {
			_room.show(3, false);
			mineSprite(0x50fa);
			_room.show(3, true, 1);
			_room.show(2, false);
			mineSprite(0x50fa, 2);
			if (!_state.has(5056)) {
				guardAttack();
				return true;
			}
			_state.set(5067);
			_room.show(1, true);
		} else if (!_held && !gate && !_state.has(5074)) {
			if (id == 2)
				mineGate(true);
			else if (id == 5 && !_state.has(5075)) {
				guardAttack();
				return true;
			}
		}
		_room.show(gate ? 4 : 6, _state.has(hung) && (gate || !_state.has(5077)));
		return true;
	}
	case 3076:
		if ((id == 3 || id == 4) && !_held && !_state.has(5077)) {
			_state.set(5059);
			if (!_sprite.isVideoLoaded()) {
				_deadline = 0;
				cageAmy();
			}
		}
		return true;
	case 3086:
		if (_held)
			return true;
		if (id == 2 || id == 3) {
			const bool zoom = id == 2;
			_room.show(4, zoom);
			_room.show(3, zoom);
			_room.show(5, zoom && !_state.has(5076));
			_room.show(6, zoom && !_state.has(5079));
			_dirty = true;
			return true;
		} else if (id == 5 && pickUp(kPack)) {
			_state.set(5076);
			_room.show(5, false);
			_sound.play(10412, Sound::kVoice);
		} else if (id == 6) {
			_sound.play(10413, Sound::kVoice);
		} else if (id == 8 && _state.has(5077)) {
			forward();
			return true;
		}
		break;
	case 3095:
		if (id == 4 && pickUp(kRaft))
			_state.set(5079);
		break;
	case 3096:
		if ((id == 3 || id == 4) && pickUp(id == 3 ? kGlasses : kLighter))
			_state.set(id == 3 ? 5080 : 5081);
		break;
	case 3097:
		if (id == 3)
			_state.set(5077);
		else if (id == 1)
			return false;
		break;
	case 3115:
		if (id == 2 && !_held) {
			const bool close = _state.has(5083);
			movie("MINES", close ? "KM32CL.SMK" : "KM32OP.SMK", kPlayThrough, 0, 10, 640, 344);
			_state.set(5083, !close);
		} else if (id == 3 && pickUp(kGreyHand)) {
			_state.set(5082, false);
			_state.set(5085);
			_sound.play(10465, Sound::kVoice);
		} else if (id == 1)
			return !_state.has(5083);
		break;
	case 3117:
		if (id == 2 && !_held)
			mineGate(!_state.has(5121));
		break;
	case 3120:
		if ((id == 3 || id == 4) && pickUp(id == 3 ? kLaser : kCharge))
			_state.set(id == 3 ? 5088 : 5087);
		break;
	case 3121:
		if (id == 2 && _held == kCharge) {
			_state.remove(kCharge);
			_state.set(5055);
			mineSprite(0x4684);
			mineSprite(0x4684, 1);
			_room.show(3, true);
			movie("MINES", "KM33TRM.SMK", kPlayThrough);
			transmit(13);
			_state.set(5089);
			movie("MINES", "KM3334.SMK", kPlayThrough, 0, 12, 640, 344);
			go(kHall, 34, kEast);
		}
		break;
	case 3122:
		if (id == 3 && !_held) {
			if (!_state.has(5082) && !_state.has(5085)) {
				_gong.ring(now());
				_state.set(5060);
			}
			_sound.play(10155);
			mineSprite(0x4b68);
		}
		break;
	case 3124:
		if (id == 2 && !_held) {
			_room.show(4, false);
			const bool close = _state.has(5083);
			mineSprite(0x4ab4, close ? 1 : 0);
			_state.set(5083, !close);
		} else if (id == 1)
			return !_state.has(5083);
		break;
	case 3125:
		if (id == 4 && pickUp(kKey))
			_state.set(5091);
		break;
	case 3126:
		if (id == 3 && _held == kRaft) {
			_state.set(5092);
			_state.remove(kRaft);
			_sound.play(10241);
		} else if (id == 4 && !_held && _state.has(5092)) {
			go(kHall, 36, kNorth);
		}
		break;
	case 3128:
	case 3134:
	case 3148: {
		// The raft stays in the water until Jack leaves the landing on foot.
		const int flag = _view == 3128 ? 5092 : _view == 3134 ? 5101 : 5103;
		if (id == 1 && _state.has(flag)) {
			_state.set(flag, false);
			_state.give(kRaft);
		}
		return false;
	}
	case 3130:
		if (id == 2 && _held == kKey) {
			_state.remove(kKey);
			_state.set(5009);
			_room.show(3, true);
			_sound.play(10156);
			_soundEnd = kDockKey;
			return true;
		} else if (id == 1 && _state.has(5093)) {
			return false;
		}
		break;
	case 3132:
		if (id == 1 && !_held)
			_state.set(5092);
		return false;
	case 3135:
		if (id == 3 && _held == kLighter)
			_state.set(5094);
		return true;
	case 3136:
	case 3147: {
		const bool south = _view == 3136;
		const int flag = south ? 5101 : 5103;
		if (id == (south ? 4 : 3) && _held == kRaft) {
			_state.remove(kRaft);
			_state.set(flag);
		} else if (id == (south ? 3 : 4) && !_held && _state.has(flag)) {
			go(kHall, south ? 39 : 42, south ? kSouth : kNorth);
		}
		break;
	}
	case 3137:
		if (id == 4 && _held == kStalagmite) {
			changeItem(kStalagmite, kStone);
			_state.set(5100);
			movie("MINES", "KM38W200.SMK", kPlayThrough, 256, 115);
		}
		break;
	case 3145:
		if (!_held && (id == 4 || id == 5) && !_sprite.isVideoLoaded()) {
			const bool first = id == 5;
			_room.show(first ? 3 : 4, false);
			startSprite(first ? "M38N2000.SMK" : "M39W2100.SMK", first ? -11 : 37,
				first ? 38 : 48, "SMKSPRIT", kBats);
		}
		break;
	case 3154:
		if (id == 2 && !_held && !_state.has(5105)) {
			if (_state.has(5106)) {
				if (pickUp(kStalagmite))
					_state.set(5105);
			} else {
				_state.set(5106);
				_sound.play(10158);
			}
		}
		break;
	case 3159:
		if (id == 3 && _held == kGreyHand)
			go(kHall, 44, kNorth);
		else if (id == 1 && _state.has(5107))
			return false;
		break;
	case 3166:
	case 3169:
		if (id == 20) {
			_state.set(5052);
			_sound.play(10468, Sound::kVoice);
		}
		return true;
	case 3171:
		return !_state.has(5044);
	case 3173:
		if (id == 2 && !_state.has(5044)) {
			_state.set(5052);
			_sound.play(10467, Sound::kVoice);
		}
		return true;
	case 3175:
		if (id == 5 || id == 6)
			tunnel(id);
		else
			return false;
		break;
	default:
		return false;
	}
	if (!_pending)
		loadMines();
	return true;
}

void Game::mineMessage(Message msg) {
	switch (msg) {
	case kDockKey:
		mineSprite(0x450e);
		_room.show(0, true, 1);
		_room.show(2, false);
		_room.show(3, false);
		_sound.play(10440, Sound::kVoice);
		_soundEnd = kDockOpen;
		_dirty = true;
		break;
	case kDockOpen:
		_state.set(5093);
		_state.set(5009, false);
		_room.show(1, true);
		break;
	case kFire: {
		// The lamp and its hotspot share an ID. Switch the backdrop
		// and palette at the end of the current flame clip.
		const bool lit = _state.has(5094);
		Item *back = _room.find(3, Item::kPicture);
		if (back)
			back->show(lit);
		if (lit && _palette != 3135)
			palette(3135);
		mineSprite(0x4474, lit ? 1 : 0, kFire);
		break;
	}
	case kBats:
		_room.show(3, true);
		_room.show(4, true);
		_dirty = true;
		break;
	case kCloseGate:
		mineGate(false);
		break;
	case kGuardReturns:
		_state.set(5056, false);
		_state.set(5071);
		mineSprite(0x50fa, 5);
		if (_state.has(5067))
			guardAttack();
		else
			post(kGuardPoised);
		break;
	case kGuardPace:
		mineSprite(0x50fa, 4);
		after(_random.getRandomNumberRng(20, 30) * 1000, kGuardPace);
		break;
	case kGuardPoised:
	case kGuardRest:
		_room.show(6, true);
		_dirty = true;
		after(3000, msg == kGuardRest && _random.getRandomNumber(9) <= 3 ? kGuardRoar : kGuardGesture);
		break;
	case kGuardGesture:
	case kGuardRoar:
		_room.show(6, false);
		if (msg == kGuardRoar)
			mineSprite(0x50fa, 7, kGuardPoised);
		else
			mineSprite(0x50fa, 6, kGuardRest);
		break;
	case kAmyRest:
		_room.show(3, true);
		_dirty = true;
		after(400, kAmyIdle);
		break;
	case kAmyIdle:
		cageAmy();
		break;
	case kAmyReply:
		_sound.play(_state.has(5075) ? 10048 : 10050, Sound::kVoice);
		break;
	case kShowChoice:
	case kRateChoice:
	case kNextChoice:
		showClue(msg);
		break;
	case kGreyArrives:
		mineSprite(0x4cb2, 0, kGreyAtDoor);
		break;
	case kGreyAtDoor:
		_room.show(4, true);
		_dirty = true;
		after(1700, kGreyLeaves);
		break;
	case kGreyLeaves:
		_room.show(4, false);
		if (_state.has(5086)) {
			movie("MINES", "KM32N2CT.SMK", kPlayThrough, 0, 10, 640, 344);
			_state.set(5082);
			_state.set(5083, false);
			_state.set(5084, false);
			_state.set(5086, false);
			_state.set(5060, false);
			_state.set(5008, false);
			_state.set(5009, false);
			_sound.play(10443, Sound::kVoice);
			loadMines();
		} else {
			mineSprite(0x4cb2, 1);
			post(kGreyDeath);
		}
		break;
	case kGreyCharge:
		mineSprite(0x4b68, 1);
		_room.show(4, false);
		after(1000, kGreyDeath);
		break;
	case kGreySwipe:
		after(300, kGreyDeath);
		break;
	case kGreyDeath:
		if (_view == 3159)
			mineSprite(0x3f0e, 1);
		else if (_view == 3122)
			mineSprite(0x4b68, 2);
		else if (_view != 3115)
			mineSprite(0x6b6c);
		die();
		break;
	case kBallStopped:
		ballStopped();
		break;
	default:
		break;
	}
}

} // End of namespace CongoMac
} // End of namespace SlickRock
