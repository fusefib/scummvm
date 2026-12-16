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
#include "common/util.h"

namespace Earthrise {

void Route::restoreLiveFromWork(const Common::Rect &rect) {
	copy(_work, _live, rect.left / 2, rect.top, rect.width() / 2, rect.height());
}

bool Route::pauseGame() {
	return sayOverRoomWork(kTextPauseNotice, 1, 0, true);
}

bool EarthriseEngine::waitPanelKey(Common::Event *key) {
	// GETKEY in these panels accepts extended keys as well as typed bytes.
	while (_movementKeys.empty()) {
		if (!collectRoomKeys())
			return false;
		if (_movementKeys.empty()) {
			_system->updateScreen();
			_system->delayMillis(10);
		}
	}
	const Common::Event event = _movementKeys.pop();
	if (key)
		*key = event;
	return true;
}

bool EarthriseEngine::closeKeyPanel(int rows) {
	_clockValid = false;
	publishDisplay();
	if (!waitPanelKey())
		return false;
	_route.restoreLiveFromWork(Common::Rect(0, 0, kScreenWidth, rows * 8));
	present();
	return true;
}

static Common::String watchNumber(int32 value, int width, int decimals) {
	const int scale = decimals == 2 ? 100 : 10;
	const int magnitude = ABS(value);
	const Common::String number = Common::String::format("%s%d.%0*d", value < 0 ? "-" : "",
			magnitude / scale, decimals, magnitude % scale);
	return Common::String::format("%*s", width, number.c_str());
}

bool Route::showWatch() {
	IconData watch;
	if (!_resources.loadIcon("VOLUMEX", "WATCH", watch) || watch.x + watch.width > kScreenWidth ||
			watch.y + watch.height > kScreenHeight)
		return false;
	// LOADIMAGE into SCRTEMP resets work from original before drawing on live.
	resetWorkFromRoom();
	if (!draw(_live, watch, watch.x / 2, watch.y))
		return false;
	if (_state.gameOver) {
		_host.present();
	} else {
		const CharacterState &actor = _state.character;
		const int32 hundredths = (int32)(int16)actor.turns * 100 + (int16)(_state.turnCounter - 1) * 2;
		const Common::String chrono = watchNumber(hundredths, 7, 2);
		const byte background = _resources.colors().watchBackground;
		_host._ui.drawBytes(_live, (const byte *)chrono.c_str(), chrono.size(), 19, 8, 5, background);
		Common::Array<byte> text;
		if (_state.inventory[kInventoryOxygenBottle]) {
			const Common::String oxygen = watchNumber((int16)actor.oxygen, 5, 1);
			_host._ui.drawBytes(_live, (const byte *)oxygen.c_str(), oxygen.size(), 19, 10, 5, background);
		} else {
			if (!_host.text(kTextWatchOxygenUnavailable, text))
				return false;
			_host._ui.drawBytes(_live, text.data(), text.size(), 19, 10, 5, background);
		}
		if (!_host.text(isRoomPressurized(actor.room, _state) ? kTextWatchPressurized : kTextWatchVacuum, text))
			return false;
		_host._ui.drawBytes(_live, text.data(), text.size(), 19, 12, 5, background);
		if (!_host.roomHold(200) || !_host.waitPanelKey())
			return false;
	}
	restoreLiveFromWork(Common::Rect(watch.x, watch.y, watch.x + watch.width, watch.y + watch.height));
	_host.present();
	return true;
}

bool EarthriseEngine::showHelp() {
	composeDisplay(0, false);
	if (_display.empty())
		return false;
	_ui.drawPanelBorder(_display, 22, 4, 7);
	for (uint row = 1; row <= 19; ++row) {
		Common::Array<byte> line;
		if (!text((GameTextId)(kTextHelpLine1 + row - 1), line))
			return false;
		if (row == 1 || row == 19) {
			_ui.drawBytes(_display, line.data(), line.size(), row == 1 ? 6 : 2, row == 1 ? 1 : 20, 4, 7);
			continue;
		}
		// HELP includes the dash in the black key label, then changes ink.
		const uint width = MIN<uint>(38, line.size());
		uint label = 0;
		while (label < width && line[label] != '-')
			++label;
		for (uint i = 0; i < width; ++i)
			_ui.drawGlyph(_display, line[i], i + 1, row, label < width && i <= label ? 0 : _resources.colors().helpDescription, 7);
	}
	return closeKeyPanel(22);
}

bool EarthriseEngine::showInventory() {
	composeDisplay(0, false);
	if (_display.empty())
		return false;
	_ui.drawPanelBorder(_display, 23, 14, 1);
	Common::Array<byte> line;
	Common::Array<byte> suffix;
	if (!text(kTextInventoryTitle, line))
		return false;
	_ui.drawBytes(_display, line.data(), line.size(), 12, 1, 14, 1);
	const byte ink = _resources.colors().inventoryText;
	int x = 2, y = 3;
	if (!text(kTextInventorySuitPrefix, line) || !text(_state.inventory[kInventoryOxygenBottle] ?
			kTextInventorySuitWithBottleSuffix : kTextInventorySuitWithoutBottleSuffix, suffix))
		return false;
	line.push_back(suffix);
	_ui.drawBytes(_display, line.data(), line.size(), x, y++, ink, 1);
	if (_state.inventory[kInventoryHelmet]) {
		if (!text(kTextInventoryHelmetPrefix, line) || !text(_state.flags[kFlagHelmetWorn] ?
				kTextInventoryHelmetWornSuffix : kTextInventoryHelmetNotWornSuffix, suffix))
			return false;
		line.push_back(suffix);
		_ui.drawBytes(_display, line.data(), line.size(), x, y++, ink, 1);
	}
	++y;
	static const struct { byte slot; GameTextId name; } kInventorySlots[] = {
		{kInventoryLadder, kTextInventoryLadder},
		{kInventoryCake, kTextInventoryCake},
		{kInventoryCylinder, kTextInventoryCylinder},
		{kInventoryLaser, kTextInventoryLaserWithoutPower},
		{kInventoryLamp, kTextInventoryLamp},
		{kInventoryGlasses, kTextInventoryGlasses},
		{kInventoryWrench, kTextInventoryWrench},
		{kInventoryWire, kTextInventoryUnstrippedWire},
		{kInventoryCutters, kTextInventoryCutters},
		{kInventoryKnife, kTextInventoryKnife},
		{kInventoryNugget, kTextInventoryNugget},
		{kInventoryMagnet, kTextInventoryMagnet},
		{kInventoryRegularScrewdriver, kTextInventoryRegularScrewdriver},
		{kInventoryPhillipsScrewdriver, kTextInventoryPhillipsScrewdriver},
		{kInventoryBadge, kTextInventoryBadge},
		{kInventoryTorch, kTextInventoryTorch},
		{kInventoryGun, kTextInventoryGun},
		{kInventoryComb, kTextInventoryComb},
		{kInventorySock, kTextInventorySock},
		{kInventoryHammer, kTextInventoryHammer},
		{kInventoryHacksaw, kTextInventoryHacksaw},
		{kInventoryBee, kTextInventoryLiveBee}
	};
	for (uint i = 0; i < ARRAYSIZE(kInventorySlots); ++i) {
		const byte slot = kInventorySlots[i].slot;
		if (!_state.inventory[slot])
			continue;
		GameTextId id = kInventorySlots[i].name;
		if (slot == kInventoryLaser && (int16)_state.character.lampPower > 0)
			id = kTextInventoryLaserWithPower;
		else if (slot == kInventoryWire && _state.flags[kFlagWireStripped])
			id = kTextInventoryStrippedWire;
		else if (slot == kInventoryBee && _state.character.beeIn >= kBeeDeadInCylinder50)
			id = kTextInventoryDeadBee;
		if (!text(id, line))
			return false;
		if (y == 22) {
			x = 22;
			y = 6;
		}
		_ui.drawBytes(_display, line.data(), line.size(), x, y++, ink, 1);
	}
	return closeKeyPanel(23);
}

static Common::Rect cellWindow(const Common::Rect &cells) {
	return Common::Rect(cells.left * 8, cells.top * 8, cells.right * 8, cells.bottom * 8);
}

bool EarthriseEngine::defineKeys() {
	Common::String title;
	Common::String label;
	Common::String openQuote, closeQuote;
	if (!text(kTextDefineKeysTitle, title) || !text(kTextUserKeyLabelPrefix, label) ||
			!text(kTextUserKeyOpenQuote, openQuote) || !text(kTextUserKeyCloseQuote, closeQuote))
		return false;
	for (;;) {
		Common::Array<Common::String> choices;
		for (byte slot = 1; slot <= kUserKeyCount; ++slot) {
			Common::String name = label + (char)('A' + slot - 1);
			const Common::Array<byte> *value = _keys.read(slot);
			if (value && !value->empty())
				name += openQuote + Common::String((const char *)value->data(), value->size()) + closeQuote;
			choices.push_back(name);
		}
		_menuOpen = _menu.configure(title, choices, 1, 1);
		if (!_menuOpen || !waitRoomDialog())
			return false;
		_route.restoreLiveFromWork(cellWindow(_menu.geometry()));
		const byte slot = _menu.acceptedSlot();
		if (!slot) {
			present();
			return true;
		}

		Common::String prefix, suffix;
		if (!text(kTextDefineKeyPromptPrefix, prefix) || !text(kTextDefineKeyPromptSuffix, suffix))
			return false;
		Common::Array<byte> value;
		const Common::Array<byte> *initial = _keys.read(slot);
		if (initial)
			value = *initial;
		const Common::String prompt = prefix + label + (char)('A' + slot - 1) + suffix;
		const Common::Rect cells(1, 11, 1 + MAX<uint>(prompt.size(), kUserKeyMaximumLength) + 4, 11 + 5);
		bool first = true;
		composeDisplay(0, false);
		for (;;) {
			if (!_ui.drawQuery(_display, cells, prompt, value))
				return false;
			publishDisplay();
			Common::Event event;
			if (!waitPanelKey(&event))
				return false;
			// QUERY counts even an ignored extended key as its first edit.
			byte ascii = 0;
			uint16 scan;
			readModalKey(event, ascii, scan);
			if (first && ascii != 13 && ascii != 8)
				value.clear();
			first = false;
			if (ascii == 13)
				break;
			if (ascii == 27 && scan == 0) {
				value.clear();
				break;
			}
			if (ascii == 8) {
				if (!value.empty())
					value.pop_back();
			} else if (UserKeys::accepts(ascii) && value.size() < kUserKeyMaximumLength) {
				value.push_back(ascii);
			}
		}
		_route.restoreLiveFromWork(cellWindow(cells));

		// Escape from QUERY returns an empty definition. Escape from MENU exits.
		if (_keys.store(slot, value)) {
			_keys.flushConfiguration();
		} else if (!showRoomWarning(kTextDefineKeysInvalidFirst, 2)) {
			return false;
		}
	}
}

bool Route::selectVolume() {
	if (_host._soundMode == kSoundPCSpeaker)
		return sayOverRoomWork(kTextGlobalVolumeFirst, 2);
	byte selection;
	if (!_host.roomMenu(kTextVolumeTitle, kTextVolumeLoud, 5, 4, 4, selection))
		return false;
	if (selection && _host._music.setTandyAttenuation(2 * (selection - 1)) && _host._stream)
		_host._stream->replaceTimeline(_host._music.timeline(), _host.gameTime());
	return true;
}

bool EarthriseEngine::formatScoreStatus() {
	Common::String prefix, separator, maximum;
	if (!text(kTextScoreFeedbackPrefix, prefix) || !text(kTextScoreFeedbackMiddle, separator) ||
			!text(kTextScoreFeedbackSuffix, maximum))
		return false;
	const Common::String line = prefix + Common::String::format("%d", (int)(int16)_state.character.score) + separator + maximum;
	_status.assign((const byte *)line.c_str(), (const byte *)line.c_str() + line.size());
	return true;
}

} // End of namespace Earthrise
