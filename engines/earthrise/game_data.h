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

#ifndef EARTHRISE_GAME_DATA_H
#define EARTHRISE_GAME_DATA_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Earthrise {

// Only the reference English DOS data has verified mappings. This identity
// selects data locations, not graphics support or gameplay behavior.
enum GameDataProfile {
	kGameDataDosEnglish
};

// Shared resident identities precede overlay-owned identities in native module
// and numeric room order. These keys are independent of text bytes/lengths.
enum GameTextId {
	kTextInvalid = -1, // Unselected cells in conditional text tables.

#define GAME_TEXT(id, module, offset, exactLength) id,
#include "earthrise/game_text_entries.inc"
#undef GAME_TEXT
};

// Resident archive/image classifiers for the reference DOS data. Room numbers
// are stable loading identities, independent of native code ownership. Missing
// hallway overlays return null.
// Ordinary image names keep the ROOM<n> fallback.
struct HallwayOverlayContract {
	const char *resourceName;
	int16 xPacked;
	int16 y;
};

// Reference-profile archive for a resource-owning room, independent of its
// native code overlay. Unknown rooms return null; shared VOLUMEX is separate.
const char *roomResourceArchive(uint16 room);
Common::String resourceNameForRoom(uint16 room, const HallwayOverlayContract *&hallway);

// Resource prefix followed by an unpadded decimal frame index.
Common::String numberedResourceName(const char *prefix, uint16 index);

class GameTextCatalog {
public:
	bool load(GameDataProfile profile);

	// Bad records fail when reached. An exact-length mismatch leaves the
	// decoded bytes available, as in the original text reader.
	bool read(GameTextId id, Common::Array<byte> &text) const;
	bool read(GameTextId id, Common::String &text) const;

private:
	bool findRecord(GameTextId id, const byte *&record) const;
	Common::Array<byte> _records;
	Common::Array<uint32> _offsets;
};

} // End of namespace Earthrise

#endif // EARTHRISE_GAME_DATA_H
