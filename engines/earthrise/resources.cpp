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

#include "earthrise/resources.h"

#include "common/endian.h"
#include "common/file.h"
#include "common/path.h"
#include "common/textconsole.h"
#include "common/util.h"

namespace Earthrise {

namespace {

static const uint32 kBankSize = 0x2000;
static const uint32 kPackedLineBytes = 160;
static const byte kTransparent = 0xFF;
static const uint kWDSIndexRecordSize = 6;
static const uint kWDSResponseRecordSize = 19;
static const byte kWDSTextShift = 0x61;
static const byte kWDSTextTerminator = 0x84;

bool appendRun(Common::Array<byte> &output, byte value, uint count) {
	if (output.size() + count > kRoomPlaneSize)
		return false;
	if (output.empty())
		output.reserve(kRoomPlaneSize);
	output.resize(output.size() + count, value);
	return true;
}

} // End of anonymous namespace

void FontPageData::drawGlyph(byte *dst, byte glyph, byte foreground, byte background) const {
	const byte *bits = glyph < kFontGlyphCount && rows.size() == kFontGlyphCount * kFontGlyphRows
			? rows.begin() + glyph * kFontGlyphRows : nullptr;
	for (uint y = 0; y < kFontGlyphRows; ++y) {
		const byte mask = bits ? bits[y] : 0;
		for (uint x = 0; x < 8; ++x)
			dst[y * kScreenWidth + x] = mask & (0x80 >> x) ? foreground : background;
	}
}

bool ResourceManager::readWholeFile(const Common::String &name, Common::Array<byte> &data) const {
	Common::File file;
	if (!file.open(Common::Path(name))) {
		warning("Earthrise: could not open %s", name.c_str());
		return false;
	}
	if (file.size() < 0 || (uint64)file.size() > 1024 * 1024) {
		warning("Earthrise: implausible file size for %s", name.c_str());
		return false;
	}
	data.resize((uint)file.size());
	return data.empty() || file.read(&data[0], data.size()) == data.size();
}

byte RoomData::attributeAt(uint16 x, uint16 y) const {
	if (x >= kScreenWidth || y >= kScreenHeight || attributes.size() != kRoomPlaneSize)
		return 0xFF;
	const uint32 offset = (y & 3) * kBankSize + (y >> 2) * kPackedLineBytes + (x >> 1);
	return attributes[offset];
}

byte RoomData::priorityAt(uint16 x, uint16 y) const {
	return attributeAt(x, y) >> 4;
}

bool ResourceManager::readIndexedChunk(const Common::String &indexName, const Common::String &dataName,
									   const Common::String &resourceName, Common::Array<byte> &chunk) const {
	const Common::Array<byte> *cached = nullptr;
	for (uint index = 0; index < _indexCache.size(); ++index) {
		if (_indexCache[index].name == indexName) {
			cached = &_indexCache[index].records;
			break;
		}
	}

	Common::File indexFile;
	Common::Array<byte> records;
	int64 indexSize = 0;
	bool cacheable = false;
	if (!cached) {
		if (!indexFile.open(Common::Path(indexName))) {
			warning("Earthrise: could not open index %s", indexName.c_str());
			return false;
		}
		indexSize = indexFile.size();
		if (indexSize < 15 || indexSize % 15 != 0) {
			warning("Earthrise: malformed 15-byte index %s", indexName.c_str());
			return false;
		}
		// Skip the index sentinel. A failed seek leaves this lookup uncached.
		cacheable = indexFile.seek(15) && (uint64)(indexSize - 15) <= 0xFFFFFFFFU;
		if (cacheable)
			records.resize((uint)(indexSize - 15));
	}

	const char *name = resourceName.c_str();
	const uint length = strlen(name);
	uint32 foundOffset = 0;
	uint16 foundSize = 0;
	bool haveEntry = false;
	uint recordOffset = 0;
	while (cached ? recordOffset < cached->size() : indexFile.pos() + 15 <= indexSize) {
		byte buffer[15];
		const byte *record;
		if (cached) {
			record = &(*cached)[recordOffset];
		} else {
			byte *destination = cacheable ? &records[recordOffset] : buffer;
			if (indexFile.read(destination, sizeof(buffer)) != sizeof(buffer))
				return false;
			record = destination;
		}
		recordOffset += 15;
		const byte nameLength = record[0];
		if (nameLength > 8)
			return false;
		if (length <= nameLength && !scumm_strnicmp(name, (const char *)record + 1, nameLength)) {
			foundOffset = READ_LE_UINT32(record + 9);
			foundSize = READ_LE_UINT16(record + 13);
			haveEntry = true;
			break;
		}
	}

	if (!haveEntry) {
		warning("Earthrise: resource %s was not found in %s", resourceName.c_str(), indexName.c_str());
		return false;
	}

	Common::File dataFile;
	if (!dataFile.open(Common::Path(dataName))) {
		warning("Earthrise: could not open data file %s", dataName.c_str());
		return false;
	}
	if ((uint64)foundOffset + foundSize > (uint64)dataFile.size()) {
		warning("Earthrise: %s extends beyond %s", resourceName.c_str(), dataName.c_str());
		return false;
	}
	if (!dataFile.seek(foundOffset))
		return false;
	chunk.resize(foundSize);
	if (foundSize && dataFile.read(&chunk[0], foundSize) != foundSize)
		return false;

	// An unreadable unused tail must not change this completed payload read.
	if (cacheable) {
		const uint remaining = records.size() - recordOffset;
		if (!remaining || indexFile.read(&records[recordOffset], remaining) == remaining) {
			_indexCache.push_back(IndexData());
			_indexCache.back().name = indexName;
			_indexCache.back().records.swap(records);
		}
	}
	return true;
}

bool ResourceManager::unmoosh(const Common::Array<byte> &source, Common::Array<byte> &output) {
	uint32 bits = 0;
	uint available = 0;
	uint pos = 0;
	Common::Array<uint32> starts;
	uint codeWidth = 9;
	output.clear();

	for (;;) {
		while (available < codeWidth) {
			if (pos == source.size())
				return false;
			bits |= (uint32)source[pos++] << available;
			available += 8;
		}
		const uint32 code = bits & ((1UL << codeWidth) - 1);
		bits >>= codeWidth;
		available -= codeWidth;

		if (code == 0x100) {
			if (++codeWidth > 16)
				return false;
			continue;
		}
		if (code == 0x101) {
			starts.resize(0);
			codeWidth = 9;
			continue;
		}
		if (code == 0x102)
			return true;

		starts.push_back(output.size());
		uint32 offset = 0, length = 1;
		if (code >= 0x103) {
			// A dictionary phrase includes the first byte of the next phrase,
			// which may be the one we're about to emit.
			const uint32 index = code - 0x103;
			if (index + 1 >= starts.size())
				return false;
			offset = starts[index];
			length = starts[index + 1] - offset + 1;
		}

		if (output.size() + length > 1024 * 1024)
			return false;
		if (code < 0x100) {
			output.push_back((byte)code);
		} else {
			// Next-code phrases overlap the new output; read before growing it.
			for (uint32 i = 0; i < length; ++i) {
				const byte value = output[offset + i];
				output.push_back(value);
			}
		}
	}
}

bool ResourceManager::decodeRoomRLE(const Common::Array<byte> &source, uint32 start,
									Common::Array<byte> &bitmap, Common::Array<byte> &attributes) {
	bitmap.clear();
	attributes.resize(0);
	Common::Array<byte> *plane = &bitmap;

	for (uint32 pos = start; pos < source.size() && pos + 1 < source.size(); pos += 2) {
		const byte count = source[pos];
		const byte value = source[pos + 1];
		if (!count) {
			if (plane == &bitmap) {
				plane = &attributes;
				continue;
			}
			return bitmap.size() == kRoomPlaneSize && attributes.size() == kRoomPlaneSize;
		}
		if (!appendRun(*plane, value, count))
			return false;
	}
	return false;
}

bool ResourceManager::unpackRoomBitmap(const Common::Array<byte> &packed,
		Common::Array<byte> &pixels, const byte *lowColorMap) {
	if (packed.size() != kRoomPlaneSize)
		return false;
	// Every supported room maps to the four CGA colors. Reject malformed
	// maps here instead of letting invalid canonical colors affect adjacent
	// pixels during a later native-style display publication.
	if (lowColorMap) {
		for (uint color = 0; color < 16; ++color)
			if (lowColorMap[color] > 3)
				return false;
	}
	pixels.resize(kScreenWidth * kScreenHeight);

	for (uint y = 0; y < kScreenHeight; ++y) {
		const uint32 sourceLine = (y & 3) * kBankSize + (y >> 2) * kPackedLineBytes;
		if (sourceLine + kPackedLineBytes > packed.size())
			return false;
		for (uint xByte = 0; xByte < kPackedLineBytes; ++xByte) {
			const byte value = packed[sourceLine + xByte];
			const uint target = y * kScreenWidth + xByte * 2;
			// GRAPHICS:0B0C..0B24 maps only the bitmap plane. The
			// attribute plane retains its original priority/special bits.
			pixels[target] = lowColorMap ? lowColorMap[value >> 4] + 5 : value >> 4;
			pixels[target + 1] = lowColorMap ? lowColorMap[value & 0x0F] + 5 : value & 0x0F;
		}
	}
	return true;
}

bool ResourceManager::loadRoom(const Common::String &volume, const Common::String &roomName, RoomData &room) const {
	Common::Array<byte> compressed;
	if (!readIndexedChunk(volume + ".RMI", volume + ".RMG", roomName, compressed))
		return false;

	Common::Array<byte> expanded;
	if (!unmoosh(compressed, expanded) || expanded.size() < 16) {
		warning("Earthrise: failed to unmoosh room %s", roomName.c_str());
		return false;
	}
	Common::Array<byte> bitmap;
	if (!decodeRoomRLE(expanded, 16, bitmap, room.attributes)) {
		warning("Earthrise: failed to decode room RLE for %s", roomName.c_str());
		return false;
	}
	return unpackRoomBitmap(bitmap, room.pixels, isCga() ? expanded.data() : nullptr);
}

bool ResourceManager::decodeIcon(const Common::String &name, const Common::Array<byte> &chunk,
		IconData &icon, GraphicsProfile profile) {
	if (chunk.size() < 16 || chunk.size() > 0xFFFF ||
		READ_BE_UINT16(&chunk[0]) != (uint16)chunk.size() || chunk[2] != 2)
		return false;

	icon.x = chunk[3] * 2;
	icon.y = chunk[4];
	icon.width = chunk[5] * 2;
	icon.height = chunk[6];
	icon.variant = chunk[7];
	if (!icon.width || !icon.height)
		return false;
	icon.pixels.resize(0);
	icon.pixels.resize(icon.width * icon.height, kTransparent);

	uint row = 0;
	uint x = 0;
	uint32 pos = 15;
	bool ended = false;
	// TOPSUBS:00C8..00E2 passes attribute images through unchanged.
	// Header byte 7 is both variant metadata and the color 0/1 map pair.
	bool convertColor = Earthrise::isCga(profile);
	if (convertColor) {
		Common::String upperName = name;
		upperName.toUppercase();
		convertColor = !upperName.contains("ATR");
	}
	while (pos < chunk.size()) {
		const byte command = chunk[pos++];
		if (command == 0) {
			ended = true;
			break;
		}
		if (command == 1) {
			++row;
			x = 0;
			continue;
		}
		if (command == 2) {
			if (pos >= chunk.size())
				return false;
			x += chunk[pos++];
			if (x > icon.width)
				return false;
			continue;
		}

		uint count = command >> 4;
		if (!count)
			count = 256; // Verified 8-bit do/while counter behavior in the DOS decoder.
		byte color = command & 0x0F;
		if (convertColor) {
			// GRAPHICS:0A43..0A92 selects the high nibble for even
			// colors, then retains two bits and adds the canonical bias.
			const byte pair = chunk[7 + color / 2];
			color = (((color & 1) ? pair : pair >> 4) & 3) + 5;
		}
		if (row >= icon.height || x + count > icon.width)
			return false;
		for (uint index = 0; index < count; ++index)
			icon.pixels[row * icon.width + x + index] = color;
		x += count;
	}

	if (!ended || (row != icon.height && row + 1 != icon.height)) {
		warning("Earthrise: malformed icon stream %s", name.c_str());
		return false;
	}
	return true;
}

bool ResourceManager::canOpenIconIndex(const Common::String &volume) const {
	// TOPSUBS:0CC7 accepts immediate EOF. Payload and image validation belong
	// to the later indexed load, not this index-availability boundary.
	Common::File file;
	return file.open(Common::Path(volume + ".ICI"));
}

bool ResourceManager::loadIcon(const Common::String &volume, const Common::String &iconName,
		IconData &icon, ImageUsage usage) const {
	const Common::String selectedName = graphicsImageName(_graphicsProfile, volume, iconName, usage);
	Common::Array<byte> compressed;
	if (!readIndexedChunk(volume + ".ICI", volume + ".ICG", selectedName, compressed))
		return false;
	return decodeIcon(selectedName, compressed, icon, _graphicsProfile);
}

bool ResourceManager::loadRoomScript(const Common::String &volume, byte roomNumber, RoomScriptData &room) const {
	Common::File file;
	if (!file.open(Common::Path(volume + ".WDS")))
		return false;
	const int64 fileSize = file.size();
	byte roomCount;
	if (fileSize < 1 || file.read(&roomCount, 1) != 1)
		return false;
	const uint tableEnd = 1 + roomCount * kWDSIndexRecordSize;
	if (tableEnd > fileSize)
		return false;

	for (uint roomIndex = 0; roomIndex < roomCount; ++roomIndex) {
		byte index[kWDSIndexRecordSize];
		if (file.read(index, sizeof(index)) != sizeof(index))
			return false;
		if (index[0] != roomNumber)
			continue;
		const uint16 chunkOffset = READ_BE_UINT16(index + 1);
		const uint16 chunkSize = READ_BE_UINT16(index + 3);
		const byte responseCount = index[5];
		if (chunkOffset < tableEnd || !chunkSize || (uint32)chunkOffset + chunkSize > fileSize)
			return false;
		Common::Array<byte> data(chunkSize);
		if (!file.seek(chunkOffset) || file.read(data.data(), chunkSize) != chunkSize ||
				data[0] != responseCount)
			return false;
		const uint recordsEnd = 1 + responseCount * kWDSResponseRecordSize;
		if (recordsEnd > chunkSize)
			return false;

		RoomScriptData selected;
		selected.responses.resize(responseCount);
		for (uint responseIndex = 0; responseIndex < responseCount; ++responseIndex) {
			const byte *record = data.data() + 1 + responseIndex * kWDSResponseRecordSize;
			RoomResponseData &response = selected.responses[responseIndex];
			response.type = record[16];
			const uint16 textOffset = READ_BE_UINT16(record + 17);
			if (response.type < kResponseWordGroup || response.type > kResponseProximity ||
					textOffset < recordsEnd || textOffset >= chunkSize)
				return false;
			for (uint word = 0; word < kResponseWordSlots; ++word)
				response.words[word] = READ_BE_UINT16(record + word * 2);

			const byte *start = data.data() + textOffset;
			const byte *end = static_cast<const byte *>(memchr(start, kWDSTextTerminator, chunkSize - textOffset));
			if (!end)
				return false;
			response.text.resize(end - start);
			for (uint i = 0; i < response.text.size(); ++i) {
				const byte decoded = start[i] - kWDSTextShift;
				response.text[i] = decoded == '\r' ? '\n' : decoded;
			}
		}

		room.responses.swap(selected.responses);
		return true;
	}
	return false;
}

bool ResourceManager::loadVocabulary(Common::Array<VocabularyWordData> &words) const {
	Common::Array<byte> data;
	if (!readWholeFile("VOLUME0.VCB", data))
		return false;

	words.clear();
	uint pos = 0;
	uint16 code = 0;
	while (pos < data.size()) {
		const uint length = data[pos++];
		if (pos + length > data.size())
			return false;
		const bool alias = length && ((byte)(data[pos] - 6) == (byte)'!');
		if (!alias)
			++code;
		else if (!code)
			return false;

		words.push_back(VocabularyWordData());
		VocabularyWordData &word = words.back();
		word.code = code;
		const uint start = alias ? 1 : 0;
		word.length = MIN<uint>(length - start, sizeof(word.text));
		for (uint i = 0; i < word.length; ++i)
			word.text[i] = data[pos + start + i] - 6;
		pos += length;
	}
	return true;
}

bool ResourceManager::loadFontPage(uint page, FontPageData &font) const {
	const char *name = nullptr;
	switch (page) {
	case 1:
		name = "VOLUME0.CS1";
		break;
	case 2:
		name = "VOLUME0.CS2";
		break;
	case 3:
		name = "VOLUME0.CS3";
		break;
	default:
		return false;
	}

	Common::Array<byte> data;
	if (!readWholeFile(name, data) || data.size() != kFontGlyphCount * kFontGlyphRows)
		return false;
	for (uint i = 0; i < data.size(); ++i)
		data[i] = (data[i] >> 4) | (data[i] << 4);
	font.rows.swap(data);
	return true;
}

} // End of namespace Earthrise
