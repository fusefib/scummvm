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

#include "slickrock/hyperman/mine.h"

#include "common/endian.h"
#include "graphics/surface.h"
#include "slickrock/slickrock.h"
#include "slickrock/srf.h"

namespace SlickRock {

enum {
	kBomb = 17,
	kMirrorSize = 92,
	kTableOffset = 0xa0
};

// The laser paths live in RKMINE's automatic data segment, outside the
// Windows resource table. Each mirror has a point and eleven routing slots.
static bool readMirrors(Common::Array<byte> &table) {
	table.resize((kBomb + 1) * kMirrorSize);
	return readModuleData("RKMINE.ROC", 9, kTableOffset, table.begin(), table.size());
}

bool Mine::load(SlickRockEngine &engine, uint16 id, uint16 scene) {
	Srf &srf = engine.srf();
	int left, top, right, bottom;
	if (sscanf(srf.info(id, "Viewport").c_str(), "%d %d %d %d", &left, &top, &right, &bottom) != 4 ||
	    left < 0 || top < 0 || right <= left || bottom <= top || right > 32767 || bottom > 32767)
		return false;
	_viewport = Common::Rect(left, top, right, bottom);
	_position = srf.info(id, "Position.x");
	_z = srf.number(id, "Z");
	if (_position.empty() || !readMirrors(_table))
		return false;
	_scene = scene;
	_hit = false;
	return true;
}

void Mine::unload(uint16 scene) {
	if (_scene == scene) {
		_scene = 0;
		_beam.clear();
		_table.clear();
	}
}

bool Mine::trace(SlickRockEngine &engine) {
	_beam.clear();
	int previous = 0, current = 0;
	// Light on samples the mirrors once. Scrolling moves the resulting
	// beam but does not recompute the outcome of the test.
	for (int step = 0; step <= kBomb; ++step) {
		const byte *mirror = &_table[current * kMirrorSize];
		_beam.push_back(Common::Point(READ_LE_INT16(mirror), READ_LE_INT16(mirror + 2)));
		if (current == kBomb)
			return true;

		const int angle = current ? engine.value(Common::String::format("mir%02da", current)) : 0;
		int next = -1;
		for (int i = 4; i < kMirrorSize; i += 8) {
			const byte *route = mirror + i;
			const int from = READ_LE_INT16(route);
			const int setting = READ_LE_INT16(route + 2);
			if (from == -1)
				break;
			if (from != previous || (setting != -1 && setting != angle))
				continue;

			// A negative X links to another mirror. Otherwise this is the
			// endpoint on the cave wall, with (0,0) suppressing the line.
			const int x = READ_LE_INT16(route + 4);
			const int y = READ_LE_INT16(route + 6);
			if (x >= 0) {
				if (x || y)
					_beam.push_back(Common::Point(x, y));
				return false;
			}
			next = -x;
			break;
		}
		if (next < 0 || next > kBomb)
			return false;
		previous = current;
		current = next;
	}
	return false;
}

uint32 Mine::handle(SlickRockEngine &engine, const Common::String &command) {
	if (!_scene)
		return 0;
	if (command == "light on")
		_hit = trace(engine);
	else if (command == "light off")
		_beam.clear();
	else if (command == "hit bomb")
		return _hit ? 0x10000 : 0;
	return 0;
}

void Mine::draw(SlickRockEngine &engine, byte *pixels, int width, int height) const {
	if (_beam.empty() || _viewport.right > width || _viewport.bottom > height)
		return;
	Graphics::Surface cave;
	cave.init(_viewport.width(), _viewport.height(), width, pixels + _viewport.top * width + _viewport.left,
	          Graphics::PixelFormat::createFormatCLUT8());
	const int x = (int16)engine.value(_position) - _viewport.left;
	for (uint i = 1; i < _beam.size(); ++i) {
		const Common::Point &from = _beam[i - 1];
		const Common::Point &to = _beam[i];
		cave.drawLine(from.x + x, from.y, to.x + x, to.y, 255);
	}
}

} // End of namespace SlickRock
