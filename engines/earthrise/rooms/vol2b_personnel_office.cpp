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

#include "earthrise/audio_stream.h"
#include "earthrise/earthrise.h"
#include "common/util.h"

// ROOM42 personnel scanner and badge cabinet.

namespace Earthrise {

namespace {

// Room/routine-specific values of the native special attribute.
enum {
	kSecurityDoorApproachCode = 2,
	kSecurityDoorOtherApproachCode = 3
};

enum { kDoor = 0, kSecurityDoor = 6, kSecurityMask = 12, kBadgeCabinet = 18 };

} // End of anonymous namespace

bool Route::preparePersonnelOffice(uint16 from) {
	_state.flags[kFlagStationGateClosed] = false;
	_state.top = 70;
	_state.bottom = 140;
	setDepthBands(0, 122);

	static const struct { const char *name; byte width, height; } kImageBanks[] = {
		{"R42D", 36, 55}, {"R42SD", 42, 5}, {"R42ATR", 42, 5}, {"R42B", 14, 13}
	};
	_images.resize(6 * ARRAYSIZE(kImageBanks));
	for (uint frame = 0; frame < 6; ++frame) {
		for (uint bank = 0; bank < ARRAYSIZE(kImageBanks); ++bank) {
			if (!loadHeldImage(_images[6 * bank + frame], numberedResourceName(kImageBanks[bank].name, frame + 1),
					roomResourceArchive(42), kImageBanks[bank].width, kImageBanks[bank].height, 1, true))
				return false;
		}
	}
	if (from == 41 || from == 43) {
		CharacterState &actor = _state.character;
		actor.setPositionAndDirection(from == 41 ? 75 : 73, from == 41 ? 71 : 139,
				from == 41 ? kDirectionDown : kDirectionUp);
	}
	return true;
}

bool Route::drawPersonnelOfficeEntry(byte code) {
	if (!draw(_room.pixels, _images[kDoor + (code == kFirstDoorCode ? 0 : 5)].icon, 68, 48) ||
			!draw(_room.pixels, _images[kBadgeCabinet + (_state.flags[kFlagBadgeCabinetOpen] ? 5 : 0)].icon, 114, 99))
		return false;
	return (code != kSecurityDoorApproachCode && code != kSecurityDoorOtherApproachCode) ||
			(draw(_room.pixels, _images[kSecurityDoor + 5].icon, 67, 133) &&
			drawAttributes(_images[kSecurityMask + 5].icon, 67, 133));
}

bool Route::movePersonnelOffice() {
	const byte code = actorSpecial();
	if ((_doorCode == kSpecialNone && code == kFirstDoorCode) || (_doorCode == kFirstDoorCode && code == kSpecialNone)) {
		static const Door kPersonnelDoor = {kDoor, 68, 48, 18, 56, kFirstDoorCode, 6};
		return beginDoor(kPersonnelDoor, code == kFirstDoorCode);
	}
	const bool opening = !_doorCode && (code == kSecurityDoorApproachCode || code == kSecurityDoorOtherApproachCode);
	const bool closing = (_doorCode == kSecurityDoorApproachCode || _doorCode == kSecurityDoorOtherApproachCode) && !code;
	if (_state.inventory[kInventoryBadge] && (opening || closing)) {
		if (!publishCue(opening ? kSoundCueOpenNormal : kSoundCueCloseNormal))
			return false;
		for (int step = 0; step < 5; ++step) {
			const int i = opening ? 1 + step : 4 - step;
			const IconData &door = _images[kSecurityDoor + i].icon;
			if (!draw(_room.pixels, door, 67, 133) ||
					!drawAttributes(_images[kSecurityMask + i].icon, 67, 133) || !draw(_work, door, 67, 133))
				return false;
			if (!waitForStep())
				return false;
			copy(_work, _live, 67, 133, 21, 5);
		}
	}
	_doorCode = code;
	return finishPersonnelOfficeMove();
}

bool Route::finishPersonnelOfficeMove() {
	CharacterState &actor = _state.character;
	if (actor.y > _state.bottom)
		actor.room = 43;
	if (actor.y < _state.top)
		actor.room = 41;
	return finishRoomMove();
}

bool Route::operateBadgeCabinet(bool open) {
	if (!publishCue(open ? kSoundCueOpenCabinet : kSoundCueCloseCabinet))
		return false;
	for (int step = 0; step < 5; ++step) {
		const IconData &frame = _images[kBadgeCabinet + (open ? 1 + step : 4 - step)].icon;
		if (open) {
			if (!draw(_live, frame, 114, 99))
				return false;
		} else if (!draw(_room.pixels, frame, 114, 99) || !draw(_work, frame, 114, 99)) {
			return false;
		}
		if (!waitForStep())
			return false;
		if (!open)
			copy(_work, _live, 114, 99, 7, 13);
	}
	if (open && (!draw(_room.pixels, _images[kBadgeCabinet + 5].icon, 114, 99) ||
			!draw(_work, _images[kBadgeCabinet + 5].icon, 114, 99)))
		return false;
	_state.flags[kFlagBadgeCabinetOpen] = open;
	return true;
}

bool Route::personnelOfficeCommand(ParsedCommand &parsed) {
	if (parsed.matches("PUSH") && !parsed.addWord("BUTTON"))
		return false;
	const CharacterState &actor = _state.character;
	const bool farBox = ABS((int)actor.x - 111) > 10 || ABS((int)actor.y - 91) > 10;
	const bool open = _state.flags[kFlagBadgeCabinetOpen];
	if (parsed.matches("LOOK BOX") || parsed.matches("LOOK CABINET")) {
		if (!farBox) {
			const GameTextId lines[] = {
				kTextRoom42LookBoxFirst, kTextRoom42LookBoxSecond, kTextRoom42LookBoxThird,
				open ? kTextRoom42LookBoxOpen : kTextRoom42LookBoxClosed,
				kTextRoom42LookBoxFifth
			};
			return _host.sayRoomText(lines, open ? 5 : 4);
		}
	} else if (parsed.matches("OPEN BOX")) {
		if (!farBox) {
			const GameTextId lines[] = {
				open ? kTextRoom42BoxAlreadyOpen : kTextRoom42BoxOpeningExplanationFirst,
				kTextRoom42OpenBoxSecond, kTextRoom42OpenBoxThird, kTextRoom42OpenBoxFourth
			};
			return _host.sayRoomText(lines, open ? 1 : 4);
		}
	} else {
		if (parsed.matches("BUTTON") && !parsed.matches("CLOSE") &&
				!parsed.matches("PERSONNEL") && !parsed.matches("EQUIPMENT")) {
			static const char *const kConsoleCommands[] = {"CLOSE", "PERSONNEL", "EQUIPMENT"};
			byte selected;
			if (!_host.roomMenu(kTextRoom42ButtonMenuFirst, kTextRoom42ButtonMenuSecond,
					ARRAYSIZE(kConsoleCommands), 3, 3, selected))
				return false;
			if (!selected)
				return true;
			if (!parsed.addWord(kConsoleCommands[selected - 1]))
				return false;
		}
		if (parsed.matches("PUSH CLOSE")) {
			if (!farBox) {
				if (open)
					return operateBadgeCabinet(false);
				return _host.sayRoomText(kTextRoom42AlreadyClosedFirst, 2);
			}
		} else if (parsed.matches("TAKE BADGE")) {
			if (!open)
				return _host.sayRoomText(kTextRoom42BadgeClosedFirst, 4);
			if (!farBox) {
				if (_state.inventory[kInventoryBadge])
					return _host.sayRoomText(kTextRoom42BadgeOwned);
				if (!_host.readRoomPassage(kTextRoom42TakeBadgeFirst, 3))
					return false;
				_state.inventory[kInventoryBadge] = true;
				if (!_host.waitRoomDialog())
					return false;
				scoreOnce(15, kScoreTakeBadge);
				return true;
			}
		} else {
			const bool personnel = parsed.matches("PRESS PERSONNEL");
			if (!personnel && !parsed.matches("PRESS EQUIPMENT"))
				return commonCommand(parsed);
			if (ABS((int)actor.x - 79) <= 4 && ABS((int)actor.y - 88) <= 4) {
				if (actor.y > 88)
					return _host.sayRoomText(kTextRoom42TransportPostureFirst, 3);
				const GameTextId line = personnel ? kTextRoom42PersonnelPrelude : kTextRoom42EquipmentPrelude;
				return _host.sayRoomText(line) && runDecontamination(!personnel);
			}
		}
	}
	return _host.sayRoomText(farText());
}

bool Route::decontaminationTone(uint frequencyHz, uint durationMs, uint nextFrequencyHz, uint nextDurationMs) {
	_host.present();
	if (_host._stream && _state.soundOn)
		_host._stream->sound(frequencyHz, _host.gameTime());
	if (!_host.waitRoomDeadline(_host.gameTime() + durationMs))
		return false;
	if (nextFrequencyHz) {
		if (_host._stream && _state.soundOn)
			_host._stream->sound(nextFrequencyHz, _host.gameTime());
		if (!_host.waitRoomDeadline(_host.gameTime() + nextDurationMs))
			return false;
	}
	if (_host._stream)
		_host._stream->noSound(_host.gameTime());
	return true;
}

bool Route::runDecontamination(bool equipment) {
	const char *archive = roomResourceArchive(42);
	IconData field[5];
	IconData burn[8];
	IconData residue[6];
	IconData background;
	if (!loadFrames(archive, "R42DEC", field, ARRAYSIZE(field)))
		return false;
	if (equipment) {
		if (!loadFrames(archive, "R42FRAZ", burn, ARRAYSIZE(burn)) ||
				!loadFrames(archive, "R42PILE", residue, ARRAYSIZE(residue)))
			return false;
	}
	if (!_resources.loadIcon(archive, "R42BACK1", background))
		return false;

	CharacterState &actor = _state.character;
	if (!walkManually(kDirectionUp, actor.y - 83) ||
			!walkManually(kDirectionLeft, actor.x - 73) ||
			!walkManually(kDirectionDown, 1))
		return false;
	if (!equipment)
		copy(_work, _room.pixels, 68, 28, 23, 97);
	if (!_host.roomHold(500))
		return false;
	for (uint i = 0; i < ARRAYSIZE(field); ++i)
		if (!draw(_work, field[i], 68, 28))
			return false;

	for (int y = 28; y <= 122; y += 2) {
		copy(_work, _live, 68, y, 21, 2);
		if (!(equipment ? decontaminationTone(600, 10, 400, 10) : decontaminationTone(400, 20)))
			return false;
	}
	static const byte kBurnPasses[] = {15, 18, 20, 23, 25, 28, 30, 33};
	uint burnFrame = 0;
	for (int pass = 1; pass <= 50; ++pass) {
		const int delta = ABS(pass - 25);
		for (uint i = 0; i < ARRAYSIZE(field); ++i) {
			if (equipment && !i && burnFrame < ARRAYSIZE(kBurnPasses) && kBurnPasses[burnFrame] == pass) {
				if (!draw(_work, burn[burnFrame++], 73, 81) || !draw(_work, field[i], 68, 28))
					return false;
				copy(_work, _live, 68, 28, 21, 93);
			} else if (!draw(_live, field[i], 68, 28)) {
				return false;
			}
			if (!decontaminationTone(4000 - 100 * delta, 2 * delta))
				return false;
		}
	}

	if (equipment) {
		copy(_room.pixels, _work, 68, 28, 23, 93);
		if (!draw(_work, residue[0], 73, 81))
			return false;
	}
	for (int y = 122; y >= 28; y -= 2) {
		copy(equipment ? _work : _room.pixels, _live, 68, y, 21, 2);
		if (!decontaminationTone(equipment ? 400 : 600, 10, equipment ? 600 : 400, 10))
			return false;
	}
	if (equipment) {
		for (uint i = 0; i < ARRAYSIZE(residue); ++i) {
			if (!draw(_work, background, 68, 28) || !draw(_work, residue[i], 73, 81))
				return false;
			copy(_work, _live, 73, 81, 10, 37);
			if (!_host.roomHold(150))
				return false;
		}
		copyPlane(_live, _work);
		if (!_host.sayRoomText(kTextRoom42EquipmentResultFirst, 4, 3))
			return false;
		if (!_host.readRoomPassage(kTextRoom42EquipmentFinal, 1))
			return false;
		return publishCue(kSoundCueTaps) && _host.waitRoomDialog(3, true) && _host.postGameMenu();
	}
	copy(_room.pixels, _work, 68, 28, 21, 93);
	if (!draw(_room.pixels, background, 68, 28) || !_host.roomHold(500))
		return false;
	if (_state.flags[kFlagHelmetWorn])
		return _host.sayRoomText(kTextRoom42PersonnelHelmetFirst, 3);
	if (!_host.sayRoomText(kTextRoom42PersonnelCompleteFirst, 2))
		return false;
	if (!scoreAndPublish(6, kScorePersonnelDecontamination))
		return false;
	return _state.flags[kFlagBadgeCabinetOpen] || (_host.roomHold(400) && operateBadgeCabinet(true));
}

} // End of namespace Earthrise
