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

#ifndef SLICKROCK_CONGO_MAC_SCREEN_H
#define SLICKROCK_CONGO_MAC_SCREEN_H

#include "common/array.h"
#include "common/list.h"
#include "common/rect.h"

namespace Graphics {
struct Surface;
}

namespace SlickRock {
namespace CongoMac {

class Resources;
class Sound;

struct Frame {
	int16 w, h, pitch;
	Common::Point offset;
	Common::Array<byte> pixels;

	void draw(Graphics::Surface &dest, Common::Point pos) const;
	bool contains(Common::Point pos) const;
};

struct Item {
	enum { kPicture = 1, kProp, kActor, kButton, kHotRect };
	enum { kClick = 2, kHover = 4, kVisible = 16 };

	int type, id, depth, flags, cursor;
	Common::Point pos;
	Common::Rect rect;
	int frame, cycleMethod;
	uint32 period, nextFrame;
	struct Step {
		Common::Point offset;
		uint16 image, sound;
	};
	Common::Array<Frame> images;
	Common::Array<Step> steps;

	bool load(Resources &res, int image, int sequence);
	bool advance(uint32 now);
	const Frame *picture() const;
	Common::Point origin() const;
	void show(bool visible);
	bool hit(Common::Point pt) const;
};

class Screen {
public:
	void clear() { _items.clear(); }
	bool add(Resources &res, int group);
	Item *find(int id, int type = 0);
	void show(int id, bool visible, int frame = -1);
	void playOnce(int id);
	bool cycle(uint32 now, Sound &sound);
	Item *hit(Common::Point pos, int flag = Item::kClick);
	void draw(Graphics::Surface &dest) const;

private:
	Common::List<Item> _items;
};

bool readPalette(Resources &res, int id, byte *palette);

} // End of namespace CongoMac
} // End of namespace SlickRock

#endif // SLICKROCK_CONGO_MAC_SCREEN_H
