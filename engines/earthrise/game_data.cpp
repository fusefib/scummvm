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

#include "common/endian.h"
#include "common/file.h"
#include "common/path.h"
#include "common/textconsole.h"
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

enum TextModule : byte {
	kTextModuleComsubs,
	kTextModuleDeamons,
	kTextModuleGlobals,
	kTextModuleKeyprocs,
	kTextModuleLexicon,
	kTextModuleRoomsubs,
	kTextModuleSolus,
	kTextModuleTopsubs,
	kTextModuleVol0a,
	kTextModuleVol0b,
	kTextModuleVol0c,
	kTextModuleVol0d,
	kTextModuleVol1a,
	kTextModuleVol1b,
	kTextModuleVol1c,
	kTextModuleVol2a,
	kTextModuleVol2b,
	kTextModuleVol3a,
	kTextModuleVol3b,
	kTextModuleVol3c,
	kTextModuleVol3d,
	kTextModuleVol4a,
	kTextModuleVol4b,
	kTextModuleVol4c,
	kTextModuleVol5a,
	kTextModuleVol5b,
	kTextModuleVol6a,
	kTextModuleVol6b,
	kTextModuleVol6c,
	kTextModuleVol6d,
	kTextModuleVol6e
};

struct TextModuleLocation {
	TextModule module;
	bool inOverlay;
	uint32 location; // EXE load-module segment, or absolute SOLUS.OVR file base.
};

struct TextReference {
	uint16 offset; // Module-relative Pascal string location.
	TextModule module;
	// This profile's exact lengths fit in a signed byte; -1 is bounds-only.
	// Aggregate initialization rejects a future entry that exceeds the range.
	int8 exactLength;
};

// Reference English DOS release. Module bases and validation belong to the
// data profile; room decisions and the order of reads belong to the caller.
// Indexed by TextModule. Keep the module IDs alongside the DOS locations.
static const TextModuleLocation kDosEnglishModules[] = {
	{kTextModuleComsubs, false, 0x06B3},
	{kTextModuleDeamons, false, 0x0E0F},
	{kTextModuleGlobals, false, 0x02EA},
	{kTextModuleKeyprocs, false, 0x0B72},
	{kTextModuleLexicon, false, 0x0EBD},
	{kTextModuleRoomsubs, false, 0x013F},
	{kTextModuleSolus, false, 0x0000},
	{kTextModuleTopsubs, false, 0x103F},
	{kTextModuleVol0a, true, 215389},
	{kTextModuleVol0b, true, 149740},
	{kTextModuleVol0c, true, 88860},
	{kTextModuleVol0d, true, 33155},
	{kTextModuleVol1a, true, 205773},
	{kTextModuleVol1b, true, 143109},
	{kTextModuleVol1c, true, 78659},
	{kTextModuleVol2a, true, 192926},
	{kTextModuleVol2b, true, 130890},
	{kTextModuleVol3a, true, 186646},
	{kTextModuleVol3b, true, 119745},
	{kTextModuleVol3c, true, 70976},
	{kTextModuleVol3d, true, 19019},
	{kTextModuleVol4a, true, 173316},
	{kTextModuleVol4b, true, 111322},
	{kTextModuleVol4c, true, 58719},
	{kTextModuleVol5a, true, 162296},
	{kTextModuleVol5b, true, 99991},
	{kTextModuleVol6a, true, 155396},
	{kTextModuleVol6b, true, 93918},
	{kTextModuleVol6c, true, 49825},
	{kTextModuleVol6d, true, 9220},
	{kTextModuleVol6e, true, 4}
};

static const TextReference kDosEnglishText[] = {
#define GAME_TEXT(id, module, offset, exactLength) {offset, module, exactLength},
#include "earthrise/game_text_entries.inc"
#undef GAME_TEXT
};

bool collectText(bool overlay, Common::Array<byte> &records, Common::Array<uint32> &offsets) {
	const char *name = overlay ? "SOLUS.OVR" : "SOLUS.EXE";
	Common::File file;
	if (!file.open(Common::Path(name))) {
		warning("Earthrise: could not open %s for text", name);
		return false;
	}
	const int64 size = file.size();
	if (size < (overlay ? 1 : 0x1C) || size > (overlay ? 4 : 1) * 1024 * 1024)
		return false;
	Common::Array<byte> image((uint)size);
	if (file.read(image.begin(), image.size()) != image.size())
		return false;

	uint32 imageOffset = 0;
	if (!overlay) {
		if (image[0] != 'M' || image[1] != 'Z')
			return false;
		imageOffset = READ_LE_UINT16(&image[8]) * 16U;
		if (imageOffset < 0x1C || imageOffset >= image.size())
			return false;
	}

	for (uint i = 0; i < ARRAYSIZE(kDosEnglishText); ++i) {
		const TextReference &ref = kDosEnglishText[i];
		if (ref.module >= ARRAYSIZE(kDosEnglishModules))
			continue;
		const TextModuleLocation &where = kDosEnglishModules[ref.module];
		if (where.module != ref.module || where.inOverlay != overlay)
			continue;
		const uint32 base = overlay ? where.location : imageOffset + where.location * 16U;
		const uint32 pos = base + ref.offset;
		if (pos >= image.size() || image[pos] > image.size() - pos - 1)
			continue;
		offsets[i] = records.size();
		for (uint j = 0; j <= image[pos]; ++j)
			records.push_back(image[pos + j]);
	}
	return true;
}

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

bool GameTextCatalog::load(GameDataProfile profile) {
	if (profile != kGameDataDosEnglish)
		return false;

	// Leave missing records unindexed so unrelated text remains usable.
	Common::Array<uint32> offsets(ARRAYSIZE(kDosEnglishText), 0xFFFFFFFF);
	Common::Array<byte> records;
	records.reserve(52841); // Size hint for the English Pascal records.
	if (!collectText(false, records, offsets) || !collectText(true, records, offsets))
		return false;
	_records.swap(records);
	_offsets.swap(offsets);
	return true;
}

bool GameTextCatalog::findRecord(GameTextId id, const byte *&record) const {
	record = nullptr;
	if ((uint)id >= _offsets.size() || _offsets[id] >= _records.size())
		return false;
	record = _records.begin() + _offsets[id];
	const int expected = kDosEnglishText[id].exactLength;
	return expected < 0 || *record == expected;
}

bool GameTextCatalog::read(GameTextId id, Common::Array<byte> &text) const {
	const byte *record;
	const bool valid = findRecord(id, record);
	text.clear();
	if (record)
		text.assign(record + 1, record + 1 + *record);
	return valid;
}

bool GameTextCatalog::read(GameTextId id, Common::String &text) const {
	const byte *record;
	if (!findRecord(id, record))
		return false;
	text = Common::String((const char *)record + 1, *record);
	return true;
}

} // End of namespace Earthrise
