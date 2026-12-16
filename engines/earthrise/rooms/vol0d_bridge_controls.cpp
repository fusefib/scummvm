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
#include "common/util.h"

// ROOM1 bridge couch, console and pod bay door controls.

namespace Earthrise {

namespace {

enum BridgeButton { kOpenBay, kCloseBay, kAutomatedFlight, kReturnToEarth };
const char *const kButtonWords[] = { "OPEN", "CLOSE", "FLIGHT", "RETURN" };

} // End of anonymous namespace

bool Route::useBridgeCouch(bool down) {
	CharacterState &actor = _state.character;
	if (down == _state.flags[kFlagMultiuse41])
		return _host.sayRoomText(down ? kTextRoom1LieAlready : kTextRoom1StandAlready);
	if (down) {
		if (ABS((int)actor.x - 33) >= 10 || ABS((int)actor.y - 97) >= 10)
			return _host.sayRoomText(farText());
		actor.lastLocationX = actor.x;
		actor.lastLocationY = actor.y;
		actor.setPosition(141, 23);
	}
	IconData couch;
	const char *image = down ? (_state.flags[kFlagHelmetWorn] ? "R1DOWNH" : "R1DOWN") : "R1UP";
	if (!_resources.loadIcon(roomResourceArchive(1), image, couch, kImageAction))
		return false;
	resetWorkFromRoom();
	if (down) {
		if (!_host.roomMove() || !draw(_live, couch, 24, 104) || !draw(_work, couch, 24, 104) ||
				!draw(_room.pixels, couch, 24, 104))
			return false;
		_state.flags[kFlagMultiuse41] = true;
		return _host.sayRoomText(kTextRoom1CouchDownFirst, 2, 3);
	}
	if (!draw(_room.pixels, couch, 24, 104) || !draw(_work, couch, 24, 104))
		return false;
	actor.x = _state.previousX = actor.lastLocationX;
	actor.y = _state.previousY = actor.lastLocationY;
	_state.flags[kFlagMultiuse41] = false;
	return draw(_live, couch, 24, 104) && _host.roomMove();
}

bool Route::showBridgePanel() {
	const bool open = _state.flags[kFlagShuttleBayOpen];
	const char *archive = roomResourceArchive(1);
	IconData blink;
	IconData lamp;
	IconData background;
	if (!_resources.loadIcon(archive, "R1CPB", blink) || !_resources.loadIcon(archive, open ? "R1CPO" : "R1CPC", lamp) ||
			!_resources.loadIcon(archive, "R1CP", background))
		return false;
	resetWorkFromRoom();
	if (!draw(_live, background, background.x / 2, background.y) || (!open && !draw(_live, lamp, 75, 74)))
		return false;
	uint tick = 0;
	do {
		if (!_host.roomHold(50))
			return false;
		++tick;
		if (tick % 4 == 0 && !draw(_live, _images[tick / 4 - 1].icon, 93, 101))
			return false;
		if (open && tick % 3 == 2 && !draw(_live, tick % 6 == 2 ? blink : lamp, 75, 74))
			return false;
		tick %= 4 * kBridgePanelFrames;
	} while (_host._movementKeys.empty());
	_host._movementKeys.clear();
	copy(_work, _live, 39, 16, 76, 155);
	_host.present();
	return true;
}

bool Route::pressBridgeButton(uint button) {
	static const GameTextId kButtonMessages[] = {
		kTextRoom1PressOpenSecond, kTextRoom1PressCloseSecond,
		kTextRoom1PressFlightSecond, kTextRoom1PressReturnSecond
	};
	const GameTextId press[] = { kTextRoom1ButtonPrefix, kButtonMessages[button] };
	if (!_host.sayRoomText(press, ARRAYSIZE(press)))
		return false;
	if (button == kOpenBay || button == kCloseBay) {
		const bool open = button == kOpenBay;
		const GameTextId reply = open == _state.flags[kFlagShuttleBayOpen] ? kTextRoom1DoorAlreadySelected : kTextRoom1DoorSelectionChanged;
		if (open && !_state.flags[kFlagShuttleBayOpen] && !scoreAndPublish(7, kScoreOpenShuttleBay))
			return false;
		if (!_host.sayRoomText(reply))
			return false;
		_state.flags[kFlagShuttleBayOpen] = open;
		return true;
	}
	if (button == kAutomatedFlight)
		return _host.sayRoomText(kTextRoom1FlightFollowUpFirst, 4);
	if (_state.flags[kFlagShuttleBayOpen]) {
		const GameTextId reply[] = { kTextRoom1ReturnDoorOpenFirst, kTextRoom1ReturnDoorOpenSecond, kTextRoom1FlightRefusalFinal };
		return _host.sayRoomText(reply, ARRAYSIZE(reply));
	}
	if (_state.flags[kFlagMainEngineStarted]) {
		if (!_host.sayRoomText(kTextRoom1ReturnSuccessFirst, 4))
			return false;
		scoreOnce(7, kScoreInitiateReturnToEarth);
		_state.flags[kFlagReturnToEarthActive] = true;
		return true;
	}
	return _host.sayRoomText(kTextRoom1ReturnFailureStoryFirst, 15) &&
			_host.sayRoomText(kTextRoom1ReturnFailureWarningFirst, 2) &&
			_host.sayRoomText(kTextRoom1ReturnFailureFinal, 1, 0, true) && _host.roomMove() && _host.postGameMenu();
}

bool Route::bridgeConsoleCommand(ParsedCommand &parsed) {
	if (parsed.matches("LAY DOWN") || parsed.matches("LAY COUCH"))
		return useBridgeCouch(true);
	if (parsed.matches("STAND") || parsed.matches("GET UP"))
		return useBridgeCouch(false);

	if (parsed.matches("PANEL") && !parsed.matches("COMMUNICATIONS") &&
			!parsed.matches("CONTROL")) {
		byte selection = 2;
		if (!_state.flags[kFlagMultiuse41]) {
			if (!_host.roomMenu(kTextRoom1PanelMenuFirst, kTextRoom1PanelMenuSecond, 2, 4, 4, selection))
				return false;
			if (!selection)
				return true;
		}
		if (!parsed.addWord(selection == 1 ? "COMMUNICATIONS" : "CONTROL"))
			return false;
	}
	if (parsed.matches("TALK EARTH") || parsed.matches("TALK GUILD") ||
			parsed.matches("RADIO EARTH") || parsed.matches("USE COMMUNICATIONS")) {
		if (ABS((int)_state.character.x - 42) >= 15 || ABS((int)_state.character.y - 75) >= 15)
			return _host.sayRoomText(farText());
		if (_state.flags[kFlagReturnToEarthActive])
			return _host.sayRoomText(kTextRoom1CommunicationsBusyFirst, 5);
		const GameTextId reply[] = {
			kTextRoom1CommunicationsReportFirst, kTextRoom1CommunicationsReportSecond,
			_state.flags[kFlagMainEngineStarted] ? kTextRoom1CommunicationsReady : kTextRoom1CommunicationsUnready
		};
		if (!_host.sayRoomText(reply, ARRAYSIZE(reply)))
			return false;
		scoreOnce(3, kScoreBridgeCommunications);
		return true;
	}
	const bool control = parsed.matches("CONTROL");
	const bool press = parsed.matches("PRESS");
	if (!_state.flags[kFlagMultiuse41] && (control || press))
		return _host.sayRoomText(kTextRoom1PanelUnseatedFirst, 3);
	if (_state.flags[kFlagMultiuse41] && parsed.matches("LOOK BUTTONS")) {
		const GameTextId reply[] = {
			kTextRoom1LookButtonsFirst, kTextRoom1BlankLine, kTextRoom1LookButtonsThird,
			kTextRoom1LookButtonsFourth, kTextRoom1LookButtonsFifth, kTextRoom1LookButtonsSixth,
			kTextRoom1BlankLine, kTextRoom1LookButtonsEighth
		};
		return _host.sayRoomText(reply, ARRAYSIZE(reply));
	}
	if (_state.flags[kFlagMultiuse41] && press) {
		if (_state.flags[kFlagReturnToEarthActive])
			return _host.sayRoomText(kTextRoom1PressBusyFirst, 3);
		for (uint i = 0; i < ARRAYSIZE(kButtonWords); ++i) {
			if (parsed.matches(kButtonWords[i]) ||
					(i == kAutomatedFlight && parsed.matches("F")) ||
					(i == kReturnToEarth && parsed.matches("R")))
				return pressBridgeButton(i);
		}
		if (parsed.matches("BUTTON")) {
			byte selection;
			if (!_host.roomMenu(kTextRoom1ButtonMenuFirst, kTextRoom1ButtonMenuSecond,
					ARRAYSIZE(kButtonWords), 2, 2, selection))
				return false;
			return !selection || pressBridgeButton(selection - 1);
		}
	}
	if (control && parsed.matches("LOOK"))
		return _host.sayRoomText(kTextRoom1ControlPanelFirst, 3, 1) && showBridgePanel();
	if (parsed.matches("LOOK SCREEN")) {
		const GameTextId reply[] = {
			_state.flags[kFlagReturnToEarthActive] ? kTextRoom1ScreenActiveFirst : kTextRoom1ScreenIdle,
			kTextRoom1ScreenActiveSecond
		};
		return _host.sayRoomText(reply, _state.flags[kFlagReturnToEarthActive] ? 2 : 1);
	}
	if (parsed.matches("LOOK STARS"))
		return _host.sayRoomText(kTextRoom1LookStars);
	return commonCommand(parsed);
}

} // End of namespace Earthrise
