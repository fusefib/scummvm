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

#include "stos/persee/translation.h"

#include "common/endian.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/stream.h"
#include "common/util.h"

namespace Stos {

namespace Persee {

static const struct {
	uint16 unicode;
	byte glyph;
} kExtraGlyphs[] = {
	{0x00c4, 0x8e}, {0x00d6, 0x99}, {0x00dc, 0x9a},
	{0x00e4, 0x84}, {0x00f6, 0x94}, {0x00fc, 0x81}, {0x00df, 0x9e}
};

bool textGlyph(uint32 unicode, byte &glyph) {
	if (unicode >= 32 && unicode <= 122) {
		glyph = (byte)unicode;
		return true;
	}
	for (uint i = 0; i < ARRAYSIZE(kExtraGlyphs); ++i) {
		if (unicode == kExtraGlyphs[i].unicode) {
			glyph = kExtraGlyphs[i].glyph;
			return true;
		}
	}
	return false;
}

static bool validGlyph(byte glyph) {
	if (glyph >= 32 && glyph <= 122)
		return true;
	for (uint i = 0; i < ARRAYSIZE(kExtraGlyphs); ++i)
		if (glyph == kExtraGlyphs[i].glyph)
			return true;
	return false;
}

struct Section {
	Common::String code;
	uint32 offset;
	uint32 size;
};

// PST2 stores contiguous sections keyed by two-letter language codes.
static bool readDirectory(Common::SeekableReadStream &stream, Common::Array<Section> &sections) {
	const int64 size = stream.size();
	byte header[6];
	if (size < 6 || size > 4 * 1024 * 1024 || !stream.seek(0) ||
	    stream.read(header, sizeof(header)) != sizeof(header) || memcmp(header, "PST2", 4))
		return false;

	const uint count = READ_BE_UINT16(header + 4);
	uint32 next = 6 + 10 * count;
	if (!count || count > 26 * 26 || next > size)
		return false;

	bool seen[26 * 26] = {};
	for (uint i = 0; i < count; ++i) {
		byte record[10];
		if (stream.read(record, sizeof(record)) != sizeof(record) ||
		    record[0] < 'a' || record[0] > 'z' || record[1] < 'a' || record[1] > 'z')
			return false;
		Section section;
		section.code = Common::String((const char *)record, 2);
		section.offset = READ_BE_UINT32(record + 2);
		section.size = READ_BE_UINT32(record + 6);
		const uint index = (record[0] - 'a') * 26 + record[1] - 'a';
		if (seen[index] || section.offset != next || section.size < 9 || section.size > size - next)
			return false;
		seen[index] = true;
		sections.push_back(section);
		next += section.size;
	}
	return next == size && !stream.err();
}

Common::StringArray Translation::languages(const Common::FSNode &directory) {
	Common::StringArray result;
	Common::Array<Section> sections;
	Common::File file;
	const Common::FSNode node = directory.getChild("persee.dat");
	if (!node.isReadable() || node.isDirectory() || !file.open(node) || !readDirectory(file, sections))
		return result;
	for (uint i = 0; i < sections.size(); ++i)
		result.push_back(sections[i].code);
	return result;
}

bool Translation::load(Common::SeekableReadStream &stream, const Common::String &code) {
	Common::Array<Section> sections;
	if (!readDirectory(stream, sections))
		return false;
	uint index = 0;
	while (index < sections.size() && sections[index].code != code)
		++index;
	if (index == sections.size() || !stream.seek(sections[index].offset))
		return false;

	Common::Array<byte> bytes(sections[index].size);
	if (stream.read(bytes.data(), bytes.size()) != bytes.size() || stream.err())
		return false;

	const uint count = READ_BE_UINT16(bytes.data());
	uint pos = 2;
	if (!count || count > (bytes.size() - pos) / 7)
		return false;
	const byte *previous = nullptr;
	for (uint i = 0; i < count; ++i) {
		if (bytes.size() - pos < 7)
			return false;
		const byte *record = bytes.data() + pos;
		const uint16 line = READ_BE_UINT16(record + 1);
		const uint length = READ_BE_UINT16(record + 5);
		pos += 7;
		if (record[0] > kIntroText || !line || length > bytes.size() - pos)
			return false;

		// Big-endian fields sort by program, line, then ordinal.
		if (previous && memcmp(previous, record, 5) >= 0)
			return false;
		previous = record;
		for (uint j = 0; j < length; ++j)
			if (!validGlyph(bytes[pos + j]))
				return false;
		pos += length;
	}
	if (pos != bytes.size())
		return false;
	_data.swap(bytes);
	_languageCode = code;
	return true;
}

Translation::Reader::Reader(const Translation *translation) : _next(nullptr), _end(nullptr) {
	if (translation && !translation->_data.empty()) {
		_next = translation->_data.data() + 2;
		_end = translation->_data.end();
	}
}

uint16 Translation::Reader::line() const {
	return atEnd() ? 0 : READ_BE_UINT16(_next + 1);
}

bool Translation::Reader::replace(uint16 number, uint16 ordinal, Common::String &text, byte program) {
	if (atEnd() || _next[0] != program || line() != number || READ_BE_UINT16(_next + 3) != ordinal)
		return false;
	const uint length = READ_BE_UINT16(_next + 5);
	text = Common::String((const char *)_next + 7, length);
	_next += 7 + length;
	return true;
}

} // namespace Persee

} // namespace Stos
