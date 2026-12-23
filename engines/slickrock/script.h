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

#ifndef SLICKROCK_SCRIPT_H
#define SLICKROCK_SCRIPT_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"

namespace Common {
class SeekableReadStream;
}

namespace SlickRock {

class SlickRockEngine;
class State;

struct Cue {
	Cue() : scene(1), target(0) {}
	Cue(const Common::String &port, const Common::String &command);
	bool has(const Common::String &key) const { return text.contains(key); }
	Common::String get(const Common::String &key, const Common::String &fallback = Common::String()) const;
	int32 number(const Common::String &key, int32 fallback = 0) const;
	void expand(const State &state);

	Common::String text;
	uint16 scene;
	uint32 target;
	Common::SharedPtr<Cue> ret;
};

class Script {
public:
	Script(uint16 scene, uint32 serial, Common::SeekableReadStream &stream, bool congo);
	void onLoad(SlickRockEngine &engine) const;
	void receive(SlickRockEngine &engine, uint32 key) const;
	static uint32 key(const Common::String &port, const Common::String &command);

	const uint16 _scene;
	const uint32 _serial;

private:
	struct Handler {
		uint32 key;
		uint line;
	};
	Common::Array<Common::String> _lines;
	Common::Array<Handler> _handlers;

	uint execute(SlickRockEngine &engine, uint line) const;
};

} // End of namespace SlickRock

#endif // SLICKROCK_SCRIPT_H
