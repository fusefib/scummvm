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

#include "earthrise/game_data.h"

#include "common/util.h"

namespace Earthrise {

namespace {

enum HallwayKind : byte {
	kNoHallway,
	kHallwayWestEast,
	kHallwayNorthSouth,
	kHallwayNorthwestSoutheast,
	kHallwaySouthwestNortheast,
	kHallwayRoom129
};

struct RoomArtwork {
	byte room;
	HallwayKind hallway;
	char imageOverride[7]; // Empty uses ROOM<n>. WDS still uses the room number.
};

static const HallwayOverlayContract kDosEnglishHallways[] = {
	{0, 0, 0},
	{"HA-WE", 10, 40},
	{"HA-NS", 10, 40},
	{"HA-NWSE", 10, 40},
	{"HA-SWNE", 10, 40},
	{"HA-SWNE", 10, 25} // Resident COMSUBS placement for ROOM129.
};

// Archive classification includes ROOM147, which has no room routine.
static const int8 kRoomVolumes[] = {
	-1,  0,  0,  0,  0,  0,  0,  0,  1,  1, // 0-9
	 1,  1,  1,  1,  1,  1,  1,  1,  1,  2, // 10-19
	 2,  2,  1,  2,  2,  2,  2,  2,  2,  2, // 20-29
	 2,  2,  4,  4,  5,  4,  4,  4,  1,  1, // 30-39
	 2,  2,  2,  4,  4,  4,  4,  4,  4,  4, // 40-49
	 4,  4,  4,  4,  4,  4,  7,  7, -1,  7, // 50-59
	 7,  7,  7,  7,  0,  0,  7,  7,  7, -1, // 60-69
	 7,  7, -1,  7, -1,  7,  7,  3,  3,  3, // 70-79
	 3,  3,  3,  3,  3,  2,  0, -1,  5, -1, // 80-89
	 5,  5, -1,  5,  5,  5,  5, -1,  5,  5, // 90-99
	 5,  4,  5, -1, -1,  6,  7,  5,  4,  5, // 100-109
	 5,  5,  6,  5,  6,  6,  6,  6,  6,  6, // 110-119
	 6,  6,  5,  6,  6,  6,  6,  6,  6,  6, // 120-129
	 6,  6,  5,  5,  5,  5,  5,  7,  7,  6, // 130-139
	 3,  3,  3,  3,  3, -1,  7,  0,  5,  2, // 140-149
};

// Non-default room pictures and hallway overlays. WDS uses the room number.
static const RoomArtwork kRoomArtwork[] = {
	{32, kHallwayWestEast, "ROOMH2"},
	{33, kHallwayWestEast, "ROOMH1"},
	{34, kHallwayWestEast, "ROOMH1"},
	{37, kHallwayNorthSouth, "ROOMH2"},
	{40, kHallwayNorthSouth, ""},
	{43, kHallwayNorthSouth, "ROOMH1"},
	{44, kHallwayNorthSouth, "ROOMH3"},
	{46, kHallwaySouthwestNortheast, "ROOMH1"},
	{47, kHallwaySouthwestNortheast, "ROOMH3"},
	{49, kHallwayWestEast, "ROOMH1"},
	{50, kHallwayWestEast, ""},
	{51, kHallwayWestEast, "ROOMH3"},
	{53, kHallwayNorthwestSoutheast, "ROOMH1"},
	{54, kHallwayNorthwestSoutheast, "ROOMH3"},
	{60, kHallwayNorthwestSoutheast, "ROOMH1"},
	{61, kHallwayNorthSouth, "ROOMH3"},
	{66, kHallwayNorthSouth, "ROOMH1"},
	{67, kHallwayNorthSouth, "ROOMH3"},
	{68, kHallwayNorthSouth, ""},
	{70, kHallwayWestEast, ""},
	{71, kHallwayWestEast, ""},
	{76, kHallwayWestEast, "ROOMH3"},
	{77, kHallwayNorthwestSoutheast, ""},
	{78, kHallwayNorthwestSoutheast, "ROOMH1"},
	{88, kHallwayWestEast, ""},
	{91, kHallwayWestEast, ""},
	{95, kHallwayWestEast, ""},
	{99, kHallwayNorthSouth, ""},
	{100, kHallwayNorthSouth, ""},
	{102, kHallwayNorthSouth, "ROOMH3"},
	{106, kHallwaySouthwestNortheast, "ROOMH1"},
	{107, kHallwaySouthwestNortheast, "ROOMH3"},
	{108, kNoHallway, "ROOM45"},
	{109, kHallwayWestEast, ""},
	{110, kHallwayWestEast, "ROOMH3"},
	{114, kHallwayNorthwestSoutheast, "ROOMH1"},
	{115, kHallwayNorthwestSoutheast, ""},
	{116, kHallwayNorthwestSoutheast, "ROOMH3"},
	{118, kHallwayNorthSouth, ""},
	{119, kHallwayNorthSouth, ""},
	{120, kHallwayNorthSouth, ""},
	{121, kHallwayNorthSouth, ""},
	{122, kHallwayNorthSouth, ""},
	{123, kHallwayNorthSouth, "ROOMH1"},
	{124, kHallwayNorthSouth, "ROOMH3"},
	{126, kHallwayNorthSouth, ""},
	{127, kHallwayWestEast, "ROOMH3"},
	{128, kHallwaySouthwestNortheast, "ROOMH1"},
	{129, kHallwayRoom129, ""},
	{132, kHallwayNorthwestSoutheast, "ROOMH3"},
	{133, kHallwayNorthwestSoutheast, "ROOMH1"},
	{134, kHallwayWestEast, "ROOMH1"},
	{135, kHallwayWestEast, "ROOMH3"},
	{148, kHallwayWestEast, ""},
};

} // End of anonymous namespace

const char *roomResourceArchive(uint16 room) {
	static const char *const kVolumeArchives[] = {
		"VOLUME0", "VOLUME1", "VOLUME2", "VOLUME3",
		"VOLUME4", "VOLUME5", "VOLUME6", "VOLUME7"
	};
	if (room >= ARRAYSIZE(kRoomVolumes) || kRoomVolumes[room] < 0)
		return nullptr;
	return kVolumeArchives[kRoomVolumes[room]];
}

Common::String numberedResourceName(const char *prefix, uint16 index) {
	return Common::String::format("%s%u", prefix, (uint)index);
}

Common::String resourceNameForRoom(uint16 room, const HallwayOverlayContract *&hallway) {
	hallway = nullptr;
	for (uint i = 0; i < ARRAYSIZE(kRoomArtwork); ++i) {
		const RoomArtwork &art = kRoomArtwork[i];
		if (art.room != room)
			continue;
		if (art.hallway != kNoHallway)
			hallway = &kDosEnglishHallways[art.hallway];
		if (art.imageOverride[0])
			return art.imageOverride;
		break;
	}
	return Common::String::format("ROOM%u", (uint)room);
}

} // End of namespace Earthrise
