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

#include "slickrock/state.h"

#include "common/config-manager.h"
#include "common/tokenizer.h"
#include "common/util.h"
#include "slickrock/script.h"
#include "slickrock/slickrock.h"
#include "slickrock/srf.h"

namespace SlickRock {

State::State(SlickRockEngine &engine) : _engine(engine), _seed((uint16)engine.now()), _lastTick(engine.now()) {
}

State::Variable::Variable()
	: scene(0), minimum(0), maximum(100), isRandom(false), reflect(false),
	  wrap(false), backwards(false), isString(false), option(nullptr), index(-1) {
}

State::Timer::Timer() : scene(0), interval(0), deadline(0), remaining(0), periodic(false), armed(false) {
}

// Hyperman can load duplicate names. The first occupied slot wins.
template<class T>
static T *findSlot(Common::Array<T> &slots, const Common::String &name) {
	for (uint i = 0; i < slots.size(); ++i)
		if (slots[i].scene && slots[i].name == name)
			return &slots[i];
	return nullptr;
}

template<class T>
static T &addSlot(Common::Array<T> &slots, const Common::String &name, uint16 scene) {
	uint i = 0;
	while (i < slots.size() && slots[i].scene)
		++i;
	if (i == slots.size())
		slots.push_back(T());
	slots[i].scene = scene;
	slots[i].name = name;
	return slots[i];
}

void State::unload(uint16 scene) {
	for (uint i = 0; i < _variables.size(); ++i)
		if (_variables[i].scene == scene)
			_variables[i] = Variable();
	for (uint i = 0; i < _timers.size(); ++i)
		if (_timers[i].scene == scene)
			_timers[i] = Timer();
}

void State::load(uint16 id, uint16 scene) {
	const Srf &srf = _engine.srf();
	const Common::String name = srf.name(id);
	if (srf.type(id).hasSuffix(".timer")) {
		Timer &t = addSlot(_timers, name, scene);
		t.set(srf.number(id, "Duration"), srf.number(id, "fPeriodic", 1) != 0);
		return;
	}

	Variable &v = addSlot(_variables, name, scene);
	v.minimum = srf.number(id, "Min");
	v.maximum = srf.number(id, "Max", 100);
	v.current.number = srf.number(id, "Value");
	v.wrap = srf.number(id, "fWrap", srf.number(id, "IsWrap")) != 0;
	v.reflect = srf.number(id, "IsReflexive") != 0;
	if (!srf.info(id, "ProfileName").empty())
		v.option = _engine.isCongo() ? "slickrock_transitions" : "slickrock_walking";

	const Common::String range = srf.info(id, "Shuffle");
	const size_t dash = range.find('-');
	if (dash != Common::String::npos) {
		_seed = (uint16)_engine.now();
		shuffle(v, atoi(range.c_str()), atoi(range.c_str() + dash + 1));
	}
	if (srf.number(id, "IsRandom") > 0) {
		v.isRandom = true;
		randomize(v);
		_seed = (uint16)_engine.now();
	}
}

void State::randomize(Variable &v) {
	v.current.number = draw(v.minimum, v.maximum);
	// WORKAROUND: The highest CRT roll can select an unsolvable Bedroom
	// sample or stop the Boxing Ring's Flyer chain. Only limit scalar
	// choices. The activity shuffle has a valid fourth slot.
	if (!_engine.isCongo())
		v.current.number = MIN(v.current.number, v.maximum);
}

int32 State::draw(int32 first, int32 last) {
	// RKSTATE uses the Win16 CRT stream. Congo rounds, while Hyperman
	// truncates an inclusive span and can select one past the upper bound.
	_seed = 214013U * _seed + 2531011U;
	const uint32 sample = (_seed >> 16) & 0x7fff;
	const uint32 span = (uint32)last - first;
	const uint32 product = _engine.isCongo() ? span * sample + 16383 : (span + 1) * sample;
	return (uint32)first + (int32)product / 32767;
}

void State::shuffle(Variable &v, int32 first, int32 last) {
	const uint32 span = (uint32)v.maximum - v.minimum;
	const uint32 highest = _engine.isCongo() ? last : (uint32)last + 1;
	if (!span || span > 256 || first < 0 || first >= last || highest > span)
		return;
	while (v.order.size() <= span)
		v.order.push_back((byte)v.order.size());

	// Only swaps of distinct slots count towards the target.
	for (int left = 2 * (last - first + 1); left;) {
		const int a = draw(first, last);
		const int b = draw(first, last);
		if (a != b) {
			SWAP(v.order[a], v.order[b]);
			--left;
		}
	}
	v.current.number = v.minimum;
}

void State::Variable::initArray(const Common::String &text) {
	// DECLARE overwrites a prefix, leaving the old tail and scalar intact.
	uint i = 0;
	if (isString) {
		size_t pos = text.find('\'');
		while (pos != Common::String::npos) {
			const size_t end = text.find('\'', ++pos);
			if (end == Common::String::npos)
				break;
			if (i == elements.size())
				elements.push_back(Value());
			elements[i++].text = text.substr(pos, end - pos);
			pos = text.find('\'', end + 1);
		}
	} else {
		Common::StringTokenizer tokens(text, " \t\"'{}(),");
		while (!tokens.empty()) {
			if (i == elements.size())
				elements.push_back(Value());
			elements[i++].number = atoi(tokens.nextToken().c_str());
		}
	}
}

void State::declare(const Common::String &name, const Cue &cue) {
	Variable *existing = findSlot(_variables, name);
	Variable &v = existing ? *existing : addSlot(_variables, name, cue.scene);
	const int flags = cue.number("Flag");
	const Common::String text = cue.get("ValZ");
	v.index = -1;
	v.isString = (flags & 4) || text.contains('\'') || v.isString;
	if (text.contains('{')) {
		v.initArray(text);
	} else if (v.isString) {
		if (cue.has("ValZ"))
			v.current.text = text;
	} else if (cue.has("ValL") || cue.has("ValZ")) {
		v.current.number = cue.number("ValL", atoi(text.c_str()));
	}

	if (flags & 4)
		return;

	v.minimum = cue.number("MinL");
	v.maximum = cue.number("MaxL", 100);
	v.isRandom = (flags & 1) != 0;
	v.reflect = (flags & 2) != 0;
	v.wrap = (flags & 16) != 0;
	if (v.isRandom)
		randomize(v);
	if (flags & 8)
		shuffle(v, 0, (uint32)v.maximum - v.minimum);
}

State::Variable *State::lookup(const Common::String &name) const {
	const size_t open = _engine.isCongo() ? name.find('[') : Common::String::npos;
	Variable *v = findSlot(_variables, open == Common::String::npos ? name : name.substr(0, open));
	if (!v)
		return nullptr;

	// Walking and Transitions can change in the ScummVM menu while
	// the root script is still loaded.
	if (v->option)
		v->current.number = ConfMan.getBool(v->option);
	v->index = -1;
	if (open != Common::String::npos) {
		const Common::String sub = name.substr(open + 1, name.find(']', open + 1) - open - 1);
		if (sub.hasPrefix("$")) {
			const Variable *ref = findSlot(_variables, sub.substr(1));
			v->index = ref ? (int16)ref->current.number : 0;
		} else {
			v->index = (int16)atoi(sub.c_str());
		}
		if (v->index >= 0) {
			if ((uint)v->index >= v->elements.size())
				v->elements.resize(v->index + 1);
			v->current = v->elements[v->index];
		}
	}
	return v;
}

int32 State::Variable::mapped() const {
	const uint32 slot = (uint32)current.number - minimum;
	return slot < order.size() ? order[slot] : current.number;
}

int32 State::value(const Common::String &name) const {
	const Variable *v = lookup(name);
	if (!v)
		return 0;
	return _engine.isCongo() ? v->mapped() : v->current.number;
}

Common::String State::fetch(const Common::String &name) const {
	const Variable *v = lookup(name);
	if (!v)
		return Common::String();
	if (v->isString)
		return v->current.text;
	return Common::String::format("%d", _engine.isCongo() ? v->mapped() : v->current.number);
}

void State::Variable::store() {
	if (index >= 0)
		elements[index] = current;
	if (option)
		ConfMan.setBool(option, current.number != 0);
}

void State::Variable::step(uint32 delta) {
	int32 &n = current.number;
	n += reflect && backwards ? 0U - delta : delta;
	if (reflect) {
		if (n < minimum) {
			backwards = false;
			n = MIN(maximum, (int32)(2U * minimum - n));
		}
		if (n > maximum) {
			backwards = true;
			n = MAX(minimum, (int32)(2U * maximum - n));
		}
	} else if (wrap) {
		// Native wrap checks both ends, including exact-width overshoots.
		const int64 width = (int64)maximum - minimum + 1;
		if (width > 0 && n < minimum)
			n = maximum - ((int64)minimum - n) % width + 1;
		if (width > 0 && n > maximum)
			n = minimum + ((int64)n - maximum) % width - 1;
	} else {
		n = MIN(maximum, MAX(minimum, n));
	}
}

uint32 State::handle(const Common::String &port, const Common::String &command, const Cue &cue) {
	if (port == "$state.timer")
		return timer(command, cue);

	const Common::String name = cue.get("VarI", cue.get("ResI"));
	if (name.empty())
		return 0x12;
	if (command == "declare" && _engine.isCongo()) {
		declare(name, cue);
		return 0;
	}

	Variable *v = lookup(name);
	if (!v)
		return 0xa5;

	int32 &n = v->current.number;
	const bool step = command == "inc" || command == "dec";
	const bool compare = command == "==" || command == "!=" || command == "<" ||
						 command == ">" || command == "<=" || command == ">=";
	if (!step && !cue.has("ValL") && !(_engine.isCongo() && cue.has("ValZ")))
		return compare && _engine.isCongo() ? 0x20 : 0x12;
	const int32 operand = step ? 1 : cue.number("ValL", cue.number("ValZ"));
	if (compare) {
		// Hyperman tests the shuffled byte even though FETCH reads the raw value.
		const int32 left = v->mapped();
		int order = (left > operand) - (left < operand);
		if (v->isString)
			order = v->current.text.compareToIgnoreCase(cue.get("ValZ"));
		const bool result = (command == "==" && !order) || (command == "!=" && order) ||
							(command == "<" && order < 0) || (command == ">" && order > 0) ||
							(command == "<=" && order <= 0) || (command == ">=" && order >= 0);
		return result ? 0x10000 : 0;
	}

	if (v->isString) {
		if (command == "+" || command == "-") {
			// Both operators append to the scalar, leaving the array intact.
			v->current.text += cue.get("ValZ");
			return 0;
		}
		if (command != "set")
			return 0x10;
		v->current.text = cue.get("ValZ");
	} else if (command == "set") {
		n = operand;
	} else if (command == "max") {
		v->maximum = operand;
		n = MIN(n, operand);
	} else if (v->isRandom) {
		randomize(*v);
	} else if (step || command == "+" || command == "-") {
		v->step(command == "dec" || command == "-" ? 0U - operand : operand);
	} else if (_engine.isCongo() && (command == "*" || command == "/" || command == "%")) {
		if (command == "*")
			n *= (uint32)operand;
		else if (!operand || (n == (-2147483647 - 1) && operand == -1))
			return 0x10;
		else
			n = command == "/" ? n / operand : n % operand;
		n = MIN(v->maximum, MAX(v->minimum, n));
	} else {
		return 0x10;
	}
	v->store();
	return 0;
}

void State::Timer::set(int32 duration, bool repeat) {
	armed = false;
	periodic = repeat;
	interval = duration;
	remaining = duration;
}

bool State::Timer::due(uint32 now) const {
	return interval > 0 && (int32)(now - deadline) >= 0;
}

uint32 State::timer(const Common::String &command, const Cue &cue) {
	const Common::String name = cue.get("TimI", cue.get("ResI"));
	if (name.empty() && (!_engine.isCongo() || command == "arm" || command == "declare"))
		return 0x12;
	Timer *timer = findSlot(_timers, name);
	if (command == "declare" && _engine.isCongo()) {
		if (!timer)
			timer = &addSlot(_timers, name, cue.scene);
		timer->set(cue.number("ValL"), (cue.number("Flag") & 1) != 0);
		return 0;
	}
	if (!name.empty() && !timer)
		return 0xa7;

	const uint32 now = _engine.now();
	if (command == "arm") {
		if (!timer->armed && timer->remaining != 0xffffffffU) {
			timer->armed = true;
			timer->deadline = now + timer->remaining;
		}
		timer->ret = cue.ret;
		return cue.ret ? 1 : 0;
	}
	if (command != "reset" && command != "disarm")
		return 0x10;

	// Congo also accepts unnamed reset/disarm and applies them to all timers.
	for (uint i = 0; i < _timers.size(); ++i) {
		Timer &t = _timers[i];
		if (!t.scene || (timer && &t != timer))
			continue;
		if (command == "reset") {
			t.remaining = t.interval;
			if (t.armed)
				t.deadline = now + t.interval;
		} else if (t.armed) {
			t.remaining = t.due(now) ? 0xffffffffU : t.deadline - now;
			t.armed = false;
		}
	}
	// The Congo receiver returns 0xa7 even after a named match.
	return timer && _engine.isCongo() ? 0xa7 : 0;
}

bool State::tick(uint32 now) {
	const uint32 elapsed = now - _lastTick;
	if (elapsed < 100)
		return false;
	_lastTick = now - elapsed % 100;

	bool posted = false;
	for (uint i = 0; i < _timers.size(); ++i) {
		Timer &t = _timers[i];
		if (!t.armed || !t.due(now))
			continue;
		t.armed = t.periodic;
		t.remaining = t.periodic ? t.interval : 0xffffffffU;
		t.deadline = now + t.interval;
		if (t.ret) {
			_engine.post(*t.ret);
			t.ret.reset();
		} else {
			_engine.post(Cue(t.name, "expire"));
		}
		posted = true;
	}
	return posted;
}

} // End of namespace SlickRock
