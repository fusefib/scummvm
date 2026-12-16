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

#include "vnm/dracula/screen.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/system.h"
#include "graphics/paletteman.h"

namespace VNM {

namespace Dracula {

bool readWords(ResourceFile &file, uint16 id, uint16 *words, uint count) {
	Common::ScopedPtr<Common::SeekableReadStream> in(file.readResource(id));
	if (!in || in->size() < count * 2)
		return false;
	for (uint i = 0; i < count; ++i)
		words[i] = in->readUint16BE();
	return !in->err() && !in->eos();
}

Common::String readName(ResourceFile &file, uint16 id, uint offset) {
	Common::ScopedPtr<Common::SeekableReadStream> in(file.readResource(id));
	if (!in || offset >= in->size() || in->size() - offset > 64 || !in->seek(offset))
		return Common::String();
	Common::String name = in->readString();
	// The first DOS release keeps both archives and movies in the root.
	if (in->err() || in->eos() || name.contains('/') || name.contains('\\') || name.contains(':'))
		return Common::String();
	return name;
}

Screen::Screen(OSystem &system, ResourceFile &catalog, ResourceFile &art, bool vga)
	: _system(system), _catalog(catalog), _art(art) {
	_canvas.create(vga ? 320 : 640, vga ? 200 : 480, Graphics::PixelFormat::createFormatCLUT8());
	clear();
}

void Screen::clear() {
	_canvas.clear(0);
	_dirty = true;
}

bool Screen::load(Image &image, uint16 bitmap, int16 x, int16 y) {
	Common::ScopedPtr<Common::SeekableReadStream> in(_art.readResource(bitmap));
	if (!in || image.bitmap.readRaster(*in, false))
		return false;
	image.x = x;
	image.y = y;
	return x >= 0 && y >= 0 && x + image.bitmap.width <= _canvas.w && y + image.bitmap.height <= _canvas.h;
}

void Screen::draw(const Image &image, bool keyed) {
	const Graphic &g = image.bitmap;
	if (keyed)
		_canvas.copyRectToSurfaceWithKey(g.pixels.data(), g.width, image.x, image.y, g.width, g.height, 1);
	else
		_canvas.copyRectToSurface(g.pixels.data(), g.width, image.x, image.y, g.width, g.height);
	_dirty = true;
}

void Screen::setPalette(const Graphic &graphic) {
	byte colors[768];
	for (uint i = 0; i < 256;) {
		if (!graphic.paletteWrites[i]) {
			++i;
			continue;
		}
		const uint first = i;
		while (i < 256 && graphic.paletteWrites[i])
			++i;
		// DOS applies gamma before writing the six-bit VGA DAC. Keep
		// the original samples in the bitmap and the movie decoder.
		for (uint j = first * 3; j < i * 3; ++j) {
			const uint dac = MIN(63U, uint(64 * pow(graphic.palette[j] / 256.0, 1.0 / 1.36) + 0.5));
			colors[j] = (dac * 255 + 31) / 63;
		}
		_system.getPaletteManager()->setPalette(colors + first * 3, first, i - first);
	}
}

bool Screen::still(uint16 id) {
	uint16 words[7];
	Image image;
	if (!readWords(_catalog, id, words, ARRAYSIZE(words)) || words[1] != 1 ||
			!load(image, words[3], words[4], words[5]))
		return false;
	if (words[2]) {
		Common::ScopedPtr<Common::SeekableReadStream> in(_art.readResource(words[2]));
		memset(image.bitmap.paletteWrites, 0, sizeof(image.bitmap.paletteWrites));
		if (!in || image.bitmap.readPalette(*in) || in->pos() != in->size())
			return false;
		setPalette(image.bitmap);
	}
	draw(image, false);
	return true;
}

void Screen::present() {
	if (_dirty) {
		_system.copyRectToScreen(_canvas.getPixels(), _canvas.pitch, 0, 0, _canvas.w, _canvas.h);
		_dirty = false;
	}
	_system.updateScreen();
}

} // End of namespace Dracula

} // End of namespace VNM
