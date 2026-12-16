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

#ifndef VNM_INDIAN_CURSOR_H
#define VNM_INDIAN_CURSOR_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/rect.h"

namespace VNM {

class Scene;

namespace Indian {

class Cursor {
public:
	explicit Cursor(Scene &scene);
	bool set(uint16 resource);
	bool setHotspot(int16 x, int16 y);
	void show(bool visible);

private:
	Scene &_scene;
	int32 _resource;
	uint32 _hideDepth;
	Common::Array<byte> _builtIn;
	Common::HashMap<uint16, Common::Point> _hotspots;

	bool install(uint16 resource);
};

} // End of namespace Indian

} // End of namespace VNM

#endif // VNM_INDIAN_CURSOR_H
