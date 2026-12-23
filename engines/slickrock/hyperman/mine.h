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

#ifndef SLICKROCK_MINE_H
#define SLICKROCK_MINE_H

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"

namespace SlickRock {

class SlickRockEngine;

class Mine {
public:
	Mine() : _scene(0), _z(0), _hit(false) {}
	bool load(SlickRockEngine &engine, uint16 id, uint16 scene);
	void unload(uint16 scene);
	uint32 handle(SlickRockEngine &engine, const Common::String &command);
	int depth() const { return _beam.empty() ? 0x7fff : _z; }
	void draw(SlickRockEngine &engine, byte *pixels, int width, int height) const;

private:
	uint16 _scene;
	int _z;
	bool _hit;
	Common::Rect _viewport;
	Common::String _position;
	Common::Array<byte> _table;
	Common::Array<Common::Point> _beam;

	bool trace(SlickRockEngine &engine);
};

} // End of namespace SlickRock

#endif // SLICKROCK_MINE_H
