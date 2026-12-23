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

#include "slickrock/congo/mac/resources.h"

#include "common/endian.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/textconsole.h"

namespace SlickRock {
namespace CongoMac {

bool Resources::open() {
	// CODE 1 opens these forks in order. The most recent one wins
	// when several files define the same type and ID.
	static const char *const names[] = {
		"Congo\xe2\x84\xa2", "OpeningReses", "CursorReses", "InventReses",
		"JungleReses", "Zinj1Reses", "Zinj2Reses", "Mines1Reses",
		"Mines21Reses", "Mines22Reses", "Mines3Reses", "EndGameReses",
		"FileAccReses", "Gadgets Reses", "ImgLib Reses", "Mini Reses",
		"PDAReses", "SatMapReses", "VisReses", "ControlPanel Resource",
		"drum resources", "CONGO sfx", "CONGO smksprit sfx", "CONGO voice sfx"
	};
	for (uint i = 0; i < ARRAYSIZE(names); ++i) {
		if (!_files[i].open(Common::Path(names[i])) || !_files[i].hasResFork()) {
			warning("Cannot open Congo resource fork %s", names[i]);
			return false;
		}
	}

	Common::ScopedPtr<Common::SeekableReadStream> tables(_files[0].getResource(MKTAG('D', 'A', 'T', 'A'), 0));
	return tables && readTables(*tables);
}

Common::SeekableReadStream *Resources::get(uint32 type, uint16 id) {
	for (int i = ARRAYSIZE(_files) - 1; i >= 0; --i) {
		Common::SeekableReadStream *stream = _files[i].getResource(type, id);
		if (stream)
			return stream;
	}
	return nullptr;
}

uint16 Resources::spriteSound(const Common::String &name) {
	// Only CONGO smksprit sfx pairs samples with movie names.
	return _files[22].getResID(MKTAG('s', 'n', 'd', ' '), name);
}

// The room records hold 8.3 names inline. Other tables point to
// names in the same DATA block using offsets relative to A5.
Common::String movieName(const byte *field) {
	const char *name = (const char *)field;
	return Common::String(name, Common::strnlen(name, 12));
}

Common::String Resources::lookupMovie(uint offset) const {
	const uint32 pos = READ_BE_UINT32(data(offset));
	return pos && pos < 0x10000 ? movieName(data(pos)) : Common::String();
}

// The third block of DATA 0 in version 1.0 holds the room and movie
// tables. Offsets in those tables are relative to the A5 data area.
bool Resources::readTables(Common::SeekableReadStream &stream) {
	if (stream.size() != 68741 || !stream.seek(4829) || stream.readUint32BE() != 40)
		return false;

	_data.resize(69546);
	memset(_data.begin(), 0, _data.size());
	uint pos = 40;
	while (!stream.eos() && !stream.err()) {
		const byte op = stream.readByte();
		if (!op)
			return pos == _data.size() && !stream.eos() && !stream.err() &&
				READ_BE_UINT16(data(0xb0f2)) == 1000 && READ_BE_UINT16(data(0x9cb4)) == 2010;

		uint count;
		if (op >= 128)
			count = op - 127;
		else if (op >= 64)
			count = op - 63;
		else if (op >= 32)
			count = op - 30;
		else if (op >= 16)
			count = op - 15;
		else if (op <= 4)
			count = 8;
		else
			return false;
		if (count > _data.size() - pos)
			return false;

		byte *dst = &_data[pos];
		if (op >= 128) {
			if (stream.read(dst, count) != count)
				return false;
		} else if (op < 64 && op >= 16) {
			memset(dst, op >= 32 ? stream.readByte() : 0xff, count);
		} else if (op <= 2) {
			memset(dst + 4, 0xff, 3 - op);
			stream.read(dst + 7 - op, op + 1);
		} else if (op <= 4) {
			// Jump table records precede the game data.
			stream.skip(op);
		}
		pos += count;
	}
	return false;
}

} // End of namespace CongoMac
} // End of namespace SlickRock
