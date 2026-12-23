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

#ifndef SLICKROCK_SRF_H
#define SLICKROCK_SRF_H

#include "common/array.h"
#include "common/file.h"
#include "common/str.h"

namespace SlickRock {

class Srf {
public:
	Srf() : _congo(false) {}
	bool open(const Common::Path &file, bool congo);

	// The root is node 1. Zero ends a sibling list and denotes a failed lookup.
	uint16 child(uint16 parent, const Common::String &name) const;
	uint16 first(uint16 id) const;
	uint16 next(uint16 id) const;
	Common::String name(uint16 id) const;
	Common::String type(uint16 id) const;
	Common::String info(uint16 id, const Common::String &key, const Common::String &fallback = Common::String()) const;
	int number(uint16 id, const Common::String &key, int fallback = 0) const;

	// The caller owns the stream and can keep it after the archive closes.
	Common::SeekableReadStream *stream(uint16 id) const;

private:
	struct Node {
		Common::String name, type, info;
		uint32 offset, size;
		uint16 first, next;
	};

	mutable Common::File _file;
	Common::Array<Node> _nodes;
	bool _congo;
};

} // End of namespace SlickRock

#endif // SLICKROCK_SRF_H
