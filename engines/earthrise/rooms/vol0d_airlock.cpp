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
#include "common/util.h"

// ROOM2 ship airlock, helmet cabinet and pressure controls.

namespace Earthrise {

namespace {

// Room/routine-specific values of the native special attribute.
enum {
	kAirlockExteriorCode = 7
};

enum {
	kPressureOn, kPressureOff, kAirlockBackground, kStar, kDimStar,
	kOuterDoorBank, kLeftDoorBank = kOuterDoorBank + 8, kRightDoorBank = kLeftDoorBank + 7
};

} // End of anonymous namespace

bool Route::prepareAirlock(uint16 from) {
	_starCounter = 1;
	setDepthBands(0, 126);
	_images.reserve(kRightDoorBank + 7);
	if (!loadHeldImages("R2P147", 1, 40, 17, 1, true) || !loadHeldImages("R2P0", 1, 40, 17, 1, true) ||
			!loadHeldImages("R2ALB", 1, 44, 56, 1, true) || !loadHeldImages("R2STAR", 1, 2, 1, 1, true) ||
			!loadHeldImages("R2STAR2", 1, 2, 1, 1, true) || !loadHeldImages("R2AL", 8, 44, 56, 1, false))
		return false;
	const char *archive = roomResourceArchive(2);
	const char *right = _state.flags[kFlagShuttleBayOpen] ? "R2DRX" : "R2DR";
	_images.resize(kRightDoorBank + 7);
	for (uint i = 0; i < 7; ++i) {
		if (!loadHeldImage(_images[kLeftDoorBank + i], Common::String::format("R2DL%u", i + 1), archive, 16, 74, 1, true) ||
				!loadHeldImage(_images[kRightDoorBank + i], Common::String::format("%s%u", right, i + 1), archive, 16, 71, 1, true))
			return false;
	}
	for (uint i = 0; i < 25; ++i) {
		_stars[i].x = 66 + turboRandom(_state.randomSeed, 33);
		_stars[i].y = 52 + turboRandom(_state.randomSeed, 55);
	}
	_starFlip = false;
	_state.left = 35;
	_state.right = 113;
	if (from == 1 || from == 3)
		_state.character.setPosition(from == 1 ? 36 : 112, 90);
	return true;
}

bool Route::drawAirlockEntry(byte code) {
	if (!draw(_room.pixels, _images[kLeftDoorBank + (code == kFirstDoorCode ? 0 : 6)].icon, 43, 58) ||
			!draw(_room.pixels, _images[kRightDoorBank + (code == kSecondDoorCode ? 0 : 6)].icon, 104, 58))
		return false;
	IconData icon;
	const char *archive = roomResourceArchive(2);
	if (_state.flags[kFlagHelmetCabinetOpen] && (!_resources.loadIcon(archive, _state.inventory[kInventoryHelmet] ? "R2PAN1" : "R2PANH1", icon) ||
			!draw(_room.pixels, icon, 91, 70)))
		return false;
	if (_state.flags[kFlagOuterAirlockOpen] && !draw(_room.pixels, _images[kOuterDoorBank].icon, 67, 52))
		return false;
	return _state.flags[kFlagAirlockPressurized] || (loadRoomAttributes("R2ATRAL") && loadRoomAttributes("R2ATRBL"));
}

void Route::advanceAirlockStars() {
	_starFlip = !_starFlip;
	if (!_starFlip)
		return;
	for (uint i = 0; i < 25; ++i) {
		if (++_stars[i].x > 90) {
			_stars[i].y = 52 + turboRandom(_state.randomSeed, 55);
			_stars[i].x = 64 + turboRandom(_state.randomSeed, 2);
		}
	}
}

bool Route::updateAirlockStars() {
	if (!_state.flags[kFlagOuterAirlockOpen])
		return true;
	if (++_starCounter > 4) {
		_starCounter = 1;
		advanceAirlockStars();
	}
	return drawStars(25, _images[_starFlip ? kStar : kDimStar].icon, true);
}

void Route::publishAirlockStars() {
	if (_state.flags[kFlagOuterAirlockOpen])
		publishStars(25);
}

bool Route::finishAirlockMove() {
	CharacterState &actor = _state.character;
	if ((int16)actor.x > (int16)_state.right)
		actor.room = 3;
	if ((int16)actor.x < (int16)_state.left)
		actor.room = 1;
	if (_state.flags[kFlagOuterAirlockOpen] && _state.specialCode == kAirlockExteriorCode)
		actor.room = 146;
	if (actor.room != 2 || _state.restored)
		return changeRoom();

	const byte code = actorSpecial();
	const bool opening = _doorCode == kSpecialNone;
	const byte edge = opening ? code : _doorCode;
	if ((opening || !code) && (edge == kFirstDoorCode || edge == kSecondDoorCode)) {
		static const Door kAirlockDoors[] = {
			{kLeftDoorBank, 43, 58, 8, 74, kFirstDoorCode, 7}, {kRightDoorBank, 104, 58, 8, 71, kSecondDoorCode, 7}
		};
		return beginDoor(kAirlockDoors[edge - 1], opening);
	}
	_doorCode = code;
	return true;
}

bool Route::runCabinetDoor(bool opening) {
	const char *archive = roomResourceArchive(2);
	const char *bank = _state.inventory[kInventoryHelmet] ? "R2PAN" : "R2PANH";
	for (uint i = 0; i < 7; ++i) {
		const Common::String name = Common::String::format("%s%u", bank, i + 1);
		if (!loadHeldImage(_images[kLeftDoorBank + i], name, archive, 18, 15, 1, true))
			return false;
	}
	if (!playDoorToCompletion(kLeftDoorBank, 7, 91, 70, opening, opening ? kSoundCueOpenCabinet : kSoundCueCloseCabinet))
		return false;
	// The seven cabinet frames borrow the left passage door's slots.
	for (uint i = 0; i < 7; ++i) {
		const Common::String name = Common::String::format("R2DL%u", i + 1);
		if (!loadHeldImage(_images[kLeftDoorBank + i], name, archive, 16, 74, 1, true))
			return false;
	}
	_state.flags[kFlagHelmetCabinetOpen] = opening;
	return true;
}

bool Route::transferHelmet(bool take) {
	IconData image;
	if (!loadValidatedIcon(image, take ? "R2PAN1" : "R2PANH1", roomResourceArchive(2), 18, 15, 1, true))
		return false;
	resetWorkFromRoom(); // Loading ITEMFIG resets work before drawing the cabinet.
	if (!draw(_room.pixels, image, 91, 70) || !draw(_work, image, 91, 70))
		return false;
	if (!take)
		_state.flags[kFlagHelmetWorn] = false;
	if (!_host.roomMove())
		return false;
	copy(_work, _live, 91, 70, 9, 15);
	_state.inventory[kInventoryHelmet] = take;
	if (take)
		scoreOnce(15, kScoreTakeHelmet);
	else if (_state.flags[kFlagMainEngineStarted])
		scoreOnce(5, kScoreReturnHelmet);
	return true;
}

bool Route::runOuterAirlock(bool opening) {
	const IconData &background = _images[kAirlockBackground].icon;
	if (!draw(_room.pixels, background, 67, 52))
		return false;
	if (!publishCue(opening ? kSoundCueOpenLock : kSoundCueCloseLock))
		return false;
	for (int step = 0; step < 7; ++step) {
		advanceAirlockStars();
		const IconData &frame = _images[kOuterDoorBank + (opening ? 6 - step : 1 + step)].icon;
		if (!draw(_work, background, 67, 52) || !drawStars(25, _images[_starFlip ? kStar : kDimStar].icon, false) ||
				!draw(_work, frame, 67, 52))
			return false;
		copy(_work, _live, 67, 52, 23, 57);
		if (!_host.roomHold(30))
			return false;
	}
	if (!opening && !draw(_room.pixels, _images[kOuterDoorBank + 7].icon, 67, 52))
		return false;
	_state.flags[kFlagOuterAirlockOpen] = opening;
	return true;
}

bool Route::setAirlockPressure(bool flood) {
	if (!loadRoomAttributes(flood ? "R2ATRBN" : "R2ATRBL", true) ||
			!loadRoomAttributes(flood ? "R2ATRAN" : "R2ATRAL"))
		return false;
	if (!_host.sayRoomText(flood ? kTextRoom2FloodFirst : kTextRoom2Clear, flood ? 2 : 1))
		return false;
	_state.flags[kFlagAirlockPressurized] = flood;
	return true;
}

bool Route::airlockCommand(const ParsedCommand &parsed) {
	const CharacterState &actor = _state.character;
	const bool nearPanel = ABS((int)actor.x - 55) <= 5 && ABS((int)actor.y - 79) <= 5;
	const bool nearCabinet = ABS((int)actor.x - 91) <= 5 && ABS((int)actor.y - 79) <= 5;
	const bool lookPanel = parsed.matches("LOOK PANEL");
	const bool press = parsed.matches("PRESS");
	if ((lookPanel || press) && !nearPanel)
		return _host.sayRoomText(farText());
	if (lookPanel) {
		IconData panel;
		if (!_resources.loadIcon(roomResourceArchive(2), "R2PANEL", panel))
			return false;
		resetWorkFromRoom();
		if (!draw(_live, panel, 52, 15) ||
				!draw(_live, _images[_state.flags[kFlagAirlockPressurized] ? kPressureOn : kPressureOff].icon, 61, 92))
			return false;
		if (!_host.holdStaticPanel(50))
			return false;
		_host._movementKeys.clear();
		copy(_work, _live, 52, 15, 50, 162);
		return true;
	}

	enum Control { kNoControl, kOpenAirlock, kCloseAirlock, kClear, kFlood, kOpenCabinet, kCloseCabinet };
	Control control = kNoControl;
	if (press) {
		if (parsed.matches("AIRLOCK OPEN")) {
			control = kOpenAirlock;
		} else if (parsed.matches("AIRLOCK CLOSE")) {
			control = kCloseAirlock;
		} else if (parsed.matches("CABINET OPEN")) {
			control = kOpenCabinet;
		} else if (parsed.matches("CABINET CLOSE")) {
			control = kCloseCabinet;
		} else if (parsed.matches("CLEAR") || parsed.matches("C")) {
			control = kClear;
		} else if (parsed.matches("FLOOD") || parsed.matches("F")) {
			control = kFlood;
		} else if (parsed.matches("BUTTON")) {
			byte selected = 0;
			if (!_host.roomMenu(kTextRoom2MenuFirst, kTextRoom2MenuSecond, 6, 4, 4, selected))
				return false;
			if (!selected)
				return true;
			control = (Control)selected;
		}
	}
	if (control == kOpenCabinet || control == kCloseCabinet) {
		const bool opening = control == kOpenCabinet;
		if (_state.flags[kFlagHelmetCabinetOpen] != opening)
			return runCabinetDoor(opening);
	} else if (control == kOpenAirlock) {
		if (!_state.flags[kFlagOuterAirlockOpen]) {
			if (_state.flags[kFlagAirlockPressurized])
				return _host.sayRoomText(kTextRoom2OpenPressurizedFirst, 2);
			if (_state.flags[kFlagReturnToEarthActive])
				return _host.sayRoomText(kTextRoom2OpenInTransitFirst, 3);
			return runOuterAirlock(true);
		}
	} else if (control == kCloseAirlock) {
		if (_state.flags[kFlagOuterAirlockOpen])
			return runOuterAirlock(false);
	} else if (control == kClear || control == kFlood) {
		const bool flood = control == kFlood;
		if (_state.flags[kFlagAirlockPressurized] != flood) {
			if (flood && _state.flags[kFlagOuterAirlockOpen])
				return _host.sayRoomText(kTextRoom2FloodBlockedFirst, 2);
			return setAirlockPressure(flood);
		}
	} else if (parsed.matches("LOOK AIRLOCK")) {
		if (!nearCabinet)
			return _host.sayRoomText(farText());
		const GameTextId door[] = {
			kTextRoom2LookAirlockPrefix,
			_state.flags[kFlagOuterAirlockOpen] ? kTextRoom2LookAirlockOpenSecond : kTextRoom2LookAirlockClosedSecond
		};
		return _host.sayRoomText(door, ARRAYSIZE(door));
	} else if (parsed.matches("LOOK CABINET")) {
		if (!nearCabinet)
			return _host.sayRoomText(farText());
		if (!_state.flags[kFlagHelmetCabinetOpen])
			return _host.sayRoomText(kTextRoom2LookCabinetClosed);
		return _host.sayRoomText(kTextRoom2LookCabinetEmpty, _state.inventory[kInventoryHelmet] ? 1 : 2);
	} else if (parsed.matches("TAKE HELMET")) {
		if (_state.inventory[kInventoryHelmet])
			return _host.sayRoomText(kTextRoom2HelmetOwned);
		if (!_state.flags[kFlagHelmetCabinetOpen])
			return _host.sayRoomText(kTextRoom2HelmetHidden);
		if (!nearCabinet)
			return _host.sayRoomText(farText());
		if (_state.flags[kFlagReturnToEarthActive])
			return _host.sayRoomText(kTextRoom2HelmetTransit);
		return transferHelmet(true);
	} else if (parsed.matches("PUT HELMET CABINET") || parsed.matches("RETURN HELMET")) {
		if (!_state.inventory[kInventoryHelmet])
			return _host.sayRoomText(kTextRoom2HelmetMissing);
		if (!_state.flags[kFlagHelmetCabinetOpen])
			return _host.sayRoomText(kTextRoom2LookCabinetClosed);
		if (!nearCabinet)
			return _host.sayRoomText(farText());
		return transferHelmet(false);
	} else if (_state.flags[kFlagOuterAirlockOpen] && (parsed.matches("LOOK OUT") ||
			parsed.matches("LOOK STARS") || parsed.matches("LOOK DOOR"))) {
		return _host.sayRoomText(kTextRoom2LookOutsideFirst, 4);
	} else if (_state.flags[kFlagOuterAirlockOpen] && parsed.matches("LOOK SOLUS")) {
		return _host.sayRoomText(kTextRoom2LookSolusFirst, 2);
	} else {
		return commonCommand(parsed);
	}
	return _host.sayRoomText(kTextRoom2Nothing);
}

} // End of namespace Earthrise
