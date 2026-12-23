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

#include "slickrock/congo/inventory.h"

#include "common/ptr.h"
#include "common/stream.h"
#include "common/util.h"
#include "slickrock/script.h"
#include "slickrock/slickrock.h"
#include "slickrock/srf.h"
#include "slickrock/stage.h"

namespace SlickRock {

Inventory::Inventory(SlickRockEngine &engine, Stage &stage)
	: _engine(engine), _stage(stage), _srf(engine.srf()), _id(0), _scene(0),
	  _pointer(0), _drag(0), _z(0), _stride(0), _response(0) {
}

void Inventory::init() {
	const char *names[] = {"_drop_name", "_drop_x", "_drop_y", "_drag_name", "_drop_in_inventory"};
	for (uint i = 0; i < ARRAYSIZE(names); ++i) {
		Cue cue("$state.variable", "declare");
		cue.text += Common::String::format("\tVarI\t%s\tFlag\t%d", names[i], (i == 0 || i == 3) ? 4 : 0);
		_engine.send(cue);
	}
	// The Inventory handler posts its own declaration before root onload.
	Cue cache("$state.variable", "declare");
	cache.text += "\tVarI\t_inventory_cache\tFlag\t4";
	_engine.post(cache);
}

bool Inventory::load(uint16 id, uint16 scene) {
	int unused = 0;
	_bounds = Stage::readRect(_srf.info(id, "InventoryRectangle"));
	_cells = Stage::readRect(_srf.info(id, "ItemRectangle"));
	_extent = Stage::point(_srf.info(id, "ItemExtent"), unused);
	_layout = Stage::point(_srf.info(id, "Layout"), unused);
	_pitch = _extent + Stage::point(_srf.info(id, "ItemMargin"), unused);
	_z = _srf.number(id, "Z");
	if (_layout.x <= 0 || _layout.y <= 0 || _extent.x <= 0 || _extent.y <= 0 ||
		_pitch.x < _extent.x || _pitch.y < _extent.y ||
		!Common::Rect(_stage._width, _stage._height).contains(_bounds) || !_bounds.contains(_cells) ||
		(_layout.x - 1) * _pitch.x + _extent.x > _cells.width() ||
		(_layout.y - 1) * _pitch.y + _extent.y > _cells.height())
		return false;

	// Both discs store the icons in layer zero of one hidden stand-in.
	const uint16 asset = _srf.child(id, _srf.info(id, "Asset"));
	Stage::ImagePtr atlas = _stage.readImage(_srf.child(asset, "0"));
	Common::ScopedPtr<Common::SeekableReadStream> in(_srf.stream(_srf.child(id, "items.txt")));
	if (!in || !atlas)
		return false;
	_stride = atlas->crop.width();
	const int count = (_stride / _extent.x) * (atlas->crop.height() / _extent.y);
	_items.clear();
	while (in->pos() < in->size() && !in->err()) {
		const Common::String line = in->readLine();
		const size_t end = line.find('"', 1);
		if (!line.hasPrefix("\"") || end == Common::String::npos)
			return false;
		Item item;
		item.name = line.substr(1, end - 1);
		item.tile = atoi(line.c_str() + end + 1);
		if (item.tile < 0 || item.tile >= count)
			return false;
		item.slot = item.previous = -1;
		_items.push_back(item);
	}
	if (in->err())
		return false;
	_tiles.swap(atlas->pixels);
	_id = id;
	_scene = scene;
	return true;
}

void Inventory::unload(uint16 scene) {
	if (_scene == scene) {
		if (_stage._hover == _id)
			_stage._hover = 0;
		_id = _scene = 0;
		_items.clear();
		_tiles.clear();
	}
}

Inventory::Item *Inventory::find(const Common::String &name) {
	for (uint i = 0; i < _items.size(); ++i)
		if (_items[i].name.equalsIgnoreCase(name))
			return &_items[i];
	return nullptr;
}

Inventory::Item *Inventory::occupant(int slot) {
	if (slot < 0)
		return nullptr;
	for (uint i = 0; i < _items.size(); ++i)
		if (_items[i].slot == slot)
			return &_items[i];
	return nullptr;
}

int Inventory::slotAt(Common::Point pos) const {
	if (!_cells.contains(pos))
		return -1;
	// The margin belongs to the preceding cell for hit testing.
	const int x = (pos.x - _cells.left) / _pitch.x;
	const int y = (pos.y - _cells.top) / _pitch.y;
	return x < _layout.x && y < _layout.y ? y * _layout.x + x : -1;
}

bool Inventory::place(Item &item, int slot) {
	if (slot < 0) {
		slot = item.previous;
		if (slot < 0 || occupant(slot)) {
			const int capacity = _layout.x * _layout.y;
			slot = 0;
			while (slot < capacity && occupant(slot))
				++slot;
			if (slot == capacity) {
				item.slot = -1;
				return false;
			}
		}
	}
	item.slot = item.previous = slot;
	_stage._dirty = true;
	return true;
}

void Inventory::drawTile(int tile, int x, int y) {
	const int across = _stride / _extent.x;
	const int offset = tile / across * _extent.y * _stride + tile % across * _extent.x;
	for (int row = 0; row < _extent.y; ++row) {
		const byte *src = &_tiles[offset + row * _stride];
		byte *dst = &_stage._screen[(y + row) * _stage._width + x];
		for (int col = 0; col < _extent.x; ++col)
			if (src[col])
				dst[col] = src[col];
	}
}

void Inventory::draw() {
	for (uint i = 0; i < _items.size(); ++i) {
		const Item &item = _items[i];
		if (item.slot < 0)
			continue;
		const int x = _cells.left + item.slot % _layout.x * _pitch.x;
		const int y = _cells.top + item.slot / _layout.x * _pitch.y;
		drawTile(item.tile, x, y);
		if (_stage._hover != _id)
			drawTile(0, x, y);
	}
}

void Inventory::send(const Common::String &port, const Common::String &command) {
	Cue cue(port, command);
	_engine.send(cue);
}

void Inventory::set(const char *name, const Common::String &text) {
	Cue cue("$state.variable", "set");
	cue.text += Common::String::format("\tVarI\t%s\tValZ\t%s", name, text.c_str());
	_engine.send(cue);
}

void Inventory::cursor(const char *layer) {
	const uint16 source = _drag ? _drag : _pointer;
	if (!source)
		return;
	const uint16 id = _srf.child(source, _srf.info(source, layer, "0"));
	if (!id || id == _stage._cursor)
		return;
	Stage::ImagePtr image = _stage.readImage(id);
	if (!image)
		return;
	const Common::Rect &r = image->crop;
	Common::Point hot(-r.left, -r.top);
	if (_drag) {
		const Common::Rect box = Stage::readRect(_srf.info(source, "Rectangle"));
		hot = Common::Point(box.width() / 2, box.height() / 2);
	}
	_stage.showCursorImage(*image, hot);
	_stage._cursor = id;
}

uint32 Inventory::setPointer(const Cue &cue) {
	// RKSTAGE 3:67be allows an explicit Set during a drop. The lava
	// pool starts the hook animation before retiring the tent stake.
	const Common::String name = cue.get("ResI");
	const Stage::Sprite *sprite = _stage.find(Stage::kStandin, name);
	if (sprite) {
		_stage.stopPointer();
		_pointer = sprite->id;
		cursor("ForNoDrag");
		return 0;
	}

	// RKSTAGE 3:2be4 tries a stand-in first, then an actor.score pair.
	const size_t dot = name.find('.');
	if (dot == Common::String::npos)
		return 0xa6;
	Stage::Sprite *actor = _stage.find(Stage::kActor, name.substr(0, dot));
	const uint16 score = actor ? _srf.child(actor->id, name.substr(dot + 1)) : 0;
	if (!score || _srf.type(score) != ".actor.score")
		return 0xa1;
	const uint32 status = _stage.startScore(actor, score, cue, true);
	if (status <= 1)
		_pointer = 0; // Hand feedback layers do not apply to an animated pointer.
	return status;
}

void Inventory::flush() {
	if (_cached.empty())
		return;
	Item *item = find(_cached);
	if (item && place(*item, -1)) {
		send(_srf.name(_id), "CachedItemDrop");
		_cached.clear();
	}
}

void Inventory::startDrag(const Common::String &name) {
	const Stage::Sprite *source = _stage.find(Stage::kStandin, name);
	_drag = source && _srf.number(source->id, "MouseEventMask") ? source->id : 0;
	cursor(_drag ? "ForDrag" : "ForNoDrag");
	if (_drag)
		flush();
	set("_drag_name", _srf.name(_drag));
	// RKDIRECT 1:3404 rechecks the target even if a right-click
	// swaps the held item without moving the mouse.
	_stage._hover = 0;
	_engine.nudgeMouse();
}

uint32 Inventory::handle(const Common::String &port, const Common::String &command, const Cue &cue) {
	const Common::String name = cue.get("ResI");
	if (port == "$director.mouse") {
		if (command == "respond")
			_response = cue.number("Flag");
		else if (command == "start dragging")
			startDrag(name);
		return 0;
	}
	if (command == "flush cache") {
		flush();
		return 0;
	}
	if (command == "exchange") {
		if (_drag) {
			flush();
			_cached = _srf.name(_drag);
			startDrag(Common::String());
		} else {
			const Common::String saved = _cached;
			_cached.clear();
			startDrag(saved);
		}
		set("_inventory_cache", _cached);
		return 0;
	}
	if (name.empty())
		return 0x12;
	Item *item = find(name);
	if (command == "is present")
		return item && item->slot >= 0 ? 0x10000 : 0;
	if (command == "replace" && _cached.equalsIgnoreCase(name)) {
		_cached = cue.get("ValZ");
		set("_inventory_cache", _cached);
		return 0;
	}
	if (!item)
		return 0x1f;
	if (command == "add")
		return place(*item, -1) ? 0 : 0x1f;
	if (command == "replace") {
		Item *other = find(cue.get("ValZ"));
		if (!other)
			return 0x1f;
		if (item->slot < 0 || other->slot >= 0)
			return 0x1a;
		place(*other, item->slot);
	} else if (command != "remove") {
		return 0;
	}
	item->slot = -1;
	_stage._dirty = true;
	return 0;
}

void Inventory::drop(uint16 target, Common::Point pos) {
	_response = 0;
	if (_drag) {
		set("_drop_x", Common::String::format("%d", pos.x));
		set("_drop_y", Common::String::format("%d", pos.y));
	}
	set("_drop_name", _drag ? _srf.name(_drag) : Common::String("Nothing"));
	if (target == _id) {
		const int slot = slotAt(pos);
		Item *dest = occupant(slot);
		if (dest) {
			set("_drop_in_inventory", "1");
			send(dest->name, "drag drop");
			set("_drop_in_inventory", "0");
		} else {
			Item *item = find(_srf.name(_drag));
			if (item && item->slot < 0 && place(*item, slot))
				_response = 0x101;
		}
	} else {
		send(_srf.name(target), "drop");
	}

	// The source can change the retire bit while handling hit or miss.
	const bool hit = (_response & 1) != 0;
	if (!hit)
		cursor("ForFailDrop");
	if (_drag && (_srf.number(_drag, "MouseEventMask") & (hit ? 0x100000 : 0x200000)))
		send(_srf.name(_drag), hit ? "drop hit" : "drop miss");
	if (_drag && (_response & 0x100))
		startDrag(Common::String());
}

bool Inventory::mouse(Common::Point pos, bool down) {
	const int filter = down ? (_drag ? 0x12080 : 0x12083) : 0x20013f82;
	uint16 target = 0;
	int z = 0, mask = 0;
	if (_id && _bounds.contains(pos)) {
		target = _id;
		z = _z;
		mask = _srf.number(_id, "MouseEventMask");
	}
	for (uint i = _stage._visible.size(); i > 0; --i) {
		const Stage::Sprite &s = *_stage._visible[i - 1];
		if (target && s.z <= z)
			break;
		if (s.id == _drag || (s.kind != Stage::kActor && s.kind != Stage::kStandin && s.kind != Stage::kRegion))
			continue;
		const int events = _srf.number(s.id, "MouseEventMask");
		if ((events & filter) && s.pixel(pos.x, pos.y)) {
			target = s.id;
			mask = events;
			break;
		}
	}

	if (!down) {
		const bool inventory = target && target == _id;
		// RKDIRECT 1:0cd7 highlights drag sources and drop targets.
		// A mouse-down or hover subscription alone leaves the hand plain.
		if (!_drag && inventory)
			cursor(occupant(slotAt(pos)) ? "ForCanDrag" : "ForNoDrag");
		else
			cursor(mask & 0x80 ? "ForCanDrop" : "ForNoDrag");
		if (target != _stage._hover) {
			const uint16 previous = _stage._hover;
			_stage._hover = target;
			if (inventory || (previous && previous == _id))
				_stage._dirty = true;
			if (previous && previous != _id && (_srf.number(previous, "MouseEventMask") & (_drag ? 0x800 : 0x200)))
				send(_srf.name(previous), _drag ? "drag leave" : "mouse leave");
			if (_stage._hover == target && !inventory && (mask & (_drag ? 0x400 : 0x100)))
				send(_srf.name(target), _drag ? "drag enter" : "mouse enter");
		}
		return true;
	}

	if (!target)
		return _drag != 0;
	if (target == _id && !_drag) {
		Item *item = occupant(slotAt(pos));
		if (item) {
			// StartDrag sees the item still in its slot. A synchronous
			// scene change may release the catalogue before we return.
			const Common::String name = item->name;
			startDrag(name);
			send(_srf.name(_id), "StartDrag");
			item = find(name);
			if (_id == target && item) {
				item->slot = -1;
				_stage._dirty = true;
			}
		}
	} else if (mask & 0x80) {
		// With the default click mode, Drop takes precedence over
		// MouseDown even with an empty hand (PDA help and chip).
		drop(target, pos);
	} else if (mask & 2) {
		send(_srf.name(target), "mouse down");
	}
	return true;
}

} // End of namespace SlickRock
