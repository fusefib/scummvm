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

// ROOM39 antenna controls, Phillips screwdriver and live electrical panel.

namespace Earthrise {

bool Route::prepareAntenna(uint16 from) {
	_state.bottom = 144;
	if (_state.flags[kFlagAntennaPowered]) {
		if (!loadHeldImages("R39ANT", 3, 142, 55, 2, true) || !loadHeldImages("R39SP", 4, 22, 14, 2, true) ||
				(_state.flags[kFlagMultiuse42] && !loadHeldImages("R39G", 4, 48, 46, 2, true)))
			return false;
	}
	setDepthBands(0, 144);
	if (from == 38)
		_state.character.setPosition(78, 143);
	_antennaCount = 1;
	_antennaFrame = _antennaSpinner = _antennaGear = 0;
	return true;
}

bool Route::drawAntennaEntry() {
	if (_state.flags[kFlagAntennaPowered] && !draw(_room.pixels, _images[6].icon, 94, 109))
		return false;
	if (!_state.flags[kFlagMultiuse42])
		return _state.flags[kFlagAntennaScrewPresent] || drawRoomIcon("R39OPT1", 36, 123);
	if (!drawRoomIcon("R39AP11", 35, 100))
		return false;
	if (_state.flags[kFlagAntennaPowered])
		return draw(_room.pixels, _images[7].icon, 35, 100);
	return !_state.inventory[kInventoryPhillipsScrewdriver] || drawRoomIcon("R39OPT2", 35, 100);
}

bool Route::updateAntennaWork() {
	if (!_state.flags[kFlagAntennaPowered])
		return true;
	if (_state.moved)
		_antennaSpinner = (_antennaSpinner + 1) % 12;
	if (!draw(_work, _images[3 + _antennaSpinner / 3].icon, 94, 109))
		return false;
	if (!_state.flags[kFlagMultiuse42])
		return true;
	if (_state.moved)
		_antennaGear = (_antennaGear + 1) % 16;
	return draw(_work, _images[7 + _antennaGear / 4].icon, 35, 100);
}

bool Route::moveAntenna() {
	if (!updateLadder())
		return false;
	if (_state.flags[kFlagAntennaPowered] && _state.moved && ++_antennaCount > 160) {
		_antennaCount = 0;
		_antennaFrame = (_antennaFrame + 1) % 4;
		const uint frame = _antennaFrame == 3 ? 1 : _antennaFrame;
		if (!draw(_work, _images[frame].icon, 64, 4))
			return false;
		copy(_work, _live, 64, 4, 71, 55);
	}
	if (_state.character.y > _state.bottom)
		return changeRoom(38);
	return daemon();
}

bool Route::showAntennaStatus() {
	Common::Array<byte> heading;
	IconData panel;
	if (!_host.text(kTextRoom39StatusHeading, heading) || heading.size() != 10 ||
			!_resources.loadIcon(roomResourceArchive(39), "R39PANEL", panel) ||
			!draw(_live, panel, panel.x / 2, panel.y))
		return false;
	if (_state.flags[kFlagAntennaPowered]) {
		do {
			for (uint i = 6; i < heading.size(); ++i)
				heading[i] = '0' + turboRandom(_state.randomSeed, 10);
			for (uint i = 0; i < heading.size(); ++i)
				_host._ui.drawGlyph(_live, heading[i], 13 + i, 8, 6, _resources.colors().keycardBackground);
			if (!_host.roomHold(100))
				return false;
		} while (_host._movementKeys.empty());
	} else if (!_host.holdStaticPanel(10)) {
		return false;
	}
	_host._movementKeys.pop();
	copy(_work, _live, 41, 41, 61, 87);
	return true;
}

bool Route::removeAntennaScrew() {
	IconData patch;
	if (!_resources.loadIcon(roomResourceArchive(39), "R39OPT1", patch))
		return false;
	resetWorkFromRoom();
	if (!sayOverRoomWork(kTextRoom39RemoveScrewFirst, 2) || !draw(_room.pixels, patch, 36, 123))
		return false;
	copy(_room.pixels, _work, 36, 123, 4, 7);
	if (!_host.roomMove())
		return false;
	_state.flags[kFlagAntennaScrewPresent] = false;
	copy(_work, _live, 36, 123, 4, 7);
	return scoreAndPublish(10, kScoreRemoveAntennaScrew);
}

bool Route::openAntennaPanel() {
	const bool blocked = _state.flags[kFlagAntennaScrewPresent];
	if (!sayOverRoomWork(kTextRoom39Attempt))
		return false;
	if (blocked)
		return sayOverRoomWork(kTextRoom39RetainingScrewFailureFirst, 3, 1);
	IconData frames[11];
	if (!loadFrames(roomResourceArchive(39), "R39AP", frames, ARRAYSIZE(frames)))
		return false;
	if (!publishCue(kSoundCueOpenLock))
		return false;
	for (uint i = 0; i < ARRAYSIZE(frames); ++i)
		if (!draw(_live, frames[i], 35, 100) || !_host.roomHold(80))
			return false;
	if (!draw(_room.pixels, frames[10], 35, 100) || !draw(_work, frames[10], 35, 100) ||
			!sayOverRoomWork(kTextRoom39OpenedPanelRevealFirst, 4, 1))
		return false;
	if (!scoreAndPublish(5, kScoreOpenAntennaPanel))
		return false;
	_state.flags[kFlagMultiuse42] = true;
	return loadHeldImages("R39G", 4, 48, 46, 2, true);
}

bool Route::takePhillips() {
	if (!sayOverRoomWork(kTextRoom39TakePhillipsSafeFirst, 2))
		return false;
	IconData patch;
	if (!_resources.loadIcon(roomResourceArchive(39), "R39OPT2", patch))
		return false;
	resetWorkFromRoom();
	if (!draw(_room.pixels, patch, 35, 100) || !draw(_work, patch, 35, 100) || !_host.roomMove())
		return false;
	_state.inventory[kInventoryPhillipsScrewdriver] = true;
	if (!scoreAndPublish(15, kScoreTakePhillipsScrewdriver))
		return false;
	copy(_work, _live, 35, 100, 46, 46);
	return true;
}

bool Route::caughtInAntenna() {
	const int x = _state.character.x, y = _state.character.y;
	Common::Array<IconData> belt;
	belt.resize(7);
	if (!loadFrames(roomResourceArchive(39), "R39POW", belt.data(), belt.size()))
		return false;
	// VOL1C executes each manual do/while at least once, even at its target.
	if (!walkManually(x < 41 ? kDirectionRight : kDirectionLeft, MAX(1, ABS(x - 41))) ||
			!walkManually(kDirectionUp, MAX(1, y - 114)))
		return false;
	const uint movesToGear = (20 - _antennaGear) % 16;
	if (_antennaGear / 4 != 1) {
		for (uint step = 0; step < movesToGear; ++step) {
			if (!waitForStep())
				return false;
		}
	}
	if (!sayOverRoomWork(kTextRoom39PositionedAtToolFirst, 2, 1))
		return false;
	const byte beltFrames[] = {1, 2, 3, 4, 5, 6, 7, 4, 5, 6, 7, 4, 5, 6, 7, 4, 5, 6, 7, 4, 1};
	for (uint i = 0; i < ARRAYSIZE(beltFrames); ++i) {
		if (i == 11 && !sayOverRoomWork(kTextRoom39BeltResistance, 1, 1))
			return false;
		if (!draw(_live, belt[beltFrames[i] - 1], 35, 100) || !_host.roomHold(150))
			return false;
	}
	belt.clear();
	if (!sayOverRoomWork(kTextRoom39InjuryFirst, 4, 1))
		return false;
	_state.character.figureCount = 1;
	if (!walkManually(kDirectionDown, 2))
		return false;
	{
		IconData fly;
		if (!_resources.loadIcon(roomResourceArchive(39), "R39FLY0", fly) || !draw(_live, fly, 40, 38))
			return false;
		Common::Array<IconData> flight;
		flight.resize(14);
		if (!loadFrames(roomResourceArchive(39), "R39FLY", flight.data(), flight.size()))
			return false;
		if (!sayOverRoomWork(kTextRoom39SuitTearFirst, 5, 1))
			return false;
		const byte flightFrames[] = {1, 2, 3, 4, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22};
		for (uint i = 0; i < ARRAYSIZE(flightFrames); ++i) {
			uint frame = flightFrames[i];
			if (frame > flight.size() && !_resources.loadIcon(roomResourceArchive(39), numberedResourceName("R39FLY", frame), fly))
				return false;
			if (!draw(_live, frame <= flight.size() ? flight[frame - 1] : fly, 40, 38) || !_host.roomHold(170))
				return false;
		}
	}
	if (!_host.roomHold(1000))
		return false;
	copyPlane(_live, _work);
	if (!sayOverRoomWork(kTextRoom39TerminalEpilogueFirst, 4))
		return false;
	return publishCue(kSoundCueTaps) && sayOverRoomWork(kTextRoom39FinalSentence, 1, 0, true) && _host.postGameMenu();
}

bool Route::antennaCommand(ParsedCommand &parsed) {
	const bool nearStatus = atPosition(95, 114, 7);
	const bool nearAccess = atPosition(41, 114, 20);
	const bool nearScrew = atPosition(32, 114, 5);
	const bool nearPhillips = atPosition(41, 114, 6);
	if (parsed.matches("DOOR"))
		return sayOverRoomWork(kTextRoom39DoorAliasFirst, 2);
	if (parsed.matches("CONTROL") && !parsed.addWord("STATUS"))
		return false;
	if (parsed.matches("PANEL") && !parsed.matches("STATUS") &&
			!parsed.matches("ACCESS")) {
		byte selected;
		if (!_host.roomMenu(kTextRoom39PanelMenuFirst, kTextRoom39PanelMenuSecond, 2, 5, 5, selected))
			return false;
		if (!selected)
			return true;
		if (!parsed.addWord(selected == 1 ? "STATUS" : "ACCESS"))
			return false;
	}
	if (parsed.matches("LOOK STATUS PANEL"))
		return nearStatus ? showAntennaStatus() : sayOverRoomWork(farText());
	if (parsed.matches("PRESS BUTTON") && !parsed.matches("OPEN")) {
		byte selected;
		if (!_host.roomMenu(kTextRoom39ButtonMenuFirst, kTextRoom39ButtonMenuSecond, 2, 10, 5, selected))
			return false;
		if (!selected)
			return true;
		if (!parsed.addWord(selected == 1 ? "OPEN" : "CLOSE"))
			return false;
	}
	if (parsed.matches("PRESS CLOSE")) {
		if (!nearStatus)
			return sayOverRoomWork(farText());
		return _state.flags[kFlagMultiuse42] ? sayOverRoomWork(kTextRoom39CloseStuckFirst, 3) : sayOverRoomWork(kTextRoom39AlreadyClosed);
	}
	if (parsed.matches("OPEN ACCESS"))
		return nearAccess ? sayOverRoomWork(kTextRoom39OpenAccessDirectlyFirst, 2) : sayOverRoomWork(farText());
	if (parsed.matches("LOOK ACCESS")) {
		if (_state.flags[kFlagMultiuse42])
			return sayOverRoomWork(kTextRoom39AccessOpenFirst, _state.inventory[kInventoryPhillipsScrewdriver] ? 3 : 5);
		if (!nearAccess)
			return sayOverRoomWork(farText());
		const GameTextId ids[] = {kTextRoom39AccessClosed, _state.flags[kFlagAntennaScrewPresent] ? kTextRoom39AccessClosedScrew : kTextRoom39AccessClosedHole};
		return _host.readRoomLines(ids, ARRAYSIZE(ids)) && waitOverRoomWork(0, false);
	}
	if (parsed.matches("LOOK SCREW")) {
		if (!_state.flags[kFlagAntennaScrewPresent])
			return sayOverRoomWork(kTextRoom39ScrewGoneFirst, 2);
		return nearScrew ? sayOverRoomWork(kTextRoom39ScrewPresentFirst, 5) : sayOverRoomWork(farText());
	}
	if (parsed.matches("TAKE SCREW") || parsed.matches("REMOVE SCREW")) {
		if (!_state.inventory[kInventoryRegularScrewdriver])
			return sayOverRoomWork(kTextRoom39RemoveNoRegularFirst, 2);
		if (!_state.flags[kFlagAntennaScrewPresent])
			return sayOverRoomWork(kTextRoom39RemoveGone);
		return nearScrew ? removeAntennaScrew() : sayOverRoomWork(farText());
	}
	if (parsed.matches("PRESS OPEN")) {
		if (!nearStatus)
			return sayOverRoomWork(farText());
		if (_state.flags[kFlagMultiuse42])
			return sayOverRoomWork(kTextRoom39AlreadyOpen);
		return _state.flags[kFlagAntennaPowered] ? openAntennaPanel() : sayOverRoomWork(kTextRoom39OpenNoPowerFirst, 4);
	}
	if (parsed.matches("LOOK PHILLIPS") && _state.flags[kFlagMultiuse42] && !_state.inventory[kInventoryPhillipsScrewdriver])
		return nearPhillips ? sayOverRoomWork(kTextRoom39LookPhillipsFirst, 4) : sayOverRoomWork(farText());
	if (_state.flags[kFlagMultiuse42] && (parsed.matches("LOOK GEAR") ||
			parsed.matches("LOOK BELT"))) {
		if (!nearAccess)
			return sayOverRoomWork(farText());
		if (!_host.readRoomPassage(kTextRoom39LookMechanismFirst, _state.flags[kFlagAntennaPowered] ? 5 : 3))
			return false;
		if (!_state.inventory[kInventoryPhillipsScrewdriver] && !_host.appendRoomPassage(kTextRoom39LookMechanismPhillipsFirst, 2))
			return false;
		return waitOverRoomWork(0, false);
	}
	if (parsed.matches("TAKE REGULAR") && _state.inventory[kInventoryRegularScrewdriver])
		return sayOverRoomWork(kTextRoom39TakeRegularOwned);
	if (parsed.matches("TAKE PHILLIPS") && _state.flags[kFlagMultiuse42]) {
		if (_state.inventory[kInventoryPhillipsScrewdriver])
			return sayOverRoomWork(kTextRoom39TakePhillipsOwned);
		if (!nearPhillips)
			return sayOverRoomWork(farText());
		if (_state.character.y < 114)
			return sayOverRoomWork(kTextRoom39TakePhillipsHigh);
		return _state.flags[kFlagAntennaPowered] ? caughtInAntenna() : takePhillips();
	}
	if (parsed.matches("LOOK ANTENNA") || parsed.matches("LOOK DISH")) {
		const GameTextId ids[] = {kTextRoom39LookAntenna, _state.flags[kFlagAntennaPowered] ? kTextRoom39AntennaPowered : kTextRoom39AntennaUnpowered};
		return _host.readRoomLines(ids, ARRAYSIZE(ids)) && waitOverRoomWork(0, false);
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
