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

#ifndef SLICKROCK_STATE_H
#define SLICKROCK_STATE_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"

namespace Common {
class Serializer;
}

namespace SlickRock {

class SlickRockEngine;
struct Cue;

class State {
public:
	explicit State(SlickRockEngine &engine);
	void load(uint16 id, uint16 scene);
	void unload(uint16 scene);
	uint32 handle(const Common::String &port, const Common::String &command, const Cue &cue);
	bool tick(uint32 now);
	bool syncDesk(Common::Serializer &s);

	int32 value(const Common::String &name) const;
	Common::String fetch(const Common::String &name) const;

private:
	friend class CongoSave;

	struct Value {
		Value() : number(0) {}
		int32 number;
		Common::String text;
	};

	struct Variable {
		Variable();
		void initArray(const Common::String &text);
		int32 mapped() const;
		void step(uint32 delta);
		void store();

		Common::String name;
		uint16 scene;
		int32 minimum, maximum;
		bool isRandom, reflect, wrap, backwards, isString;
		const char *option;
		Common::Array<byte> order;
		Common::Array<Value> elements;
		int16 index;
		Value current;
	};

	struct Timer {
		Timer();
		void set(int32 duration, bool repeat);
		bool due(uint32 now) const;

		Common::String name;
		uint16 scene;
		int32 interval;
		uint32 deadline, remaining;
		bool periodic, armed;
		Common::SharedPtr<Cue> ret;
	};

	Variable *lookup(const Common::String &name) const;
	void declare(const Common::String &name, const Cue &cue);
	void randomize(Variable &v);
	int32 draw(int32 first, int32 last);
	void shuffle(Variable &v, int32 first, int32 last);
	uint32 timer(const Common::String &command, const Cue &cue);

	SlickRockEngine &_engine;
	// Reading an array element also updates the variable's scalar cache.
	mutable Common::Array<Variable> _variables;
	Common::Array<Timer> _timers;
	uint32 _seed, _lastTick;
};

} // End of namespace SlickRock

#endif // SLICKROCK_STATE_H
