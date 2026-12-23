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

#include "slickrock/congo/mac/screen.h"

#include "common/endian.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "graphics/surface.h"
#include "slickrock/congo/mac/resources.h"

namespace SlickRock {
namespace CongoMac {

bool readPalette(Resources &res, int id, byte *palette) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(res.get(MKTAG('I', 'P', 'A', 'L'), id));
	if (!stream || stream->size() < 20 + 4 * 256)
		return false;
	stream->seek(20);
	for (int i = 0; i < 256; ++i) {
		stream->read(palette + 3 * i, 3);
		stream->skip(1);
	}
	return !stream->err() && !stream->eos();
}

void Frame::draw(Graphics::Surface &dest, Common::Point pos) const {
	if (pixels.empty())
		return;
	pos += offset;
	Common::Rect area(pos.x, pos.y, pos.x + w, pos.y + h);
	area.clip(dest.w, dest.h);
	if (!area.isEmpty()) {
		const byte *src = pixels.begin() + (area.top - pos.y) * pitch + (area.left - pos.x);
		dest.copyRectToSurfaceWithKey(src, pitch, area.left, area.top, area.width(), area.height(), 0);
	}
}

bool Frame::contains(Common::Point pos) const {
	pos -= offset;
	return !pixels.empty() && Common::Rect(w, h).contains(pos) && pixels[pos.y * pitch + pos.x] != 0;
}

bool Item::load(Resources &res, int image, int sequence) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(res.get(MKTAG('I', 'I', 'M', 'G'), image));
	if (!stream || stream->readUint16BE() != 0x100)
		return false;
	const uint count = stream->readUint16BE();
	if (!count || 20 + 34 * count > stream->size())
		return false;
	stream->seek(20);
	images.resize(count);
	for (uint i = 0; i < count; ++i) {
		byte header[34];
		if (stream->read(header, sizeof(header)) != sizeof(header))
			return false;
		const uint32 size = READ_BE_UINT32(header + 2);
		if (size < sizeof(header) || size - sizeof(header) > (uint64)(stream->size() - stream->pos()))
			return false;
		const int64 end = stream->pos() + size - sizeof(header);
		Frame &f = images[i];
		f.w = READ_BE_INT16(header + 6);
		f.h = READ_BE_INT16(header + 8);
		f.offset = Common::Point(READ_BE_INT16(header + 10), READ_BE_INT16(header + 12));
		f.pitch = READ_BE_INT16(header + 22);
		if (!f.pitch)
			f.pitch = f.w;
		// Frames 5 and 6 of the falling mamba are empty, with negative
		// extents. They still occupy their slots in the sequence.
		if (f.w > 0 && f.h > 0) {
			if (f.pitch < f.w || f.pitch * f.h > end - stream->pos())
				return false;
			f.pixels.resize(f.pitch * f.h);
			if (stream->read(f.pixels.begin(), f.pixels.size()) != f.pixels.size())
				return false;
		}
		stream->seek(end);
	}

	frame = 0;
	stream.reset(res.get(MKTAG('I', 'S', 'E', 'Q'), sequence));
	if (stream && stream->readUint16BE() == 0x100) {
		const uint length = stream->readUint16BE();
		if (20 + 12 * length > stream->size())
			return false;
		stream->seek(20);
		steps.resize(length);
		for (uint i = 0; i < length; ++i) {
			Step &step = steps[i];
			step.offset.x = stream->readSint16BE();
			step.offset.y = stream->readSint16BE();
			step.image = stream->readUint16BE();
			step.sound = stream->readUint16BE();
			stream->skip(4);
		}
	}
	return true;
}

bool Item::advance(uint32 now) {
	if (!cycleMethod || !(flags & kVisible) || steps.size() < 2)
		return false;
	uint32 delay = period;
	if (nextFrame) {
		if ((int32)(now - nextFrame) < 0)
			return false;
		if (period)
			delay -= (now - nextFrame) % period;
		if (cycleMethod == 3 && frame == (int)steps.size() - 1) {
			cycleMethod = 0;
			return false;
		}
		// CODE 10, cProp::DoCycle. Methods 5 and 6 turn around at
		// the ends without playing either end frame twice.
		if (cycleMethod == 5 && frame == (int)steps.size() - 1)
			cycleMethod = 6;
		else if (cycleMethod == 6 && !frame)
			cycleMethod = 5;
		frame += cycleMethod == 6 ? -1 : 1;
		if (frame == (int)steps.size())
			frame = 0;
	}
	nextFrame = now + delay;
	return true;
}

