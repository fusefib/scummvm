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

namespace Earthrise {

bool Route::loadItemFigure(GameTextId name, IconData &figure) {
	Common::Array<byte> bytes;
	if (!_host.text(name, bytes) || bytes.empty())
		return false;
	const uint start = bytes[0] == '*' ? 1 : 0;
	if (!_resources.loadIcon("VOLUMEX", Common::String((const char *)bytes.data() + start, bytes.size() - start), figure))
		return false;
	// Loading into ITEMFIG resets SCRWORK before SAYIT reads its text.
	resetWorkFromRoom();
	return true;
}

bool Route::showItemFigure(const IconData &figure, int row) {
	const Common::Rect window = _host.composeDisplay(row, false);
	if (window.isEmpty() || !draw(_host._display, figure, figure.x / 2, figure.y))
		return false;
	_host.publishDisplay();
	restoreLiveFromWork(window);
	copy(_work, _live, figure.x / 2, figure.y, figure.width / 2, figure.height);
	return _host.acknowledgeRoomDialog();
}

bool Route::showCarriedItem(GameTextId figureNameId, GameTextId first, uint count, int row, bool textFirst) {
	IconData figure;
	if (textFirst && !_host.readRoomPassage(first, count))
		return false;
	if (!loadItemFigure(figureNameId, figure) || (!textFirst && !_host.readRoomPassage(first, count)))
		return false;
	return showItemFigure(figure, row);
}

bool Route::appendItemPower(uint16 power) {
	Common::Array<byte> suffix;
	if (!_host.text(kTextCarryPowerSuffix, suffix))
		return false;
	const Common::String number = Common::String::format("%u", (uint)power);
	for (uint i = 0; i < number.size(); ++i)
		_host._lines.back().push_back(number[i]);
	_host._lines.back().push_back(suffix);
	return true;
}

bool Route::examineInventory(const ParsedCommand &parsed, bool &handled) {
	handled = parsed.matches("LOOK");
	if (!handled)
		return true;

	if (parsed.matches("SUIT"))
		return showCarriedItem(kTextCarrySuitFigureName, kTextCarrySuitFirst, _state.inventory[kInventoryBadge] ? 8 : 6, 1);

	static const struct {
		const char *noun;
		byte slot;
		GameTextId figure;
		GameTextId first;
		byte count;
		byte row;
		bool textFirst;
	} kItemDescriptions[] = {
		{"LADDER", kInventoryLadder, kTextCarryLadderFigureName, kTextCarryLadderFirst, 4, 1, false},
		{"CAKE", kInventoryCake, kTextCarryCakeFigureName, kTextCarryCakeFirst, 3, 1, false},
		{"HACKSAW", kInventoryHacksaw, kTextCarryHacksawFigureName, kTextCarryHacksawFirst, 1, 5, false},
		{"LASER", kInventoryLaser, kTextCarryLaserFigureName, kTextCarryLaserFirst, 4, 1, false},
		{"REGULAR", kInventoryRegularScrewdriver, kTextCarryRegularScrewdriverFigureName, kTextCarryRegularScrewdriverFirst, 2, 1, false},
		{"PHILLIPS", kInventoryPhillipsScrewdriver, kTextCarryPhillipsScrewdriverFigureName, kTextCarryPhillipsScrewdriverFirst, 3, 1, false},
		{"WRENCH", kInventoryWrench, kTextCarryWrenchFigureName, kTextCarryWrenchFirst, 1, 1, true},
		{"CUTTERS", kInventoryCutters, kTextCarryCuttersFigureName, kTextCarryCuttersFirst, 3, 1, true},
		{"HAMMER", kInventoryHammer, kTextCarryHammerFigureName, kTextCarryHammerFirst, 2, 1, true},
		{"KNIFE", kInventoryKnife, kTextCarryKnifeFigureName, kTextCarryKnifeFirst, 2, 1, false},
		{"NUGGET", kInventoryNugget, kTextCarryNuggetFigureName, kTextCarryNuggetFirst, 3, 1, false},
		{"TORCH", kInventoryTorch, kTextCarryTorchFigureName, kTextCarryTorchFirst, 3, 1, false},
		{"GUN", kInventoryGun, kTextCarryGunFigureName, kTextCarryGunFirst, 4, 1, true},
		{"COMB", kInventoryComb, kTextCarryCombFigureName, kTextCarryCombFirst, 5, 2, false},
		{"SOCK", kInventorySock, kTextCarrySockFigureName, kTextCarrySockFirst, 3, 3, false}
	};
	for (uint i = 0; i < ARRAYSIZE(kItemDescriptions); ++i) {
		if (_state.inventory[kItemDescriptions[i].slot] &&
				parsed.matches(kItemDescriptions[i].noun))
			return showCarriedItem(kItemDescriptions[i].figure, kItemDescriptions[i].first,
					kItemDescriptions[i].count, kItemDescriptions[i].row, kItemDescriptions[i].textFirst);
	}
	if (_state.inventory[kInventoryLamp] && parsed.matches("LAMP")) {
		const bool on = _state.flags[kFlagLampOn];
		IconData figure;
		Common::Array<byte> prefix;
		if (!loadItemFigure(on ? kTextCarryLampOnFigureName : kTextCarryLampOffFigureName, figure) ||
				!_host.readRoomPassage(on ? kTextCarryLampOnFirst : kTextCarryLampOffFirst, on ? 3 : 5) ||
				!_host.text(on ? kTextCarryLampOnPowerPrefix : kTextCarryPowerPrefix, prefix))
			return false;
		_host._lines.push_back(Common::move(prefix));
		return appendItemPower(_state.character.lampPower) && showItemFigure(figure, 1);
	}
	if (_state.inventory[kInventoryGlasses] && parsed.matches("GLASSES"))
		return examineGlasses();
	if (_state.inventory[kInventoryWire] && parsed.matches("WIRE")) {
		const bool stripped = _state.flags[kFlagWireStripped];
		return showCarriedItem(stripped ? kTextCarryStrippedWireFigureName : kTextCarryUnstrippedWireFigureName,
				stripped ? kTextCarryStrippedWireFirst : kTextCarryUnstrippedWireFirst, 2, 18);
	}
	if (parsed.matches("HELMET")) {
		if (!_state.inventory[kInventoryHelmet] && !(_state.character.room <= 1 && _state.flags[kFlagMultiuse42]))
			return sayOverRoomWork(kTextCarryHelmetUnavailable);
		IconData figure;
		if (!loadItemFigure(kTextCarryHelmetFigureName, figure) || !_host.readRoomPassage(kTextCarryHelmetFirst, 5))
			return false;
		if (_state.inventory[kInventoryHelmet]) {
			Common::Array<byte> worn;
			if (!_host.text(_state.flags[kFlagHelmetWorn] ? kTextCarryHelmetWorn : kTextCarryHelmetNotWorn, worn))
				return false;
			_host._lines.push_back(Common::move(worn));
		}
		return showItemFigure(figure, 1);
	}
	if (parsed.matches("BOTTLE"))
		return _state.inventory[kInventoryOxygenBottle] ? showCarriedItem(kTextCarryBottleFigureName, kTextCarryBottleFirst, 3, 0) :
				sayOverRoomWork(kTextCarryBottleUnavailable);
	if (parsed.matches("BADGE"))
		return _state.inventory[kInventoryBadge] ? showCarriedItem(kTextCarryBadgeFigureName, kTextCarryBadgeFirst, 5, 1) :
				sayOverRoomWork(kTextCarryBadgeUnavailable);
	const uint location = _state.character.beeIn;
	GameTextId item;
	GameTextId passage;
	uint count;
	int row = 1;
	bool cylinder = false;
	if (_state.inventory[kInventoryBee] && !_state.flags[kFlagBeeUnavailable] && parsed.matches("BEE")) {
		if (!location || location >= kBeeDeadInJar100) {
			item = location ? kTextCarryJarDeadBeeFigureName : kTextCarryJarLiveBeeFigureName;
			passage = location ? kTextCarryBeeDeadInJarFirst : kTextCarryBeeLiveInJarFirst;
			count = location ? 3 : 2;
		} else {
			row = 19;
			item = kTextCarryCylinderFigureName;
			passage = location >= kBeeDeadInCylinder50 ? kTextCarryBeeDeadInCylinder : kTextCarryBeeLiveInCylinder;
			count = 2;
		}
	} else if (_state.inventory[kInventoryCylinder] && parsed.matches("CYLINDER")) {
		cylinder = true;
		row = 19;
		item = kTextCarryCylinderFigureName;
		passage = kTextCarryCylinderFirst;
		count = 2;
	} else if (_state.inventory[kInventoryJar] && parsed.matches("JAR")) {
		if (!location || location >= kBeeDeadInJar100) {
			item = location ? kTextCarryJarDeadBeeFigureName : kTextCarryJarLiveBeeFigureName;
			passage = location ? kTextCarryJarDeadBeeFirst : kTextCarryJarLiveBeeFirst;
			count = 2;
		} else {
			item = kTextCarryEmptyJarFigureName;
			passage = kTextCarryEmptyJar;
			count = 1;
		}
	} else {
		handled = false;
		return true;
	}
	IconData figure;
	if (!loadItemFigure(item, figure))
		return false;
	_host._lines.resize(count);
	for (uint i = 0; i < count; ++i) {
		const GameTextId id = i == 1 && row == 19 && !cylinder ? kTextCarryBeeCylinderSuffix : (GameTextId)(passage + i);
		if (!_host.text(id, _host._lines[i]))
			return false;
	}
	if (cylinder && location > kBeeInJar0 && location < kBeeDeadInJar100) {
		Common::Array<byte> line;
		Common::Array<byte> part;
		if (!_host.text(kTextCarryCylinderBeePrefix, line))
			return false;
		if (location == kBeeDeadInCylinder50) {
			if (!_host.text(kTextCarryCylinderDeadBeeModifier, part))
				return false;
			line.push_back(part);
		}
		if (!_host.text(kTextCarryCylinderBeeSuffix, part))
			return false;
		line.push_back(part);
		_host._lines.push_back(Common::move(line));
	}
	return showItemFigure(figure, row);
}

bool Route::examineGlasses() {
	if (!_host.readRoomPassage(kTextCarryGlassesFirst, 2))
		return false;
	IconData reflections[5];
	IconData glasses;
	for (uint i = 0; i < ARRAYSIZE(reflections); ++i) {
		if (!_resources.loadIcon("VOLUMEX", numberedResourceName("GLF", i + 1), reflections[i]))
			return false;
	}
	if (!loadItemFigure(kTextCarryGlassesFigureName, glasses))
		return false;
	const Common::Rect window = _host.composeDisplay(1, false);
	if (window.isEmpty() || !draw(_host._display, glasses, glasses.x / 2, glasses.y))
		return false;
	_host.publishDisplay();
	_host._clockValid = false;
	uint frame = 0;
	for (;;) {
		// SAYIT draws GLF2 first, then checks one key after each reflection.
		if (!_host.waitRoomDeadline(_host.gameTime() + 100))
			return false;
		frame = (frame + 1) % ARRAYSIZE(reflections);
		if (!draw(_host._display, reflections[frame], 77, 94))
			return false;
		_host.publishDisplay();
		byte ascii;
		uint16 scan;
		if (!_host._movementKeys.empty() && readModalKey(_host._movementKeys.pop(), ascii, scan) &&
				acceptsSayItInput(ascii, scan))
			break;
	}
	_host._lines.clear();
	restoreLiveFromWork(window);
	restoreLiveFromWork(Common::Rect(glasses.x, glasses.y, glasses.x + glasses.width, glasses.y + glasses.height));
	_host.present();
	return true;
}

} // End of namespace Earthrise
