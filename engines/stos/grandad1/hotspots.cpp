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

#include "stos/grandad1/game.h"

#include "common/util.h"

namespace Stos {

namespace Grandad1 {

struct RoomHotspotLabel {
	byte room, codes[8];
	int16 x, y;
	const char *name;
};

// Label the visible container until its contents are discovered.
static const RoomHotspotLabel kRoomLabels[] = {
	{kRoomFrontGarden, {2}, 124, 84, "Climbing plant"},
	{kRoomFrontGarden, {3}, 155, 139, "Railings"},
	{kRoomFrontGarden, {4}, 26, 102, "Fence"},
	{kRoomFrontGarden, {4}, 278, 106, "Fence"},
	{kRoomFrontGarden, {5, 6}, 73, 132, "Shrub"},
	{kRoomFrontGarden, {7}, 105, 107, "Flowerbed"},
	{kRoomFrontGarden, {8}, 273, 97, "Boy"},
	{kRoomFrontGarden, {9, 10}, 207, 68, "Drainpipe"},
	{kRoomEntranceHall, {2}, 277, 83, "Grandfather clock"},
	{kRoomEntranceHall, {3}, 80, 65, "Picture"},
	{kRoomEntranceHall, {4}, 244, 89, "Curtains"},
	{kRoomEntranceHall, {5}, 15, 129, "Gap in the wall"},
	{kRoomEntranceHall, {6}, 54, 65, "Wall"},
	{kRoomFuseCupboard, {2}, 103, 67, "Power switch"},
	{kRoomFuseCupboard, {3}, 190, 70, "Electricity meter"},
	{kRoomFuseCupboard, {4}, 273, 105, "Behind the door"},
	{kRoomFuseCupboard, {5}, 45, 119, "Table"},
	{kRoomFuseCupboard, {6, 7}, 147, 77, "Fuse box"},
	{kRoomMainHall, {2}, 66, 111, "Sculpture"},
	{kRoomMainHall, {4}, 303, 105, "Behind the door"},
	{kRoomLiftHall, {2}, 128, 107, "Manual lift"},
	{kRoomLiftHall, {3}, 9, 121, "Tap"},
	{kRoomLiftHall, {4}, 164, 113, "Hole in the floor"},
	{kRoomLiftHall, {5}, 34, 64, "Curtains"},
	{kRoomKitchen, {2}, 100, 104, "Oven"},
	{kRoomKitchen, {3}, 81, 122, "Fridge"},
	{kRoomKitchen, {4}, 275, 105, "Sink"},
	{kRoomKitchen, {5}, 230, 112, "Washing machine"},
	{kRoomKitchen, {6}, 63, 141, "Cupboard"},
	{kRoomKitchen, {7}, 185, 71, "Window"},
	{kRoomLarder, {2}, 190, 135, "Clothes"},
	{kRoomLarder, {3}, 145, 60, "Shelf"},
	{kRoomLarder, {4}, 23, 119, "Behind the door"},
	{kRoomLarder, {5}, 269, 134, "Box"},
	{kRoomLounge, {2}, 157, 101, "Settee"},
	{kRoomLounge, {3, 4, 5, 6, 7, 8, 10, 15}, 60, 79, "Bookcase"},
	{kRoomLounge, {9}, 152, 118, "Coffee table"},
	{kRoomConservatory, {2}, 88, 57, "Hanging baskets"},
	{kRoomConservatory, {4, 5}, 124, 78, "Middle basket"},
	{kRoomConservatory, {3}, 222, 107, "Shrub"},
	{kRoomBackGarden, {2}, 93, 110, "Pond"},
	{kRoomBackGarden, {3}, 62, 113, "Gnome"},
	{kRoomBackGarden, {4}, 108, 98, "Gnome"},
	{kRoomBackGarden, {5}, 231, 107, "Gnome"},
	{kRoomBackGarden, {6}, 179, 67, "Silver birch"},
	{kRoomBackGarden, {7, 10}, 206, 103, "Flowerbed"},
	// Grandad digs under the chair at (15, 3) or (16, 3).
	{kRoomBackGarden, {8}, 194, 128, "Digging spot"},
	{kRoomBackGarden, {20, 30}, 283, 102, "Lucy"},
	{kRoomShed, {2}, 197, 72, "Bucket"},
	{kRoomShed, {3}, 89, 137, "Straw"},
	{kRoomShed, {4}, 28, 129, "Deckchair"},
	{kRoomShed, {5}, 292, 99, "Broom"},
	{kRoomMaze, {4}, 221, 144, "Barrel"},
	{kRoomCellar, {2, 4}, 207, 90, "Security lock"},
	{kRoomCellar, {3}, 164, 33, "Sacks"},
	{kRoomCellar, {9}, 106, 104, "Manual lift"},
	{kRoomLanding, {2}, 140, 74, "Poster"},
	{kRoomLanding, {3}, 70, 65, "Poster"},
	{kRoomLanding, {4}, 290, 73, "Poster"},
	{kRoomLanding, {5}, 270, 160, "Floorboard"},
	{kRoomLanding, {6}, 34, 61, "Window"},
	{kRoomGalleryWest, {2, 3}, 251, 62, "Painting"},
	{kRoomGalleryMiddle, {2}, 251, 62, "Painting"},
	{kRoomGalleryEast, {2}, 251, 62, "Painting"},
	{kRoomPlantHall, {2}, 83, 95, "Rubber plant"},
	{kRoomPanelledHall, {2, 4}, 55, 99, "Panel"},
	{kRoomPanelledHall, {3}, 177, 65, "Window"},
	{kRoomBedroom, {2}, 249, 133, "Bin"},
	{kRoomBedroom, {3}, 282, 122, "Drawers and photograph"},
	{kRoomBedroom, {4}, 179, 66, "Window"},
	{kRoomBedroom, {5, 6}, 138, 116, "Bed"},
	{kRoomBedroom, {7}, 44, 84, "Wardrobe"},
	{kRoomBedroomCupboard, {2}, 160, 101, "Dressing gown"},
	{kRoomBedroomCupboard, {3, 4, 5, 7}, 261, 126, "Chest"},
	{kRoomBedroomCupboard, {6}, 306, 153, "Mousehole"},
	{kRoomShower, {2}, 119, 97, "Sink"},
	{kRoomShower, {3}, 189, 94, "Shower"},
	{kRoomShower, {4}, 209, 121, "Plughole"},
	{kRoomShower, {5}, 285, 122, "Towel"},
	{kRoomSpareBedroom, {2}, 61, 42, "Suspended box"},
	{kRoomSpareBedroom, {3}, 61, 127, "Box"},
	{kRoomSpareBedroom, {4, 8}, 112, 96, "Rope"},
	{kRoomSpareBedroom, {5}, 290, 73, "Window"},
	{kRoomSpareBedroom, {6}, 156, 72, "Painting"},
	{kRoomToilet, {2}, 47, 127, "Linen basket"},
	{kRoomToilet, {3}, 139, 92, "Sink"},
	{kRoomToilet, {4}, 214, 113, "Toilet"},
	{kRoomToilet, {6, 7}, 281, 131, "Nurse"},
	{kRoomSwitchCupboard, {2, 3, 4}, 76, 79, "Clothes"},
	{kRoomSwitchCupboard, {5}, 60, 119, "Overalls"},
	{kRoomSwitchCupboard, {6}, 49, 88, "Hawaiian shirt"},
	{kRoomSwitchCupboard, {7, 8}, 305, 99, "Switch"},
	{kRoomSecretRoom, {2, 4}, 86, 118, "Chest"},
	{kRoomSecretRoom, {3}, 165, 88, "Note"}
};

struct RoomDoorPosition {
	byte room, closedCode;
	int16 x, y;
};

// The door artwork is offset from the approach cells.
static const RoomDoorPosition kRoomDoors[] = {
	{kRoomLiftHall, 50, 213, 81},
	{kRoomKitchen, 51, 232, 79},
	{kRoomCellar, 51, 264, 100},
	{kRoomPanelledHall, 51, 236, 93},
	{kRoomPanelledHall, 53, 62, 105},
	{kRoomBedroom, 51, 241, 95},
	{kRoomSecretRoom, 51, 251, 112}
};

static const char *exitName(int room, int code) {
	if ((code < 50 || code > 53) && (code < 60 || code > 64) &&
	    !(room == kRoomPlantHall && code == 41))
		return nullptr;
	if ((room == kRoomPanelledHall && code == 53) || (room == kRoomMaze && code < 60))
		return nullptr; // Hidden panel or solid maze wall.
	if (room == kRoomLiftHall && (code == 50 || code == 60))
		return "Automatic lift";
	return code < 60 ? "Closed door" : "Exit";
}

bool Grandad1Game::canShowHotspots() const {
	return !_titleMode && _introTick != 2 && !_fatalMode && !_endingMode && (_panel == kWalking || _panel == kMenu) &&
	       _message.empty() &&
	       (_state.currentRoom != kRoomMaze || _state.darkRoomLightOn);
}

static bool showLabel(const State &state, const RoomHotspotLabel &label) {
	if (label.room != state.currentRoom)
		return false;
	// Keep the digging spot hidden until Grandad has a trowel.
	return label.room != kRoomBackGarden || label.codes[0] != 8 || state.inventory.contains(kItemTrowel);
}

const char *Grandad1Game::activeTargetName() const {
	if (!canShowHotspots())
		return nullptr;

	// Read the live grid in case LOOK changed the room.
	const byte code = _state.hotspotAt(_state.cursorGridX, _state.cursorGridY);
	if (!code)
		return nullptr;
	for (uint i = 0; i < ARRAYSIZE(kRoomLabels); ++i) {
		const RoomHotspotLabel &label = kRoomLabels[i];
		if (!showLabel(_state, label))
			continue;
		for (uint c = 0; c < ARRAYSIZE(label.codes); ++c) {
			if (label.codes[c] == code)
				return label.name;
		}
	}
	return exitName(_state.currentRoom, code);
}

struct ReachableCells {
	Common::Point cells[kGridWidth * kGridHeight];
	uint count;
	bool codes[256];
};

static void findReachableCells(const State &state, ReachableCells &reachable) {
	const int startX = state.cursorGridX;
	const int startY = state.cursorGridY;
	if (!state.hotspotAt(startX, startY))
		return;

	// Mark cells on insertion so the queue holds each position at most once.
	bool visited[kGridWidth][kGridHeight] = {};
	visited[startX][startY] = true;
	reachable.cells[reachable.count++] = Common::Point(startX, startY);
	const int dx[] = {-1, 1, 0, 0};
	const int dy[] = {0, 0, -1, 1};
	for (uint head = 0; head < reachable.count; ++head) {
		const Common::Point &p = reachable.cells[head];
		reachable.codes[state.hotspotAt(p.x, p.y)] = true;
		for (uint d = 0; d < ARRAYSIZE(dx); ++d) {
			const int x = p.x + dx[d];
			const int y = p.y + dy[d];
			if (!state.hotspotAt(x, y) || visited[x][y])
				continue;
			visited[x][y] = true;
			reachable.cells[reachable.count++] = Common::Point(x, y);
		}
	}
}

static Common::Point exitPosition(const State &state, const ReachableCells &reachable, int code) {
	for (uint i = 0; i < ARRAYSIZE(kRoomDoors); ++i) {
		const RoomDoorPosition &door = kRoomDoors[i];
		if (door.room == state.currentRoom && (door.closedCode == code || door.closedCode + 10 == code))
			return Common::Point(door.x, door.y);
	}

	// Centre other markers over all reachable approaches to this exit.
	int sumX = 0, sumY = 0, count = 0;
	for (uint i = 0; i < reachable.count; ++i) {
		const Common::Point &p = reachable.cells[i];
		if (state.hotspotAt(p.x, p.y) != code)
			continue;
		sumX += spriteScreenX(p.x, p.y) + 16;
		sumY += spriteScreenY(p.y) + 24;
		++count;
	}
	return count ? Common::Point(sumX / count, sumY / count) : Common::Point(-1, -1);
}

void Grandad1Game::getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) const {
	// The verb menu retains the active target name but hides the overlay.
	if (_panel == kMenu || !canShowHotspots())
		return;

	ReachableCells reachable = {};
	findReachableCells(_state, reachable);
	for (uint i = 0; i < ARRAYSIZE(kRoomLabels); ++i) {
		const RoomHotspotLabel &label = kRoomLabels[i];
		if (!showLabel(_state, label))
			continue;
		for (uint c = 0; c < ARRAYSIZE(label.codes); ++c) {
			if (!reachable.codes[label.codes[c]])
				continue;
			const bool npc = (label.room == kRoomFrontGarden && label.codes[0] == 8) ||
			                 (label.room == kRoomBackGarden && label.codes[0] == 20) ||
			                 (label.room == kRoomToilet && label.codes[0] == 6);
			hotspots.push_back(Graphics::HotspotInfo(Common::Point(label.x, label.y), Common::U32String(label.name),
				npc ? Graphics::kHotspotNPC : Graphics::kHotspotObject));
			break;
		}
	}

	for (int code = 41; code <= 64; ++code) {
		const char *name = exitName(_state.currentRoom, code);
		if (!reachable.codes[code] || !name)
			continue;
		const Common::Point pos = exitPosition(_state, reachable, code);
		if (pos.x >= 0 && pos.x < 320 && pos.y >= 0 && pos.y < 164)
			hotspots.push_back(Graphics::HotspotInfo(pos, Common::U32String(name), Graphics::kHotspotExit));
	}
}

} // namespace Grandad1

} // namespace Stos
