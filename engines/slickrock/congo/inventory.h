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

#ifndef SLICKROCK_INVENTORY_H
#define SLICKROCK_INVENTORY_H

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"

namespace SlickRock {

struct Cue;
class SlickRockEngine;
class Stage;
class Srf;

class Inventory {
public:
	Inventory(SlickRockEngine &engine, Stage &stage);
	void init();
	bool load(uint16 id, uint16 scene);
	void unload(uint16 scene);
	uint32 handle(const Common::String &port, const Common::String &command, const Cue &cue);

	bool mouse(Common::Point pos, bool down);
	uint32 setPointer(const Cue &cue);
	int depth() const { return _id ? _z : 0x7fff; }
	void draw();

private:
	friend class CongoSave;

	struct Item {
		Common::String name;
		int tile, slot, previous;
	};

	SlickRockEngine &_engine;
	Stage &_stage;
	Srf &_srf;
	uint16 _id, _scene, _pointer, _drag;
	int _z, _stride, _response;
	Common::Rect _bounds, _cells;
	Common::Point _layout, _extent, _pitch;
	Common::Array<Item> _items;
	Common::Array<byte> _tiles;
	Common::String _cached;

	Item *find(const Common::String &name);
	Item *occupant(int slot);
	int slotAt(Common::Point pos) const;
	bool place(Item &item, int slot);
	void drawTile(int tile, int x, int y);
	void send(const Common::String &port, const Common::String &command);
	void set(const char *name, const Common::String &text);
	void cursor(const char *layer);
	void startDrag(const Common::String &name);
	void flush();
	void drop(uint16 target, Common::Point pos);
};

} // End of namespace SlickRock

#endif // SLICKROCK_INVENTORY_H
