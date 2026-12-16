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
#include "earthrise/audio_stream.h"

// ROOM84 projection motor, panel and removable wire.

namespace Earthrise {

bool Route::prepareMotorRoom(uint16 from) {
	_state.left = 25;
	if (!loadHeldImages("R84PANON", 1, 46, 27, 1, true) || !loadHeldImages("R84PANOF", 1, 46, 27, 1, true))
		return false;
	setDepthBands(1, 137, 150);
	if (!loadHeldImages(_state.flags[kFlagProjectionMotorStopped] ? "R84DOFF" : "R84DON", 9, 24, 54, 1, true) ||
			(!_state.flags[kFlagProjectionMotorStopped] && !loadHeldImages("R84BL", 4, 6, 11, 1, true)))
		return false;
	if (from == 83 || from == 144)
		_state.character.setPosition(25, 99);
	return true;
}

bool Route::drawMotorTile(uint tile, bool publish) {
	IconData icon;
	if (!_resources.loadIcon(roomResourceArchive(84), numberedResourceName("R84MO", tile), icon) ||
			!draw(_room.pixels, icon, icon.x / 2, icon.y))
		return false;
	if (publish) {
		copy(_room.pixels, _work, icon.x / 2, icon.y, icon.width / 2, icon.height);
		copy(_work, _live, icon.x / 2, icon.y, icon.width / 2, icon.height);
	}
	return true;
}

bool Route::drawMotorRoomEntry(byte code) {
	if (code == kFirstDoorCode && !draw(_room.pixels, _images[2].icon, 24, 80))
		return false;
	if (_state.flags[kFlagProjectionMotorStopped]) {
		for (uint tile = 1; tile <= 13; ++tile)
			if (!drawMotorTile(tile, false))
				return false;
		if (!drawRoomIcon("R84NOWR", 47, 132))
			return false;
	}
	return _state.flags[kFlagMotorPanelOpen] || draw(_room.pixels, _images[0].icon, 40, 131);
}

bool Route::moveMotorRoom() {
	const CharacterState &actor = _state.character;
	if (actor.x < _state.left && actor.y >= 97 && actor.y <= 103)
		return changeRoom(_state.flags[kFlagProjectionMotorStopped] ? 144 : 83);
	if (!daemon())
		return false;
	if (decompressing() || _state.restored)
		return true;
	static const Door kMotorDoor = {2, 24, 80, -1, -1, kFirstDoorCode, 9};
	return updateProximityDoor(actorSpecial(), kMotorDoor);
}

bool Route::openMotorPanel() {
	if (!_host.readRoomPassage(kTextRoom84PanelOpenFirst, 4) || !draw(_room.pixels, _images[1].icon, 40, 131))
		return false;
	copy(_room.pixels, _work, 40, 131, 23, 27);
	if (!waitOverRoomWork(0, false) || !_host.roomMove())
		return false;
	copy(_work, _live, 40, 131, 23, 27);
	_state.flags[kFlagMotorPanelOpen] = true;
	scoreOnce(10, kScoreOpenMotorPanel);
	return true;
}

bool Route::cutMotorWire() {
	const char *archive = roomResourceArchive(84);
	IconData barePanel;
	if (!_host.readRoomPassage(kTextRoom84WireCutFirst, 5) ||
			!_resources.loadIcon(archive, "R84NOWR", barePanel) || !waitOverRoomWork(0, false))
		return false;
	_state.flags[kFlagProjectionMotorStopped] = _state.inventory[kInventoryWire] = true;
	if (!draw(_room.pixels, barePanel, 47, 132))
		return false;
	// VOL3C publishes the old work rectangle once before MOVE rebuilds it.
	copy(_work, _live, 47, 132, 6, 23);
	if (!_host.roomMove())
		return false;
	copy(_work, _live, 47, 132, 6, 23);
	for (uint tile = 1; tile <= 13; ++tile) {
		if (_host._stream && _state.soundOn)
			_host._stream->sound(350 - 25 * tile, _host.gameTime());
		if (!drawMotorTile(tile, true) || !_host.roomHold(50))
			return false;
	}
	if (_host._stream)
		_host._stream->noSound(_host.gameTime());
	if (!sayOverRoomWork(kTextRoom84MotorStopped, 1, 2))
		return false;
	scoreOnce(15, kScoreStopProjectionMotor);
	for (uint i = 0; i < 9; ++i)
		if (!loadHeldImage(_images[2 + i], numberedResourceName("R84DOFF", i + 1), archive, 24, 54, 1, true))
			return false;
	return true;
}

bool Route::motorRoomCommand(ParsedCommand &parsed) {
	// VOL3C adds TAKE to REMOVE without changing the submitted word count.
	if (parsed.matches("REMOVE") && !parsed.addWord("TAKE"))
		return false;
	const bool open = _state.flags[kFlagMotorPanelOpen];
	const bool removed = _state.inventory[kInventoryWire] || _state.flags[kFlagNavigationRepaired];
	if (parsed.matches("LOOK SCREEN")) {
		const bool off = _state.flags[kFlagProjectionMotorStopped];
		return _host.readRoomPassage(kTextRoom84ScreenPrefix, 1) &&
				_host.appendRoomPassage(off ? kTextRoom84ScreenOffSecond : kTextRoom84ScreenOnSecond, off ? 2 : 5) &&
				waitOverRoomWork(0, false);
	} else if (parsed.matches("LOOK CONSOLE")) {
		const GameTextId panel = open ? kTextRoom84ConsolePanelOpenFifth : kTextRoom84ConsolePanelClosedFifth;
		return _host.readRoomPassage(kTextRoom84ConsolePrefixFirst, 4) &&
				_host.appendRoomPassage(panel, 2) && waitOverRoomWork(0, false);
	} else if (parsed.matches("LOOK PANEL")) {
		if (!atPosition(42, 129, 10))
			return sayOverRoomWork(farText());
		if (!open)
			return sayOverRoomWork(kTextRoom84PanelClosedFirst, 2);
		const GameTextId wire = removed ? kTextRoom84PanelWireRemovedFourth : kTextRoom84PanelWirePresentFourth;
		return _host.readRoomPassage(kTextRoom84PanelInteriorFirst, 3) &&
				_host.appendRoomPassage(wire, removed ? 2 : 4) && waitOverRoomWork(0, false);
	} else if (parsed.matches("LOOK SCREWS")) {
		if (open)
			return sayOverRoomWork(kTextRoom84ScrewsRemoved);
		return atPosition(42, 129, 10) ? sayOverRoomWork(kTextRoom84ScrewsPresentFirst, 3) : sayOverRoomWork(farText());
	} else if (open && (!_state.inventory[kInventoryWire] || _state.flags[kFlagNavigationRepaired]) && parsed.matches("LOOK WIRE")) {
		// VOL3C:0DFD still describes the wire here after installation elsewhere.
		return atPosition(42, 129, 6) ? sayOverRoomWork(kTextRoom84LookWireFirst, 4) : sayOverRoomWork(farText());
	} else if (open && parsed.matches("DISCONNECT WIRE")) {
		const uint count = _state.inventory[kInventoryWrench] && parsed.matches("WRENCH") ? 4 : 3;
		return atPosition(42, 129, 6) ? sayOverRoomWork(kTextRoom84DisconnectWireFirst, count) : sayOverRoomWork(farText());
	} else if (open && (parsed.matches("CUT WIRE") || parsed.matches("TAKE WIRE"))) {
		if (removed)
			return sayOverRoomWork(kTextRoom84WireRemoved);
		if (!atPosition(42, 129, 6))
			return sayOverRoomWork(farText());
		return _state.inventory[kInventoryCutters] ? cutMotorWire() : sayOverRoomWork(kTextRoom84WireToolMissing);
	} else if (parsed.matches("REMOVE PANEL") || parsed.matches("REMOVE SCREWS") ||
			parsed.matches("TAKE SCREWS") || parsed.matches("OPEN PANEL")) {
		if (open)
			return sayOverRoomWork(kTextRoom84PanelAlreadyOpen);
		if (!atPosition(42, 129, 10))
			return sayOverRoomWork(farText());
		return _state.inventory[kInventoryPhillipsScrewdriver] ? openMotorPanel() : sayOverRoomWork(kTextRoom84PanelToolMissingFirst, 2);
	}
	return commonCommand(parsed);
}

} // End of namespace Earthrise
