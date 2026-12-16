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

#ifndef EARTHRISE_RESOURCES_H
#define EARTHRISE_RESOURCES_H

#include "earthrise/graphics_profile.h"

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Earthrise {

static const uint16 kScreenWidth = 320;
static const uint16 kScreenHeight = 200;
static const uint32 kRoomPlaneSize = 32767;
static const uint kResponseWordSlots = 8;
static const uint kFontGlyphCount = 128;
static const uint kFontGlyphRows = 8;

struct RoomData {
	Common::Array<byte> pixels;     // 320x200 canonical indices: EGA 0..15, CGA 5..8
	Common::Array<byte> attributes; // Original 32767-byte banked attribute plane

	byte attributeAt(uint16 x, uint16 y) const;
	byte priorityAt(uint16 x, uint16 y) const;
};

struct IconData {
	uint16 x;
	uint16 y;
	uint16 width;
	uint16 height;
	byte variant;
	Common::Array<byte> pixels; // width*height; 0xFF means transparent
};

// Native WDS response types; keep the on-disk byte unchanged.
enum RoomResponseType {
	kResponseWordGroup = 1,
	kResponseEitherGroup = 2,
	kResponseSingleWord = 3,
	kResponseProximity = 4
};

struct RoomResponseData {
	uint16 words[kResponseWordSlots];
	byte type;
	Common::Array<byte> text; // Decoded CP437 bytes, CR normalized to LF, no '#'.
};

struct RoomScriptData {
	Common::Array<RoomResponseData> responses;
};

struct VocabularyWordData {
	uint16 code; // One-based canonical parser code.
	byte length;
	byte text[15]; // SETCOM uses the first 15 CP437 bytes after the alias marker.
};

struct FontPageData {
	Common::Array<byte> rows; // 128 glyphs * 8 decoded row bytes.

	void drawGlyph(byte *dst, byte glyph, byte foreground, byte background) const;
};

class ResourceManager {
public:
	ResourceManager() : _graphicsProfile(kGraphicsEga) {}
	GraphicsProfile graphicsProfile() const { return _graphicsProfile; }
	void setGraphicsProfile(GraphicsProfile profile) { _graphicsProfile = profile; }
	bool isCga() const { return Earthrise::isCga(_graphicsProfile); }
	const GraphicsColors &colors() const { return graphicsColors(_graphicsProfile); }

	bool loadRoom(const Common::String &volume, const Common::String &roomName, RoomData &room) const;
	bool loadIcon(const Common::String &volume, const Common::String &iconName, IconData &icon,
			ImageUsage usage = kImageScene) const;
	// INITIALIZE checks availability; later image loads validate the index.
	bool canOpenIconIndex(const Common::String &volume) const;

	// Read the first matching WDS entry; publish only after its responses decode.
	// The responses own their decoded text.
	bool loadRoomScript(const Common::String &volume, byte roomNumber, RoomScriptData &room) const;

	// VCB canonical words/aliases and the verified CS1/CS2/CS3 font pages.
	bool loadVocabulary(Common::Array<VocabularyWordData> &words) const;
	bool loadFontPage(uint page, FontPageData &font) const;

	// These format decoders are public so they can be exercised without
	// distributing original game data.
	static bool unmoosh(const Common::Array<byte> &source, Common::Array<byte> &output);
	static bool decodeRoomRLE(const Common::Array<byte> &source, uint32 start,
							  Common::Array<byte> &bitmap, Common::Array<byte> &attributes);
	static bool unpackRoomBitmap(const Common::Array<byte> &packed, Common::Array<byte> &pixels,
			const byte *lowColorMap = nullptr);
	static bool decodeIcon(const Common::String &name, const Common::Array<byte> &chunk,
						   IconData &icon, GraphicsProfile profile = kGraphicsEga);

private:
	struct IndexData {
		Common::String name;
		Common::Array<byte> records;
	};

	GraphicsProfile _graphicsProfile;
	// Raw index records are immutable for this manager's lifetime.
	// Payload files remain scoped to each request.
	mutable Common::Array<IndexData> _indexCache;

	bool readIndexedChunk(const Common::String &indexName, const Common::String &dataName,
						  const Common::String &resourceName, Common::Array<byte> &chunk) const;
	bool readWholeFile(const Common::String &name, Common::Array<byte> &data) const;
};

} // End of namespace Earthrise

#endif // EARTHRISE_RESOURCES_H
