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

// ROOM1 bridge entry, stars and oxygen bottle rack.

namespace Earthrise {

enum { kBridgeStars = 20, kBridgeComputerFrames = 4 };

bool Route::prepareBridge(uint16 from) {
	for (uint i = 0; i < kBridgeStars; ++i) {
		_stars[i].x = 7 + turboRandom(_state.randomSeed, 15);
		_stars[i].y = 66 + turboRandom(_state.randomSeed, 43);
	}
	_starCounter = 1;
	_starFlip = false;
	_images.reserve(20);
	if (!loadHeldImages("R1CP", kBridgePanelFrames, 24, 51, 1, true) || !loadHeldImages("R1D", kBridgeDoorFrames, 20, 72, 1, true) ||
			!loadHeldImages("R1COM", kBridgeComputerFrames, 20, 10, 1, true) || !loadHeldImages("R1STAR", 1, 2, 1, 1, true) ||
			!loadHeldImages("R1STAR2", 1, 2, 1, 1, true))
		return false;
	setDepthBands(0, 128);
	_state.bottom = 132;
	_state.right = 129;
	if (from == 5) {
		_state.character.setPosition(80, 131);
	} else if (from == 2) {
		_state.character.setPosition(128, 91);
	}
	return true;
}

bool Route::drawBridgeEntry(byte code) {
	IconData icon;
	const char *archive = roomResourceArchive(1);
	if (_state.inventory[kInventoryOxygenBottle] && (!_resources.loadIcon(archive, "R1NOBOTL", icon) ||
			!draw(_room.pixels, icon, 102, 79)))
		return false;
	if (_state.flags[kFlagMultiuse41] && (!_resources.loadIcon(archive, _state.flags[kFlagHelmetWorn] ? "R1DOWNH" : "R1DOWN", icon) ||
			!draw(_room.pixels, icon, 24, 104)))
		return false;
	return code == kDoorApproachCode || drawHeld(_room.pixels, "R1D7", 119, 60);
}

bool Route::updateBridge() {
	advancePanel(5, kBridgeComputerFrames);
	if (++_starCounter > (_state.flags[kFlagReturnToEarthActive] ? 2 : 10)) {
		_starCounter = 1;
		_starFlip = !_starFlip;
		if (_starFlip) {
			for (uint i = 0; i < kBridgeStars; ++i) {
				if (++_stars[i].x > 25) {
					_stars[i].x = 7;
					_stars[i].y = 66 + turboRandom(_state.randomSeed, 43);
				}
			}
		}
	}

	const uint computerBank = kBridgePanelFrames + kBridgeDoorFrames;
	const IconData &star = _images[computerBank + kBridgeComputerFrames + (_starFlip ? 0 : 1)].icon;
	return draw(_work, _images[computerBank + _state.panelFrame - 1].icon, 49, 79) &&
			drawStars(kBridgeStars, star, true);
}

void Route::publishBridge() {
	copy(_work, _live, 49, 79, 10, 10);
	publishStars(kBridgeStars);
}

bool Route::bridgeCommand(ParsedCommand &parsed) {
	const CharacterState &actor = _state.character;
	if (parsed.matches("LOOK RACK")) {
		if (ABS((int)actor.x - 98) >= 10 || ABS((int)actor.y - 84) >= 10)
			return _host.readRoomPassage(farText(), 1);
		const GameTextId rack[] = {
			kTextRoom1LookRackPrefix,
			_state.inventory[kInventoryOxygenBottle] ? kTextRoom1LookRackEmpty : kTextRoom1LookRackBottle
		};
		return _host.readRoomLines(rack, ARRAYSIZE(rack));
	}
	const bool putBack = parsed.matches("PUT BOTTLE RACK") ||
			parsed.matches("PUT BOTTLE BACK") ||
			parsed.matches("RETURN BOTTLE");
	if (!putBack && !parsed.matches("TAKE BOTTLE")) {
		if (!_state.inventory[kInventoryOxygenBottle] && parsed.matches("LOOK BOTTLE"))
			return _host.readRoomPassage(kTextRoom1LookBottle, 1);
		return bridgeConsoleCommand(parsed);
	}
	if (putBack && !_state.inventory[kInventoryOxygenBottle])
		return _host.readRoomPassage(kTextRoom1ReturnBottleMissing, 1);
	if (!putBack && _state.inventory[kInventoryOxygenBottle])
		return _host.readRoomPassage(kTextRoom1TakeBottleOwned, 1);
	if (ABS((int)actor.x - 99) >= 5 || ABS((int)actor.y - 80) >= 5)
		return _host.readRoomPassage(farText(), 1);
	if (putBack && _state.flags[kFlagHelmetWorn])
		return _host.readRoomPassage(kTextRoom1ReturnBottleHelmetFirst, 3);
	if (!putBack && _state.flags[kFlagReturnToEarthActive])
		return _host.readRoomPassage(kTextRoom1TakeBottleBusy, 1);

	// Returning clears inventory before loading the image. Taking it waits
	// until the player acknowledges the text.
	if (putBack)
		_state.inventory[kInventoryOxygenBottle] = false;
	_images.resize(_images.size() + 1);
	if (!_resources.loadIcon(roomResourceArchive(1), putBack ? "R1BOT" : "R1NOBOTL", _images.back().icon))
		return false;
	resetWorkFromRoom();
	_bottle = putBack ? kReturnBottle : kTakeBottle;
	return putBack ? _host.readRoomPassage(kTextRoom1BottleReturn, 1) : _host.readRoomPassage(kTextRoom1BottleTakeFirst, 3);
}

bool Route::dismissRackBottle() {
	const bool take = _bottle == kTakeBottle;
	if (take) {
		_state.inventory[kInventoryOxygenBottle] = true;
		scoreOnce(15, kScoreTakeOxygenBottle);
	}
	const IconData &icon = _images.back().icon;
	const int x = take ? 102 : 101, y = take ? 79 : 78;
	if (!draw(_room.pixels, icon, x, y) || !draw(_work, icon, x, y))
		return false;
	_images.pop_back();
	return true;
}

bool Route::finishRackBottle() {
	const bool take = _bottle == kTakeBottle;
	if (!_state.restored && !moveActor())
		return false;
	copy(_work, _live, take ? 102 : 101, take ? 79 : 78, take ? 2 : 3, take ? 10 : 11);
	if (!take && _state.flags[kFlagMainEngineStarted])
		scoreOnce(5, kScoreReturnOxygenBottle);
	_bottle = kNoBottleAction;
	return true;
}

} // End of namespace Earthrise
