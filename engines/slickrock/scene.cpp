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

#include "slickrock/slickrock.h"

#include "common/events.h"
#include "common/system.h"

namespace SlickRock {

void SlickRockEngine::enter(uint16 id, const Common::String &group) {
	uint slot = 0;
	while (slot < _scenes.size() && _scenes[slot].id)
		++slot;
	if (slot == _scenes.size())
		_scenes.push_back(Scene());
	_scenes[slot].id = id;
	_scenes[slot].group = group;

	// Scene declarations and movies stay in the archive until selected.
	// Load the script last, even if it precedes the resources it uses.
	uint16 script = 0;
	for (uint16 node = _srf.first(id); node; node = _srf.next(node)) {
		const Common::String type = _srf.type(node);
		if (type == "%script" || type == ".script") {
			script = _srf.child(node, "script");
		} else if (type == ".state.variable" || type == "%variable" ||
				   type == ".state.timer" || type == "%state.timer") {
			_state.load(node, id);
		} else if (type == ".audio.wave" || type == "%wave") {
			_sound.load(node, id);
		} else if (_congo && type == ".audio.midi") {
			_midi.load(node, id);
		} else if (_congo && type == ".inventory") {
			if (!_inventory.load(node, id)) {
				_failure = Common::Error(Common::kReadingFailed, _srf.name(node));
				return;
			}
		} else if (!_congo && type == ".mine") {
			if (!_mine.load(*this, node, id)) {
				_failure = Common::Error(Common::kReadingFailed, "RKMINE.ROC");
				return;
			}
		} else if (type == ".scene.set" || type == ".actor" || type == ".standin" ||
				   type == ".pointer" || type == ".stage" || type == ".mouseregion" || type == ".palette") {
			_stage.load(node, id);
		}
	}

	if (script) {
		Common::ScopedPtr<Common::SeekableReadStream> stream(_srf.stream(script));
		if (!stream) {
			_failure = Common::Error(Common::kReadingFailed, _srf.name(id));
			return;
		}
		Common::SharedPtr<Script> loaded(new Script(id, ++_serial, *stream, _congo));
		_scenes[slot].script = loaded;
		loaded->onLoad(*this);
	}

	if (id != 1) {
		_eventMan->purgeMouseEvents();
		if (!_congo) {
			Cue begin("", "begin scene");
			begin.text += "\tScnI\t" + _srf.name(id);
			send(begin);
		}
	}
}

void SlickRockEngine::leave(uint index) {
	const uint16 id = _scenes[index].id;
	for (uint16 node = _srf.first(id); node && (_movieId || !_spriteReturns.empty()); node = _srf.next(node)) {
		if (_movieId == node) {
			if (_congo && _movieEnd)
				post(*_movieEnd);
			_movieEnd.reset();
			closeMovie();
		}
		if (_spriteReturns.contains(node)) {
			post(*_spriteReturns[node]);
			_spriteReturns.erase(node);
		}
	}
	_scenes[index].script.reset();
	_stage.unload(id);
	_mine.unload(id);
	if (_congo) {
		_inventory.unload(id);
		_midi.unload(id);
	}
	_sound.unload(id);
	_state.unload(id);
	if (!_congo) {
		Cue end("", "end scene");
		end.text += "\tScnI\t" + _srf.name(id);
		send(end);
	}
	_scenes[index].id = 0;
}

uint32 SlickRockEngine::play(const Common::String &command, const Cue &cue) {
	const bool dismiss = _congo && command == "dismiss";
	if (!dismiss && command != "segue")
		return 0;
	const Common::String name = cue.get(dismiss ? "GrpI" : "ScnI");
	if (name.empty())
		return 0x12;
	const uint16 id = dismiss ? 0 : _srf.child(1, name);
	if (!dismiss && (_srf.name(id) != name || (_srf.type(id) != ".scene" && _srf.type(id) != "%scene")))
		return 0xa2;

	Common::String group = dismiss ? name : _srf.info(id, "Group");
	if (group == "0")
		group.clear();
	if (!_congo && _changing)
		return 0x1a;
	uint slot = 1;
	while (slot < _scenes.size() && (!_scenes[slot].id || _scenes[slot].group != group))
		++slot;
	// A repeated Congo segue posts no Seitan/Rules to balance a hide.
	if (_congo && slot < _scenes.size() && _scenes[slot].id == id)
		return 0;

	const bool rules = _congo && id && group.empty() && !_srf.number(id, "SeitanBegone");
	if (rules) {
		Cue hide("$stage.pointer", "hide");
		hide.text += "\tFlag\t1";
		send(hide);
	}

	// Congo's loader defers posts but allows synchronous loads. M18N
	// installs the bridge controls in the Puzzle group during onload.
	_changing = !_congo;
	++_depth;
	if (slot < _scenes.size())
		leave(slot);
	if (id)
		enter(id, group);
	--_depth;
	_changing = false;
	if (rules)
		post(Cue("Seitan", "Rules"));
	if (_congo)
		nudgeMouse();
	return 0;
}

} // End of namespace SlickRock
