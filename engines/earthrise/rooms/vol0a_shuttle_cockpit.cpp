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

// ROOM3 shuttle cockpit, flight controls and docking on return.

namespace Earthrise {

bool Route::loadFlightDeckBank() {
	const char *archive = roomResourceArchive(3);
	for (uint i = 0; i < kFlightDeckDoorFrames; ++i)
		if (!loadHeldImage(_images[i], numberedResourceName("R3D", i + 1), archive, 18, 70, 1, true))
			return false;
	for (uint i = 0; i < kFlightDeckPanelFrames; ++i)
		if (!loadHeldImage(_images[kFlightDeckDoorFrames + i], numberedResourceName("R3PAN", i + 1),
				archive, 18, 12, 1, true))
			return false;
	return true;
}

bool Route::prepareFlightDeck(uint16 from) {
	_images.reserve(kFlightDeckStarBank + (_state.flags[kFlagShuttleBayOpen] ? 2 : 0));
	_images.resize(kFlightDeckStarBank);
	if (!_state.falling && !loadFlightDeckBank())
		return false;
	if (_state.flags[kFlagShuttleBayOpen]) {
		if (!loadHeldImages("R3STAR", 1, 2, 1, 1, true) || !loadHeldImages("R3STAR2", 1, 2, 1, 1, true))
			return false;
		for (uint i = 0; i < kFlightDeckStars; ++i) {
			_stars[i].x = 22 + turboRandom(_state.randomSeed, 113);
			_stars[i].y = 42 + turboRandom(_state.randomSeed, 14);
		}
		_starFlip = false;
	}
	_starCounter = 1;
	for (uint y = 1; y < kDepthRowCount; ++y)
		_state.depth[y] = y <= 124 ? 10 : y <= 128 ? 8 : y <= 138 ? 5 : y <= 153 ? 3 : 1;
	_state.left = 4;
	if (from == 2)
		_state.character.setPosition(5, 105);
	return true;
}

bool Route::drawFlightDeckEntry(byte code) {
	const char *door = code == kFirstDoorCode ? "R3D1" : "R3D7";
	if (!(_state.falling ? drawRoomIcon(door, 12, 70) : drawHeld(_room.pixels, door, 12, 70)))
		return false;
	if (_state.flags[kFlagShuttleBayOpen] && !drawRoomIcon("R3OPEN", 12, 40))
		return false;
	if (_state.flags[kFlagMultiuse41] && !drawRoomIcon(_state.flags[kFlagHelmetWorn] ? "R3INH" : "R3INNOH", 45, 100))
		return false;
	return !_state.falling || (drawRoomIcon("R3FUEL1", 116, 120) &&
			drawRoomIcon("R3LAD10", 87, 123) && drawRoomIcon("R3PD7", 83, 88));
}

bool Route::updateFlightDeck() {
	advancePanel(5, kFlightDeckPanelFrames);
	if (!draw(_work, _images[kFlightDeckDoorFrames + _state.panelFrame - 1].icon, 40, 94))
		return false;
	if (!_state.flags[kFlagShuttleBayOpen])
		return true;
	if (++_starCounter > 6) {
		_starCounter = 1;
		_starFlip = !_starFlip;
		if (_starFlip) {
			for (uint i = 0; i < kFlightDeckStars; ++i) {
				if (++_stars[i].x > 135) {
					_stars[i].y = 42 + turboRandom(_state.randomSeed, 14);
					_stars[i].x = 19 + turboRandom(_state.randomSeed, 3);
				}
			}
		}
	}
	return drawStars(kFlightDeckStars, _images[kFlightDeckStarBank + (_starFlip ? 0 : 1)].icon, true);
}

void Route::publishFlightDeck() {
	copy(_work, _live, 40, 94, 9, 12);
	if (_state.flags[kFlagShuttleBayOpen])
		publishStars(kFlightDeckStars);
}

bool Route::useShuttleChair(bool sit) {
	CharacterState &actor = _state.character;
	if (sit) {
		if (_state.flags[kFlagMultiuse41])
			return _host.sayRoomText(kTextRoom3AlreadySeated);
		if (!atPosition(52, 94, 2))
			return _host.sayRoomText(kTextRoom3ChairFarFirst, 2);
		actor.lastLocationX = actor.x;
		actor.lastLocationY = actor.y;
		actor.setPosition(149, 74);
	}
	IconData chair;
	const char *name = sit ? (_state.flags[kFlagHelmetWorn] ? "R3INH" : "R3INNOH") : "R3OUT";
	if (!_resources.loadIcon(roomResourceArchive(3), name, chair, kImageAction))
		return false;
	if (sit) {
		if (!_host.roomMove())
			return false;
	} else {
		actor.setPosition(actor.lastLocationX, actor.lastLocationY);
	}
	if (!draw(sit ? _live : _room.pixels, chair, 45, 100) || !draw(_work, chair, 45, 100) ||
			!draw(sit ? _room.pixels : _live, chair, 45, 100))
		return false;
	if (!sit && !_host.roomMove())
		return false;
	_state.flags[kFlagMultiuse41] = sit;
	return true;
}

bool Route::playShuttleFrames(uint first, uint count, bool reverse,
		int xPacked, int y, SoundCueCode cue) {
	if (!publishCue(cue))
		return false;
	for (uint i = 0; i < count; ++i) {
		const uint selector = first + (reverse ? count - 1 - i : i);
		if (!draw(_live, _images[selector].icon, xPacked, y) || !_host.roomHold(100))
			return false;
	}
	return true;
}

bool Route::flyShuttle(bool departing) {
	const uint bank = _images.size();
	if (!departing) {
		if (!loadHeldImages("R3PD", 7, 40, 43, 1, false) ||
				!playShuttleFrames(bank, 7, true, 83, 88, kSoundCueOpenLock) ||
				!draw(_room.pixels, _images[bank].icon, 83, 88) || !draw(_work, _images[bank].icon, 83, 88))
			return false;
		_images.resize(bank);
	}
	if (!loadHeldImages("R3FUEL", 6, 16, 27, 1, false) || !loadHeldImages("R3LAD", 10, 24, 24, 1, false))
		return false;
	if (departing)
		_state.character.direction = kDirectionNone;
	if (!playShuttleFrames(bank, 6, departing, 116, 120, departing ? kSoundCueOpenCabinet : kSoundCueCloseCabinet))
		return false;
	// On docking, FUEL6 remains visible while FUEL1 is restored beneath it.
	if (!departing && (!draw(_room.pixels, _images[bank].icon, 116, 120) || !draw(_work, _images[bank].icon, 116, 120)))
		return false;
	if (!playShuttleFrames(bank + 6, 10, !departing, 87, 123, departing ? kSoundCueCloseNormal : kSoundCueOpenNormal))
		return false;
	if (!departing && (!draw(_room.pixels, _images[bank + 6].icon, 87, 123) || !draw(_work, _images[bank + 6].icon, 87, 123)))
		return false;
	_images.resize(bank);
	if (departing) {
		if (!loadHeldImages("R3PD", 7, 40, 43, 1, false) ||
				!playShuttleFrames(bank, 7, false, 83, 88, kSoundCueCloseLock))
			return false;
		_state.flags[kFlagMultiuse41] = true;
		if (!scoreAndPublish(15, kScoreLaunchShuttle))
			return false;
		_state.character.room = 64;
		return true;
	}
	_state.falling = false;
	_state.flags[kFlagMultiuse41] = true;
	_state.character.setPosition(149, 74);
	_state.character.lastLocationX = 52;
	_state.character.lastLocationY = 94;
	if (!loadFlightDeckBank())
		return false;
	_doorCode = actorSpecial();
	return true;
}

bool Route::shuttleCommand(ParsedCommand &parsed) {
	const CharacterState &actor = _state.character;
	if (parsed.matches("PANEL") && !parsed.matches("STATUS") &&
			!parsed.matches("CONTROL")) {
		byte selected;
		if (!_host.roomMenu(kTextRoom3PanelTitle, kTextRoom3PanelStatusOption, 2, 10, 10, selected))
			return false;
		if (!selected)
			return true;
		if (!parsed.addWord(selected == 1 ? "STATUS" : "CONTROL"))
			return false;
	}
	if (parsed.matches("LOOK CONTROL") &&
			(_state.flags[kFlagMultiuse41] || atPosition(52, 94, 3)))
		return _host.sayRoomText(kTextRoom3ControlFirst, 3);
	if (parsed.matches("LOOK STATUS")) {
		if (ABS((int)actor.x - 37) > 10 || ABS((int)actor.y - 87) > 10)
			return _host.sayRoomText(farText());
		if (_state.flags[kFlagReturnToEarthActive])
			return _host.sayRoomText(kTextRoom3StatusHeading, 4);
		const GameTextId lines[] = {
			kTextRoom3StatusHeading, kTextRoom3StatusFirst, kTextRoom3StatusSecond,
			kTextRoom3StatusDoorPrefix, kTextRoom3StatusTailFirst, kTextRoom3StatusTailSecond
		};
		Common::Array<byte> suffix;
		if (!_host.readRoomLines(lines, ARRAYSIZE(lines)) ||
				!_host.text(_state.flags[kFlagShuttleBayOpen] ? kTextRoom3StatusDoorOpen : kTextRoom3StatusDoorClosed, suffix))
			return false;
		_host._lines[3].push_back(suffix);
		return _host.waitRoomDialog();
	}
	if (parsed.matches("LOOK DOOR") ||
			parsed.matches("LOOK UP") ||
			parsed.matches("LOOK STARS") ||
			parsed.matches("LOOK SKY")) {
		const GameTextId lines[] = {
			_state.flags[kFlagShuttleBayOpen] ? kTextRoom3OverheadOpen : kTextRoom3OverheadClosedFirst,
			kTextRoom3OverheadClosedSecond
		};
		return _host.sayRoomText(lines, _state.flags[kFlagShuttleBayOpen] ? 1 : 2);
	}
	if (parsed.matches("OPEN DOOR") ||
			parsed.matches("CLOSE DOOR"))
		return _host.sayRoomText(kTextRoom3DoorRefusalFirst, 2);
	if (parsed.matches("PRESS") && !_state.flags[kFlagMultiuse41])
		return _host.sayRoomText(kTextRoom3PressStandingFirst, 3);
	if (parsed.matches("LOOK DOWN") && _state.flags[kFlagMultiuse41])
		return _host.sayRoomText(kTextRoom3LookDown);
	if (parsed.matches("PRESS BUTTON") && !parsed.matches("FLIGHT") &&
			!parsed.matches("RETURN")) {
		byte selected;
		if (!_host.roomMenu(kTextRoom3ButtonTitle, kTextRoom3ButtonFlightOption, 2, 10, 10, selected))
			return false;
		if (!selected)
			return true;
		if (!parsed.addWord(selected == 1 ? "FLIGHT" : "RETURN"))
			return false;
	}
	if (parsed.matches("PRESS RETURN"))
		return _host.sayRoomText(kTextRoom3ButtonPressPrefix, 2) &&
				_host.sayRoomText(kTextRoom3ReturnFollowUpFirst, 3);
	if (parsed.matches("PRESS FLIGHT")) {
		const GameTextId first[] = {kTextRoom3ButtonPressPrefix, kTextRoom3FlightFirst};
		if (!_host.sayRoomText(first, ARRAYSIZE(first)))
			return false;
		if (_state.flags[kFlagShuttleBayOpen])
			return flyShuttle(true);
		return _host.sayRoomText(kTextRoom3FlightBlockedFirst, 4);
	}
	if (parsed.matches("SIT") ||
			parsed.matches("GET IN CHAIR") ||
			parsed.matches("DOWN"))
		return useShuttleChair(true);
	if (_state.flags[kFlagMultiuse41] && (parsed.matches("GET UP") ||
			parsed.matches("STAND") ||
			parsed.matches("GET OUT CHAIR")))
		return useShuttleChair(false);
	return commonCommand(parsed);
}

} // End of namespace Earthrise
