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

#include "common/serializer.h"
#include "common/tokenizer.h"

namespace SlickRock {

// RKPLAY restores named groups in SaveSceneGroups priority order. The
// RESTOREROOM script chooses the checkpoint from the restored variables.
// Keep the decoded save separate until LOADART asks for it.
class CongoSave {
public:
	Common::Array<uint16> scenes;
	uint16 room;

	CongoSave() : room(0) {}
	bool sync(Common::Serializer &s, State &state, Inventory &inventory, uint32 now);
	void apply(State &state, Inventory &inventory, uint32 now);

private:
	Common::Array<State::Variable> _vars;
	Common::Array<State::Timer> _timers;
	Common::String _cache;
	Common::Array<Inventory::Item> _items;
};

bool SlickRockEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	return _congo && !_restore && !_changing && !_movie && _posts.empty() &&
		   !_stage.pointerHidden() && _state.fetch("_drag_name").empty();
}

bool SlickRockEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	return canLoadGameStateCurrently() && value("GRestoreArea") && !value("Gnosave") &&
		   !value("Gnocontrol") && !value("InhibitPanel") && !value("PDAActive");
}

Common::Error SlickRockEngine::loadGameState(int slot) {
	Common::Error result = Engine::loadGameState(slot);
	if (result.getCode() == Common::kNoError && _restore) {
		setValue("Ggamenum", slot);
		Cue load("$play", "segue");
		load.text += "\tScnI\tLOADART";
		post(load);
	}
	return result;
}

bool SlickRockEngine::syncCongo(Common::Serializer &s) {
	uint32 tag = MKTAG('C', 'N', 'G', 'O');
	s.syncAsUint32BE(tag);
	if (tag != MKTAG('C', 'N', 'G', 'O') || !s.syncVersion(1) || s.getVersion() != 1)
		return false;

	Common::SharedPtr<CongoSave> game(new CongoSave());
	Common::Array<int> priorities;
	Common::StringTokenizer groups(_srf.info(1, "SaveSceneGroups"), ",");
	while (!groups.empty()) {
		const Common::String entry = groups.nextToken();
		const size_t split = entry.find('=');
		if (split == Common::String::npos)
			return false;
		const Common::String group = entry.substr(0, split);
		Common::String name;
		if (s.isSaving()) {
			for (uint i = 1; i < _scenes.size(); ++i)
				if (_scenes[i].id && _scenes[i].group == group)
					name = _srf.name(_scenes[i].id);
		}
		s.syncString(name);
		if (name.empty())
			continue;
		const uint16 id = _srf.child(1, name);
		if (_srf.type(id) != ".scene" || _srf.info(id, "Group") != group)
			return false;
		if (group == "RESTOREROOM")
			game->room = id;
		const int priority = strtol(entry.c_str() + split + 1, nullptr, 0);
		uint pos = 0;
		while (pos < priorities.size() && priorities[pos] < priority)
			++pos;
		priorities.insert_at(pos, priority);
		game->scenes.insert_at(pos, id);
	}

	if (!game->room || !game->sync(s, _state, _inventory, now()))
		return false;
	uint32 end = MKTAG('D', 'O', 'N', 'E');
	s.syncAsUint32BE(end);
	if (s.err() || end != MKTAG('D', 'O', 'N', 'E'))
		return false;
	if (s.isLoading())
		_restore = game;
	return true;
}

