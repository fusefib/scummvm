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

#ifndef SLICKROCK_CONGO_MAC_RESOURCES_H
#define SLICKROCK_CONGO_MAC_RESOURCES_H

#include "common/array.h"
#include "common/macresman.h"
#include "common/str.h"

namespace SlickRock {
namespace CongoMac {

class Resources {
public:
	bool open();
	Common::SeekableReadStream *get(uint32 type, uint16 id);
	uint16 spriteSound(const Common::String &name);
	const byte *data(uint offset) const { return &_data[offset]; }
	Common::String lookupMovie(uint offset) const;

private:
	Common::MacResManager _files[24];
	Common::Array<byte> _data;
	bool readTables(Common::SeekableReadStream &stream);
};

Common::String movieName(const byte *field);

} // End of namespace CongoMac
} // End of namespace SlickRock

#endif // SLICKROCK_CONGO_MAC_RESOURCES_H
