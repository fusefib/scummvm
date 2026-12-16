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

#ifndef VNM_ORPHEO_CURSOR_H
#define VNM_ORPHEO_CURSOR_H

#include "common/macresman.h"
#include "common/platform.h"

namespace VNM {

class Scene;

namespace Orpheo {

class Cursor {
public:
	Cursor(Scene &scene, Common::Platform platform);
	bool set(uint16 id);
	void show(bool visible);

private:
	Scene &_scene;
	const Common::Platform _platform;
	Common::MacResManager _application;
	int _id;
	uint _hideDepth;
	bool _triedApplication;
};

} // End of namespace Orpheo

} // End of namespace VNM

#endif // VNM_ORPHEO_CURSOR_H