const Frame *Item::picture() const {
	if (frame < 0 || (!steps.empty() && (uint)frame >= steps.size()))
		return nullptr;
	const uint index = steps.empty() ? frame : steps[frame].image;
	return index < images.size() ? &images[index] : nullptr;
}

Common::Point Item::origin() const {
	return (uint)frame < steps.size() ? pos + steps[frame].offset : pos;
}

void Item::show(bool visible) {
	if (visible)
		flags |= kVisible;
	else
		flags &= ~kVisible;
}

bool Item::hit(Common::Point pt) const {
	if (type == kHotRect)
		return rect.contains(pt);
	const Frame *f = picture();
	return f && f->contains(pt - origin());
}

bool Screen::add(Resources &res, int group) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(res.get(MKTAG('I', 'W', 'I', 'G'), group));
	if (!stream || stream->readUint16BE() != 0x100)
		return false;
	const uint count = stream->readUint16BE();
	// Several groups contain unused records beyond the declared count.
	if (36 + 62 * count > stream->size())
		return false;
	stream->seek(36);
	for (uint i = 0; i < count; ++i) {
		byte record[62];
		if (stream->read(record, sizeof(record)) != sizeof(record))
			return false;
		Item item;
		item.type = READ_BE_INT16(record + 2);
		item.id = READ_BE_INT16(record + 4);
		item.pos = Common::Point(READ_BE_INT16(record + 6), READ_BE_INT16(record + 8));
		item.depth = READ_BE_INT16(record + 10);
		item.flags = READ_BE_UINT16(record + 14);
		item.cursor = READ_BE_INT16(record + 16);
		item.period = READ_BE_UINT32(record + 22);
		item.nextFrame = 0;
		item.cycleMethod = 0;
		if (item.type == Item::kProp && READ_BE_UINT16(record + 28)) {
			const int method = READ_BE_UINT16(record + 20);
			// One-shot sequences are started by their room handlers.
			if (method == 1 || method == 5 || method == 6)
				item.cycleMethod = method;
		}
		// cControlPanel::MakeWindowItem places the buttons relative
		// to the inset panel. The remaining items use screen coordinates.
		if (group == 100 && item.id > 1000) {
			item.pos += Common::Point(59, 107);
			item.depth -= 10005;
		}
		item.frame = 0;
		Common::List<Item>::iterator it = _items.begin();
		while (it != _items.end() && it->depth >= item.depth)
			++it;
		Item &entry = *_items.insert(it, item);
		if (entry.type == Item::kHotRect) {
			entry.rect = Common::Rect(READ_BE_UINT16(record + 30), READ_BE_UINT16(record + 32));
			entry.rect.translate(item.pos.x, item.pos.y);
		} else {
			const int image = READ_BE_INT16(record + 18);
			const int sequence = READ_BE_INT16(record + 26);
			if (!entry.load(res, image, sequence))
				entry.show(false);
		}
	}
	return true;
}

Item *Screen::find(int id, int type) {
	for (Common::List<Item>::iterator it = _items.begin(); it != _items.end(); ++it)
		if (it->id == id && (!type || type == it->type))
			return &*it;
	return nullptr;
}

void Screen::show(int id, bool visible, int frame) {
	Item *item = find(id);
	if (item) {
		item->show(visible);
		if (frame >= 0) {
			item->frame = frame;
			item->cycleMethod = 0;
		} else if (!item->cycleMethod) {
			item->frame = 0;
		}
	}
}

void Screen::playOnce(int id) {
	Item *item = find(id, Item::kProp);
	if (item) {
		item->show(true);
		item->frame = 0;
		item->nextFrame = 0;
		item->cycleMethod = 3;
	}
}

bool Screen::cycle(uint32 now, int &sample) {
	bool changed = false;
	for (Common::List<Item>::iterator it = _items.begin(); it != _items.end(); ++it) {
		if (it->advance(now)) {
			// Simultaneous cues share the one effects channel.
			if (it->steps[it->frame].sound)
				sample = it->steps[it->frame].sound;
			changed = true;
		}
	}
	return changed;
}

Item *Screen::hit(Common::Point pos, int flag) {
	Item *result = nullptr;
	for (Common::List<Item>::iterator it = _items.begin(); it != _items.end(); ++it) {
		if ((it->flags & Item::kVisible) && (it->flags & flag) && it->hit(pos))
			result = &*it;
	}
	return result;
}

void Screen::draw(Graphics::Surface &dest) const {
	for (Common::List<Item>::const_iterator it = _items.begin(); it != _items.end(); ++it) {
		if (it->flags & Item::kVisible) {
			const Frame *f = it->picture();
			if (f)
				f->draw(dest, it->origin());
		}
	}
}

} // End of namespace CongoMac
} // End of namespace SlickRock
