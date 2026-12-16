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

// ROOM19 excavation forcefield and screwdriver pickup.

namespace Earthrise {

namespace {

struct FieldStrip {
	const char *prefix;
	byte xPacked, y, widthPacked, height;
};
const FieldStrip kFieldStrips[] = {
	{"R19A", 40, 97, 72, 13}, {"R19B", 112, 97, 4, 65}, {"R19C", 30, 149, 82, 13}
};

bool nearExcavationObject(const CharacterState &actor, int x, int y, int radius) {
	return ABS((int)actor.x - x) <= radius && ABS((int)actor.y - y) <= radius;
}

} // End of anonymous namespace

bool Route::prepareExcavation() {
	_fieldContact = 0;
	if (!_state.flags[kFlagForcefieldsActive])
		return true;
	for (uint i = 0; i < ARRAYSIZE(kFieldStrips); ++i) {
		const FieldStrip &strip = kFieldStrips[i];
		if (!loadHeldImages(strip.prefix, 6, 2 * strip.widthPacked, strip.height, 1, true))
			return false;
		_fieldFrames[i] = 6;
	}
	return true;
}

bool Route::drawExcavationEntry() {
	// COMSUBS:14B4 shows the middle field strip or opens the excavation's collision mask.
	if (_state.flags[kFlagForcefieldsActive]) {
		const IconData &frame = _images[11].icon; // R19B6
		return draw(_room.pixels, frame, frame.x / 2, frame.y);
	}
	return loadRoomAttributes("R19ATRO");
}

bool Route::drawExcavationField() {
	for (uint i = 0; i < ARRAYSIZE(kFieldStrips); ++i) {
		if (!_fieldFrames[i])
			continue;
		const FieldStrip &strip = kFieldStrips[i];
		const IconData &frame = _images[6 * i + _fieldFrames[i] - 1].icon;
		if (frame.x != 2 * strip.xPacked || frame.y != strip.y || !draw(_work, frame, strip.xPacked, strip.y))
			return false;
	}
	return true;
}

void Route::publishExcavationField() {
	for (uint i = 0; i < ARRAYSIZE(kFieldStrips); ++i) {
		byte &frame = _fieldFrames[i];
		if (!frame)
			continue;
		const FieldStrip &strip = kFieldStrips[i];
		copy(_work, _live, strip.xPacked, strip.y, strip.widthPacked, strip.height);
		frame = frame == 6 ? 0 : frame == 5 ? 1 : frame + 1;
	}
}

void Route::updateFieldContact(bool voiceActive) {
	const byte contact = _state.specialCode;
	if (!contact)
		_clearTunes = true;
	else if (!voiceActive)
		_cues.push_back(kSoundCueForcefield);
	// VOL2A:0825 selects the strip for the following MOVE. Frame six restores
	// the idle image once; frames one through five cycle while touching it.
	if (contact < 4 && contact != _fieldContact) {
		for (uint i = 0; i < ARRAYSIZE(kFieldStrips); ++i)
			_fieldFrames[i] = contact == i + 1 ? 1 : 6;
		_fieldContact = contact;
	}
}

bool Route::excavationCommand(const ParsedCommand &parsed) {
	const bool active = _state.flags[kFlagForcefieldsActive];
	const CharacterState &actor = _state.character;
	GameTextId first;
	uint length = 1;
	uint pickup = kInventorySlotCount;
	if (parsed.matchesExactly("LOOK")) {
		return _host.readRoomPassage(kTextRoom19LookPrefixFirst, active ? 4 : 2) &&
				_host.appendRoomPassage(kTextRoom19LookSuffixFirst, 6) && _host.waitRoomDialog();
	} else if (parsed.matches("LOOK POSTS")) {
		first = kTextRoom19PostsFirst;
		length = active ? 6 : 4;
	} else if (parsed.matches("LOOK FORCE FIELD")) {
		first = active ? kTextRoom19ForcefieldActiveFirst : kTextRoom19ForcefieldInactive;
		length = active ? 3 : 1;
	} else if (active && (parsed.matches("ROCKS") || parsed.matches("GOLD") ||
			parsed.matches("PILE") ||
			parsed.matches("HELMET") || parsed.matches("TRENCH") ||
			parsed.matches("SUIT"))) {
		first = kTextRoom19ForcefieldBarrierFirst;
		length = 2;
	} else if (parsed.matches("TAKE SUIT") || parsed.matches("TAKE HELMET")) {
		first = nearExcavationObject(actor, 67, 122, 12) ? kTextRoom19TakeSuitHelmet : farText();
	} else if (parsed.matches("LOOK HELMET")) {
		first = nearExcavationObject(actor, 67, 122, 12) ? kTextRoom19LookHelmet : farText();
	} else if (parsed.matches("LOOK MAN")) {
		first = kTextRoom19LookOccupantFirst;
		length = 2;
	} else if (parsed.matches("LOOK SUIT")) {
		if (nearExcavationObject(actor, 67, 122, 12)) {
			first = kTextRoom19LookSuitFirst;
			length = _state.inventory[kInventoryRegularScrewdriver] ? 4 : 6;
		} else {
			first = farText();
		}
	} else if (parsed.matches("LOOK SCREWDRIVER") && !_state.inventory[kInventoryRegularScrewdriver] &&
			atPosition(72, 127, 12)) {
		first = kTextRoom19LookScrewdriver;
	} else if (parsed.matches("TAKE SCREWDRIVER")) {
		if (_state.inventory[kInventoryRegularScrewdriver]) {
			first = kTextRoom19ScrewdriverOwned;
		} else if (!nearExcavationObject(actor, 67, 122, 12)) {
			first = farText();
		} else {
			first = kTextRoom19TakeScrewdriverFirst;
			length = 2;
			pickup = kInventoryRegularScrewdriver;
		}
	} else if (parsed.matches("LOOK GOLD") ||
			parsed.matches("LOOK PILE") || parsed.matches("LOOK ROCKS")) {
		if (nearExcavationObject(actor, 87, 112, 10)) {
			first = kTextRoom19LookGoldFirst;
			length = 4;
		} else {
			first = farText();
		}
	} else if (parsed.matches("TAKE GOLD") ||
			parsed.matches("TAKE ROCKS")) {
		if (!nearExcavationObject(actor, 87, 112, 10)) {
			first = farText();
		} else if (_state.inventory[kInventoryNugget]) {
			first = kTextRoom19GoldOwnedFirst;
			length = 2;
		} else {
			first = kTextRoom19TakeGoldFirst;
			length = 3;
			pickup = kInventoryNugget;
		}
	} else if (parsed.matches("LOOK TRENCH")) {
		first = kTextRoom19LookTrenchFirst;
		length = 3;
	} else {
		return commonCommand(parsed);
	}

	if (!_host.readRoomPassage(first, length))
		return false;
	if (pickup != kInventorySlotCount)
		_state.inventory[pickup] = true;
	if (!_host.waitRoomDialog())
		return false;
	if (pickup == kInventoryRegularScrewdriver)
		scoreOnce(15, kScoreTakeRegularScrewdriver);
	else if (pickup == kInventoryNugget)
		scoreOnce(10, kScoreTakeNugget);
	return true;
}

} // End of namespace Earthrise
