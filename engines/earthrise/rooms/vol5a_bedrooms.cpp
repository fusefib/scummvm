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

// Rooms 90, 93, 94, 96 and 98 share bedroom mirrors, item pickups and exits.

namespace Earthrise {

const Route::Bedroom *Route::findBedroom(uint16 room) {
	// VOL5A bedrooms share an exit to their corridor and one fixed mirror.
	static const Bedroom kBedrooms[] = {
		// Room, corridor, exit Y, arrival, last depth-10/8 rows, mirror (packed X, Y).
		{90, 88, 134, 55, 133, 0, 122, 54, 66},
		{93, 91,  75, 66,  75, 114, 120, 100, 68},
		{94, 91, 140, 65, 139, 0, 129, 85, 73},
		{96, 95, 135, 71, 135, 0, 119, 65, 68},
		{98, 95,  76, 75,  76, 116, 121, 43, 69}
	};
	for (uint i = 0; i < ARRAYSIZE(kBedrooms); ++i)
		if (kBedrooms[i].room == room)
			return &kBedrooms[i];
	return nullptr;
}

bool Route::prepareBedroom(uint16 from) {
	for (uint row = 1; row < kDepthRowCount; ++row)
		_state.depth[row] = row <= _bedroom->lastDepth10 ? 10 : row <= _bedroom->lastDepth8 ? 8 : 6;
	if (_bedroom->room == 98 && (!loadHeldImages("R98C", 1, 18, 15, 1, true) || !loadHeldImages("R98O", 1, 18, 15, 1, true)))
		return false;
	if (_bedroom->exitsAtTop())
		_state.top = _bedroom->exitY;
	else
		_state.bottom = _bedroom->exitY;
	if (from == _bedroom->hall)
		_state.character.setPosition(_bedroom->entryX, _bedroom->entryY);
	return true;
}

bool Route::drawBedroomEntry() {
	switch (_bedroom->room) {
	case 90:
		return _state.inventory[kInventoryComb] || drawRoomIcon("R90C", 91, 113);
	case 93:
		return !_state.inventory[kInventorySock] || drawRoomIcon("R93NSOCK", 78, 121);
	case 94:
		return !_state.inventory[kInventoryHacksaw] || drawRoomIcon("R94NOSAW", 91, 100);
	case 96:
		return !_state.inventory[kInventoryHammer] || drawRoomIcon("R96NOHAM", 101, 106);
	default:
		return draw(_room.pixels, _images[_state.flags[kFlagGunCaseOpen] ? 1 : 0].icon, 42, 99);
	}
}

bool Route::drawBedroomMirror() {
	const CharacterState &actor = _state.character;
	const uint room = _bedroom->room;
	const bool vertical = _bedroom->sideMirror();
	copy(_room.pixels, _work, _bedroom->mirrorX, _bedroom->mirrorY, vertical ? 7 : 10, vertical ? 31 : 24);
	int x = (int16)actor.x, y = (int16)actor.y;
	uint direction = actor.lastDirection;
	if (vertical) {
		if (room == 93 ? x <= 80 || y >= 91 : x >= 71 || y >= 87)
			return true;
		x = (room == 93 ? 188 : 94) - x;
		static const byte kReflectedDirections[] = {
			kDirectionNone, kDirectionUp, kDirectionDown, kDirectionRight, kDirectionLeft,
			kDirectionUpLeft, kDirectionDownLeft, kDirectionDownRight, kDirectionUpRight
		};
		if (direction < ARRAYSIZE(kReflectedDirections))
			direction = kReflectedDirections[direction];
	} else {
		x += room == 94 ? -3 : 3;
		y -= room == 96 ? 7 : 10;
		if (direction == kDirectionUp || direction == kDirectionDown)
			direction = kDirectionUp + kDirectionDown - direction;
	}
	if (actor.figureCount > 7)
		return false;
	const IconData *image = _figures.iconFor(playerDirectionGroup(direction), actor.figureCount, _state.flags[kFlagHelmetWorn], false);
	return image && compositeFigure3D(_room, *image, x, y, 14, _work);
}

bool Route::applyBedroomItemPatch(const char *name, int xPacked, int y, uint widthPixels, uint height) {
	IconData image;
	if (!loadValidatedIcon(image, name, roomResourceArchive(_bedroom->room), widthPixels, height, 1, true))
		return false;
	resetWorkFromRoom();
	if (!draw(_room.pixels, image, xPacked, y) || !draw(_work, image, xPacked, y) || !draw(_live, image, xPacked, y))
		return false;
	_host.present();
	return _host.roomMove();
}

bool Route::bedroomCommand(ParsedCommand &parsed) {
	const uint room = _bedroom->room;
	if (room == 93) {
		if (parsed.matches("LOOK FLOOR"))
			return sayOverRoomWork(_state.inventory[kInventorySock] ? kTextRoom93FloorEmpty : kTextRoom93FloorSock);
		if (!_state.inventory[kInventorySock] && parsed.matches("LOOK SOCK"))
			return sayOverRoomWork(kTextRoom93SockLook);
		if (parsed.matches("TAKE SOCK")) {
			if (_state.inventory[kInventorySock])
				return sayOverRoomWork(kTextRoom93SockOwned);
			if (!atPosition(76, 95, 5))
				return sayOverRoomWork(farText());
			if (atPosition(76, 95, 2))
				return sayOverRoomWork(kTextRoom93SockStandingFirst, 2);
			_state.inventory[kInventorySock] = true;
			if (!applyBedroomItemPatch("R93NSOCK", 78, 121, 12, 11))
				return false;
			return scoreAndPublish(15, kScoreTakeSock);
		}
	} else if (room == 98) {
		if (parsed.matches("BOX") && !parsed.addWord("CASE"))
			return false;
		const bool nearCase = atPosition(47, 94, 6);
		const bool open = _state.flags[kFlagGunCaseOpen];
		const bool owned = _state.inventory[kInventoryGun];
		if (parsed.matches("LOOK CASE")) {
			if (!nearCase)
				return sayOverRoomWork(farText());
			const GameTextId ids[] = {
				kTextRoom98CaseDescription,
				open ? (owned ? kTextRoom98CaseOpenEmpty :
					kTextRoom98CaseOpenGunFirst) : kTextRoom98CaseClosed,
				kTextRoom98CaseOpenGunSecond
			};
			return _host.readRoomLines(ids, open && !owned ? 3 : 2) && waitOverRoomWork(0, false);
		}
		if (parsed.matches("TAKE GUN")) {
			if (owned || !open)
				return sayOverRoomWork(owned ? kTextRoom98GunOwned : kTextRoom98GunClosed);
			if (!nearCase)
				return sayOverRoomWork(farText());
			if (!_host.readRoomPassage(kTextRoom98GunTakeFirst, 2))
				return false;
			_state.inventory[kInventoryGun] = true;
			if (!waitOverRoomWork(0, false))
				return false;
			return scoreAndPublish(15, kScoreTakeGun);
		}
		const bool opening = parsed.matches("OPEN CASE");
		if (opening || parsed.matches("CLOSE CASE")) {
			if (open == opening)
				return sayOverRoomWork(open ? kTextRoom98CaseAlreadyOpen : kTextRoom98CaseAlreadyClosed);
			if (!nearCase)
				return sayOverRoomWork(farText());
			if (!applyBedroomItemPatch(opening ? "R98O" : "R98C", 42, 99, 18, 15))
				return false;
			_state.flags[kFlagGunCaseOpen] = opening;
			return true;
		}
	} else {
		return dresserCommand(parsed);
	}
	return commonCommand(parsed);
}

bool Route::dresserCommand(const ParsedCommand &parsed) {
	const uint room = _bedroom->room;
	static const struct DresserItem {
		const char *noun, *look;
		byte inventory;
		ScoreFlag scoreFlag;
		byte xPacked, y;
		byte radius;
		GameTextId description, alreadyTaken, take;
		byte lines;
		const char *emptyPatch;
		byte patchXPacked, patchY, widthPixels, height;
	} kDresserItems[] = {
		{
			"COMB", "LOOK COMB", kInventoryComb, kScoreTakeComb,
			89, 95, 10,
			kTextRoom90CombLook, kTextRoom90CombOwned, kTextRoom90CombTake, 1,
			"R90NOC", 91, 113, 12, 7
		},
		{
			"HACKSAW", "LOOK HACKSAW", kInventoryHacksaw, kScoreTakeHacksaw,
			91, 94, 5,
			kTextRoom94HacksawLook, kTextRoom94HacksawOwned, kTextRoom94HacksawTake, 1,
			"R94NOSAW", 91, 100, 22, 6
		},
		{
			"HAMMER", "LOOK HAMMER", kInventoryHammer, kScoreTakeHammer,
			97, 94, 12,
			kTextRoom96HammerLookFirst, kTextRoom96HammerOwned, kTextRoom96HammerTake, 2,
			"R96NOHAM", 101, 106, 12, 11
		}
	};
	const DresserItem &item = kDresserItems[room == 90 ? 0 : room == 94 ? 1 : 2];
	const bool owned = _state.inventory[item.inventory];
	if (parsed.matches("LOOK DRESSER")) {
		if (room == 90)
			return sayOverRoomWork(kTextRoom90DresserFirst, 3);
		if (room == 94)
			return sayOverRoomWork(kTextRoom94DresserFirst, owned ? 2 : 3);
		const GameTextId lines[] = {
			kTextRoom96DresserFirst, kTextRoom96DresserSecond,
			owned ? kTextRoom96DresserWithoutHammer : kTextRoom96DresserWithHammer
		};
		return _host.readRoomLines(lines, ARRAYSIZE(lines)) && waitOverRoomWork(0, false);
	}
	const bool looking = !owned && parsed.matches(item.look);
	const bool take = parsed.matches("TAKE") && parsed.matches(item.noun);
	if (looking || take) {
		if (owned)
			return sayOverRoomWork(item.alreadyTaken);
		if (!atPosition(item.xPacked, item.y, item.radius))
			return sayOverRoomWork(farText());
		if (looking)
			return sayOverRoomWork(item.description, item.lines);
		Common::Array<byte> response;
		if (!_host.text(item.take, response) ||
				!applyBedroomItemPatch(item.emptyPatch, item.patchXPacked, item.patchY, item.widthPixels, item.height))
			return false;
		_host._lines.push_back(Common::move(response));
		if (!waitOverRoomWork(0, false))
			return false;
		// ROOM96 gives the score before handing over the hammer.
		if (room != 96)
			_state.inventory[item.inventory] = true;
		if (!scoreAndPublish(15, item.scoreFlag))
			return false;
		if (room == 96)
			_state.inventory[item.inventory] = true;
		return true;
	}
	if (room == 90 && parsed.matches("LOOK BED"))
		return sayOverRoomWork(kTextRoom90BedFirst, owned ? 3 : 5);
	return commonCommand(parsed);
}

} // End of namespace Earthrise
