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

#include "stos/grandad2/game.h"

#include "common/util.h"
#include "stos/shared/grandad/hotspots.h"

namespace Stos {

namespace Grandad2 {

bool Grandad2Game::annotationsVisible() const {
	return _presenter && _room.valid() && _hasFocus && !_paused && !_titleMode && !_fatalMode && !_endingMode &&
	       _panel == kWalking && _message.empty() && !_awaitConfirmRelease;
}

struct TargetLabel {
	RoomId room;
	byte codes[8];
	byte item;
	bool npc;
	const char *name;
	const char *discoveredName;
};

static const TargetLabel kLabels[] = {
	{kRoomGents, {2}, kItemNone, true, "Man", nullptr},
	{kRoomGents, {4, 5, 6, 7, 8, 9, 10, 11}, kItemNone, false, "Graffiti", nullptr},
	{kRoomGents, {12}, kItemNone, false, "Urinal", nullptr},
	{kRoomGents, {13}, kItemNone, false, "Vending machine", nullptr},
	{kRoomFlowerBeds, {4}, kItemNone, false, "Drain", nullptr},
	{kRoomFlowerBeds, {5}, kItemNone, false, "Sign", nullptr},
	{kRoomFlowerBeds, {6}, kItemNone, false, "Waste bin", nullptr},
	{kRoomFlowerBeds, {7}, kItemNone, false, "Hedge", nullptr},
	{kRoomFlowerBeds, {8}, kItemPoundCoin, false, "Hedge", "Pound coin"},
	{kRoomFlowerBeds, {9}, kItemNone, false, "Flowers", nullptr},
	{kRoomPark, {2}, kItemNone, true, "Man", nullptr},
	{kRoomPark, {4, 7, 8}, kItemNone, false, "Bushes", nullptr},
	{kRoomPark, {5}, kItemNone, false, "Flowers", nullptr},
	{kRoomPark, {6}, kItemTrowel, false, "Object on the ground", "Trowel"},
	{kRoomParkEntrance, {2}, kItemMug, true, "Man with newspaper", "Man and mug"},
	{kRoomParkEntrance, {3}, kItemNone, true, "Man with newspaper", nullptr},
	{kRoomParkEntrance, {4}, kItemNone, false, "Table and chairs", nullptr},
	{kRoomParkEntrance, {5}, kItemNone, false, "Sign", nullptr},
	{kRoomParkEntrance, {8}, kItemGum, false, "Object on the ground", "Chewing gum"},
	{kRoomParkEntrance, {22}, kItemNone, true, "Kiosk assistant", nullptr},
	{kRoomPagoda, {2, 3}, kItemNone, true, "Tourists", nullptr},
	{kRoomPagoda, {4}, kItemNone, false, "Bushes", nullptr},
	{kRoomPagoda, {5}, kItemNone, false, "Telephone", nullptr},
	{kRoomPagoda, {53}, kItemNone, false, "Closed door", nullptr},
	{kRoomFountain, {2}, kItemNone, true, "Policeman", nullptr},
	{kRoomFountain, {4}, kItemNone, false, "Tap", nullptr},
	{kRoomFountain, {5}, kItemNone, false, "Statue", nullptr},
	{kRoomFountain, {6}, kItemNone, false, "Bushes", nullptr},
	{kRoomFountain, {7}, kItemNone, false, "Pool", nullptr},
	{kRoomFountain, {8}, kItemHandcuffs, false, "Handlebars", "Handcuffs"},
	{kRoomFishingPond, {2}, kItemNone, true, "Fisherman", nullptr},
	{kRoomFishingPond, {4}, kItemNone, false, "Bushes", nullptr},
	{kRoomFishingPond, {5}, kItemLitterStick, false, "Object on the ground", "Litter stick"},
	{kRoomTicketOffice, {2}, kItemNone, true, "Ticket seller", nullptr},
	{kRoomTicketOffice, {4}, kItemNone, false, "Poster", nullptr},
	{kRoomTicketOffice, {5}, kItemNone, false, "Railings", nullptr},
	{kRoomTicketOffice, {6}, kItemNone, false, "Bushes", nullptr},
	{kRoomTicketOffice, {7}, kItemSecateurs, false, "Object on the ground", "Secateurs"},
	{kRoomClearing, {2}, kItemNone, true, "Tramp", nullptr},
	{kRoomClearing, {6, 53}, kItemNone, false, "Bushes", nullptr},
	{kRoomWoods, {2}, kItemNone, true, "Couple", nullptr},
	{kRoomWoods, {4}, kItemLog, false, "Object on the ground", "Log"},
	{kRoomIceCreamVan, {2, 3, 22}, kItemNone, true, "Ice cream seller", nullptr},
	{kRoomIceCreamVan, {6}, kItemNone, false, "Bushes", nullptr},
	{kRoomIceCreamVan, {7}, kItemNone, false, "Van", nullptr},
	{kRoomRoadworks, {2}, kItemNone, true, "Caretaker", nullptr},
	{kRoomRoadworks, {4, 5}, kItemNone, false, "Cement mixer", nullptr},
	{kRoomRoadworks, {6}, kItemNone, false, "Jacket on spade", nullptr},
	{kRoomRoadworks, {7}, kItemNone, false, "Drain", nullptr},
	{kRoomRoadworks, {8}, kItemNone, false, "Sign", nullptr},
	{kRoomRoadworks, {9}, kItemNone, false, "Bushes", nullptr},
	{kRoomLadies, {4}, kItemPerfume, false, "Sink", "Perfume"},
	{kRoomLadies, {5, 6, 7, 8, 9}, kItemNone, false, "Graffiti", nullptr},
	{kRoomStaircase, {4, 9, 10}, kItemNone, false, "Staircase", nullptr},
	{kRoomStaircase, {5}, kItemNone, false, "Marking on the wall", nullptr},
	{kRoomStaircase, {6}, kItemNone, false, "Writing on the wall", nullptr},
	{kRoomStaircase, {7}, kItemNone, false, "Lion ornament", nullptr},
	{kRoomStaircase, {8}, kItemNone, false, "Painting", nullptr},
	{kRoomOffice, {4}, kItemNone, false, "Plant", nullptr},
	{kRoomOffice, {5}, kItemNone, false, "Picture", nullptr},
	{kRoomOffice, {6}, kItemNone, false, "Filing cabinet", nullptr},
	{kRoomOffice, {7}, kItemNone, false, "Desk", nullptr},
	{kRoomOffice, {8}, kItemNone, false, "Drawer", nullptr},
	{kRoomOffice, {9}, kItemNone, false, "Fan", nullptr},
	{kRoomFunlandGate, {2}, kItemNone, true, "Security guard", nullptr},
	{kRoomFunlandGate, {4}, kItemNone, false, "Houses", nullptr},
	{kRoomFunlandGate, {5}, kItemNone, false, "Muffin shop", nullptr},
	{kRoomFunlandGate, {6}, kItemNone, false, "Toffee shop", nullptr},
	{kRoomFunlandGate, {7}, kItemNone, false, "Sign", nullptr},
	{kRoomFairground, {4}, kItemNone, false, "Bushes", nullptr},
	{kRoomFairground, {5}, kItemNone, false, "Signpost", nullptr},
	{kRoomFairground, {7}, kItemNone, false, "Attraction", nullptr},
	{kRoomSideShow, {2, 3}, kItemNone, true, "Performer", nullptr},
	{kRoomSideShow, {53}, kItemNone, false, "Closed door", nullptr},
	{kRoomCloakroom, {4}, kItemStaffBadge, false, "Coats", "Staff badge"},
	{kRoomCloakroom, {5, 7}, kItemNone, false, "Picture", nullptr},
	{kRoomCloakroom, {6}, kItemNone, false, "Coats", nullptr},
	{kRoomCloakroom, {8}, kItemNone, false, "Door", nullptr},
	{kRoomCloakroom, {9, 10}, kItemNone, false, "Locker", nullptr},
	{kRoomCircus, {2}, kItemNone, true, "Ringmaster", nullptr},
	{kRoomCircus, {4}, kItemNone, false, "Elephant", nullptr},
	{kRoomMenagerie, {4}, kItemNone, false, "Barrel", nullptr},
	{kRoomMenagerie, {5, 6}, kItemNone, false, "Caravan", nullptr},
	{kRoomMenagerie, {7}, kItemNone, false, "Bear", nullptr},
	{kRoomMenagerie, {8}, kItemNone, false, "Bear cage door", nullptr},
	{kRoomMenagerie, {9, 13}, kItemNone, false, "Lion", nullptr},
	{kRoomMenagerie, {10}, kItemNone, false, "Lion cage door", nullptr},
	{kRoomMenagerie, {11}, kItemRemote, false, "Straw", "Remote control"},
	{kRoomMainStreet, {2}, kItemNone, true, "Marching girl", nullptr},
	{kRoomMainStreet, {4}, kItemNone, false, "Museum", nullptr},
	{kRoomMainStreet, {5}, kItemNone, false, "Sign", nullptr},
	{kRoomMainStreet, {6}, kItemNone, false, "Compass", nullptr},
	{kRoomMainStreet, {7}, kItemNone, false, "Gift shop", nullptr},
	{kRoomBarbecue, {4}, kItemNone, false, "Bush", nullptr},
	{kRoomBarbecue, {5}, kItemNone, false, "Table and chairs", nullptr},
	{kRoomBarbecue, {6, 7}, kItemNone, false, "Barbecue", nullptr},
	{kRoomGiftShop, {2, 3}, kItemNone, true, "Shop assistant", nullptr},
	{kRoomGiftShop, {4}, kItemNone, false, "Shelves", nullptr},
	{kRoomGiftShop, {5}, kItemNone, false, "Display cases", nullptr},
	{kRoomGiftShop, {6}, kItemNone, false, "Gifts", nullptr},
	{kRoomGiftShop, {7}, kItemGoldPlate, false, "Table display", "Gold plate"},
	{kRoomForest, {4}, kItemNone, false, "Figures", nullptr},
	{kRoomForest, {5, 6, 9}, kItemNone, false, "Glass display", nullptr},
	{kRoomForest, {7}, kItemNone, false, "Figures", nullptr},
	{kRoomCaribbean, {4}, kItemNone, false, "Skeleton", nullptr},
	{kRoomCaribbean, {5}, kItemNone, false, "Chest", nullptr},
	{kRoomCaribbean, {6}, kItemNone, false, "Skeleton", nullptr},
	{kRoomPirates, {4}, kItemGoldPlate, false, "Display", "Gold plate"},
	{kRoomPirates, {5}, kItemNone, false, "Gold display", nullptr},
	{kRoomPirates, {6, 7}, kItemNone, false, "Pirate figures", nullptr},
	{kRoomPirates, {8}, kItemNone, false, "Barmaid figure", nullptr},
	{kRoomTank, {4, 6}, kItemNone, false, "Tank", nullptr},
	{kRoomTank, {5}, kItemNone, false, "Skull", nullptr},
	{kRoomBoiler, {4, 5}, kItemNone, false, "Cabinet", nullptr},
	{kRoomBoiler, {6}, kItemNone, false, "Boiler", nullptr},
	{kRoomAztec, {4, 14}, kItemNone, false, "Fence", nullptr},
	{kRoomAztec, {6}, kItemNone, false, "Skull", nullptr},
	{kRoomAztec, {7}, kItemNone, false, "Slot", nullptr},
	{kRoomAztec, {8, 50}, kItemNone, false, "Building", nullptr},
	{kRoomFuture, {4}, kItemNone, false, "Bush", nullptr},
	{kRoomSpaceship, {4}, kItemNone, false, "Cracked panel", nullptr},
	{kRoomSpaceship, {5}, kItemNone, false, "Glass case", nullptr},
	{kRoomSpaceship, {6}, kItemNone, false, "Controls", nullptr},
	{kRoomUnderwater, {4, 6}, kItemNone, false, "Robot", nullptr},
	{kRoomUnderwater, {5}, kItemSpanner, false, "Object on the sea bed", "Spanner"},
	{kRoomUnderwater, {7}, kItemNone, false, "Clam", nullptr},
	{kRoomUnderwater, {8}, kItemNone, false, "Shark", nullptr},
	{kRoomVolcano, {4}, kItemPumice, false, "Object on the ground", "Pumice"},
	{kRoomPrehistoric, {5, 6}, kItemNone, false, "Door", nullptr},
	{kRoomControl, {4, 5}, kItemNone, false, "Computer", nullptr},
	{kRoomControl, {6}, kItemNone, false, "Files", nullptr},
	{kRoomArk, {4, 5}, kItemNone, false, "Chest", nullptr},
	{kRoomArk, {6}, kItemSandwiches, false, "Open chest", "Sandwiches"},
};

struct ResolvedTarget {
	const char *name;
	Graphics::HotspotType type;
	int exitCode;
	ResolvedTarget() : name(nullptr), type(Graphics::kHotspotObject), exitCode(0) {}
};

static bool personVisible(const State &state, int phase) {
	switch (state.currentRoom) {
	case kRoomPark:
		return phase >= 200 && phase < 217;
	case kRoomCircus:
		// Opening the north passage overrides a stale ringmaster code.
		return state.roomHotspotGrid[kRoomCircus][10][0] == 0;
	default:
		return true;
	}
}

static const char *visibleName(const State &state, const TargetLabel &label, int phase) {
	if (!label.discoveredName)
		return label.name;
	// The man puts his mug down only during the first ten phases.
	if (label.item == kItemMug && (phase < 0 || phase >= 10))
		return label.name;

	if (memchr(state.currentRoomItems, label.item, sizeof(state.currentRoomItems)))
		return label.discoveredName;
	return label.name;
}

static ResolvedTarget resolve(const State &state, byte code, int phase) {
	ResolvedTarget result;
	if (state.currentRoom < 0 || state.currentRoom >= State::kRoomCount || code <= 1)
		return result;
	if (code >= 60 && code <= 63) {
		result.name = "Exit";
		result.type = Graphics::kHotspotExit;
		result.exitCode = code;
		return result;
	}
	if (code == 2 && !personVisible(state, phase))
		return result;

	for (uint i = 0; i < ARRAYSIZE(kLabels); ++i) {
		const TargetLabel &label = kLabels[i];
		if (label.room != state.currentRoom || !memchr(label.codes, code, sizeof(label.codes)))
			continue;

		result.name = visibleName(state, label, phase);
		result.type = label.npc ? Graphics::kHotspotNPC : Graphics::kHotspotObject;
		break;
	}
	return result;
}

const char *Grandad2Game::activeTargetName() const {
	return resolve(_state, _state.hotspotAt(_state.cursorGridX, _state.cursorGridY), _animation.phase).name;
}

void Grandad2Game::getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) const {
	if (!annotationsVisible())
		return;
	const State &state = _state;
	const int phase = _animation.phase;
	const int capacity = State::kGridWidth * State::kGridHeight;
	Common::Point cells[capacity];
	const int cellCount = Grandad::reachableCells(state.currentHotspotGrid, state.cursorGridX, state.cursorGridY, cells);
	struct Group {
		ResolvedTarget label;
		int x, y, count;
	};
	Group groups[capacity] = {};
	int groupOf[capacity], count = 0;
	for (int n = 0; n < cellCount; ++n) {
		const Common::Point p = cells[n];
		const ResolvedTarget label = resolve(state, state.hotspotAt(p.x, p.y), phase);
		groupOf[n] = -1;
		if (!label.name)
			continue;
		int at = 0;
		// Merge matching labels so a second hedge marker cannot give away the coin.
		for (; at < count; ++at)
			if (groups[at].label.type == label.type && groups[at].label.exitCode == label.exitCode &&
			    !strcmp(groups[at].label.name, label.name))
				break;
		if (at == count) {
			groups[at].label = label;
			++count;
		}
		groupOf[n] = at;
		Common::Point pos = project(p.x, p.y);
		pos.x = MIN<int>(pos.x, 319);
		groups[at].x += pos.x;
		groups[at].y += pos.y;
		++groups[at].count;
	}
	for (int g = 0; g < count; ++g) {
		const int x = groups[g].x / groups[g].count, y = groups[g].y / groups[g].count;
		Common::Point closest;
		int distance = -1;
		for (int n = 0; n < cellCount; ++n) {
			if (groupOf[n] != g)
				continue;
			Common::Point pos = project(cells[n].x, cells[n].y);
			pos.x = MIN<int>(pos.x, 319);
			const int d = (pos.x - x) * (pos.x - x) + (pos.y - y) * (pos.y - y);
			if (distance < 0 || d < distance) {
				closest = pos;
				distance = d;
			}
		}
		// Anchor the marker to the connected cell nearest the group's centre.
		const ResolvedTarget &label = groups[g].label;
		hotspots.push_back(Graphics::HotspotInfo(closest, Common::U32String(label.name), label.type));
	}
}

} // namespace Grandad2

} // namespace Stos