bool CongoSave::sync(Common::Serializer &s, State &state, Inventory &inventory, uint32 now) {
	if (s.isSaving()) {
		for (uint i = 0; i < state._variables.size(); ++i) {
			const State::Variable &v = state._variables[i];
			if (v.scene && !v.option)
				_vars.push_back(v);
		}
		for (uint i = 0; i < state._timers.size(); ++i) {
			const State::Timer &t = state._timers[i];
			if (t.scene && !t.ret)
				_timers.push_back(t);
		}
		_items = inventory._items;
		_cache = inventory._cached;
	}

	uint count = _vars.size();
	s.syncAsUint16LE(count);
	if (count > 1024)
		return false;
	_vars.resize(count);
	for (uint i = 0; i < count; ++i) {
		State::Variable &v = _vars[i];
		s.syncString(v.name);
		if (v.name.empty() || v.name.contains('['))
			return false;
		s.syncAsByte(v.isString);
		uint size = v.elements.size();
		s.syncAsUint16LE(size);
		if (size > 1024)
			return false;
		v.elements.resize(size);
		for (uint j = 0; j <= size; ++j) {
			State::Value &value = j == size ? v.current : v.elements[j];
			if (v.isString)
				s.syncString(value.text);
			else
				s.syncAsSint32LE(value.number);
		}
		size = v.order.size();
		s.syncAsUint16LE(size);
		if (size > 256)
			return false;
		v.order.resize(size);
		if (size)
			s.syncBytes(v.order.data(), size);
		for (uint j = 0; j < size; ++j)
			if (v.order[j] >= size)
				return false;
	}

	count = _timers.size();
	s.syncAsUint16LE(count);
	if (count > 128)
		return false;
	_timers.resize(count);
	for (uint i = 0; i < count; ++i) {
		State::Timer &t = _timers[i];
		s.syncString(t.name);
		s.syncAsByte(t.armed);
		if (s.isSaving() && t.armed)
			t.remaining = t.due(now) ? 0 : t.deadline - now;
		s.syncAsUint32LE(t.remaining);
	}

	s.syncString(_cache);
	count = _items.size();
	s.syncAsUint16LE(count);
	if (!count || count > 256)
		return false;
	_items.resize(count);
	uint32 used = 0;
	for (uint i = 0; i < count; ++i) {
		Inventory::Item &item = _items[i];
		s.syncString(item.name);
		s.syncAsSint16LE(item.slot);
		s.syncAsSint16LE(item.previous);
		// Both Windows catalogues use an 11 by 2 grid.
		if (item.slot < -1 || item.slot >= 22 || item.previous < -1 || item.previous >= 22)
			return false;
		if (item.slot >= 0) {
			if (used & (1U << item.slot))
				return false;
			used |= 1U << item.slot;
		}
	}
	return !s.err();
}

void CongoSave::apply(State &state, Inventory &inventory, uint32 now) {
	// Keep bounds, scene ownership and tile indices from this disc.
	for (uint i = 0; i < _vars.size(); ++i) {
		State::Variable &saved = _vars[i];
		State::Variable *v = state.lookup(saved.name);
		if (!v || v->option || v->isString != saved.isString)
			continue;
		v->current = saved.current;
		v->elements.swap(saved.elements);
		if (saved.order.size() == v->order.size())
			v->order.swap(saved.order);
	}
	for (uint i = 0; i < state._timers.size(); ++i) {
		State::Timer &t = state._timers[i];
		for (uint j = 0; j < _timers.size(); ++j) {
			if (t.scene && t.name == _timers[j].name) {
				t.armed = _timers[j].armed;
				t.remaining = _timers[j].remaining;
				t.deadline = now + t.remaining;
				break;
			}
		}
	}
	inventory._cached = _cache;
	for (uint i = 0; i < _items.size(); ++i) {
		Inventory::Item *item = inventory.find(_items[i].name);
		if (item) {
			item->slot = _items[i].slot;
			item->previous = _items[i].previous;
		}
	}
}

void SlickRockEngine::restoreCongo() {
	const int slot = value("Ggamenum");
	_sound.clear();
	for (uint i = _scenes.size(); i > 1; --i) {
		if (_scenes[i - 1].id && !_scenes[i - 1].group.empty())
			leave(i - 1);
	}
	_posts.clear();
	for (uint i = 0; i < _restore->scenes.size(); ++i) {
		const uint16 id = _restore->scenes[i];
		const Common::String group = _srf.info(id, "Group");
		if (id == _restore->room)
			_restore->apply(_state, _inventory, now());
		enter(id, group);
		if (group == "GVARS")
			setValue("Ggamenum", slot);
	}
	_restore.reset();
	Cue refresh("$stage", "enable refresh");
	send(refresh);
	post(Cue("Restore", "Complete"));
}

} // End of namespace SlickRock
