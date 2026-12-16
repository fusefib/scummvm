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

#include "vnm/graphics.h"
#include "vnm/clock.h"
#include "vnm/resource.h"
#include "common/stream.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "graphics/paletteman.h"

namespace VNM {

Scene::Scene(ResourceFile &resources, OSystem &system, Clock &clock, bool windowsPalette)
	: _resources(resources), _system(system), _clock(clock), _windowsPalette(windowsPalette), _offscreenDepth(0), _dissolveTicks(0),
	_unsupported(false), _hasPendingPalette(false) {
	memset(_palette, 0, sizeof(_palette));
	// Windows reserves the first and last ten palette entries. In particular,
	// the copyright bitmap's magenta at index zero must appear black.
	static const byte kWindowsSystemColors[20][3] = {
		{0, 0, 0}, {128, 0, 0}, {0, 128, 0}, {128, 128, 0},
		{0, 0, 128}, {128, 0, 128}, {0, 128, 128}, {192, 192, 192},
		{192, 220, 192}, {166, 202, 240}, {255, 251, 240}, {160, 160, 164},
		{128, 128, 128}, {255, 0, 0}, {0, 255, 0}, {255, 255, 0},
		{0, 0, 255}, {255, 0, 255}, {0, 255, 255}, {255, 255, 255}
	};
	if (_windowsPalette) {
		memcpy(_palette, kWindowsSystemColors, 10 * 3);
		memcpy(_palette + 246 * 3, kWindowsSystemColors + 10, 10 * 3);
	} else {
		// Orpheo's pictures put black at 255 and start their gray ramp at 2.
		memset(_palette, 255, 3);
	}
	memset(_paletteSource, 0, sizeof(_paletteSource));
	_surface.create(640, 480, Graphics::PixelFormat::createFormatCLUT8());
	_surface.fillRect(Common::Rect(640, 480), _windowsPalette ? 0 : 255);
	_visible.create(640, 480, Graphics::PixelFormat::createFormatCLUT8());
	_visible.fillRect(Common::Rect(640, 480), _windowsPalette ? 0 : 255);
	_system.getPaletteManager()->setPalette(_palette, 0, 256);
	_system.copyRectToScreen(_visible.getPixels(), _visible.pitch, 0, 0, _visible.w, _visible.h);
	_system.updateScreen();
}

Scene::~Scene() {
	discardOrpheoScreen();
	clear();
	for (uint i = 0; i < _graphics.size(); ++i)
		delete _graphics[i];
	_surface.free();
	_visible.free();
}

bool Scene::fail(const char *message, bool unsupported) {
	_error = message;
	_unsupported = unsupported;
	return false;
}

bool Scene::readPalette(Common::SeekableReadStream &stream, Graphic &graphic) {
	if (stream.size() - stream.pos() < 2)
		return fail("Truncated palette header");
	uint remaining = stream.readUint16BE();
	while (remaining) {
		uint first = stream.readByte();
		uint last = first;
		if (!first) {
			first = stream.readByte();
			last = stream.readByte();
		}
		if (stream.err() || stream.eos() || last < first)
			return fail("Invalid palette selector");
		const uint count = MIN<uint>(last - first + 1, remaining);
		if (stream.size() - stream.pos() < int64(count * 3))
			return fail("Truncated palette colours");
		for (uint i = first; i < first + count; ++i) {
			if (stream.read(graphic.palette + i * 3, 3) != 3)
				return fail("Palette read failed");
			graphic.paletteWrites[i] = true;
		}
		remaining -= count;
	}
	return !stream.err() || fail("Palette read failed");
}

bool Scene::readGraphicHeader(Common::SeekableReadStream &stream, Graphic &graphic, uint16 &flags) {
	graphic.hasPalette = false;
	memset(graphic.palette, 0, sizeof(graphic.palette));
	memset(graphic.paletteWrites, 0, sizeof(graphic.paletteWrites));
	if (stream.size() < 8)
		return fail("Truncated graphic");
	flags = stream.readUint16BE();
	if (!(flags & 0x8000)) {
		flags = 0;
		stream.seek(0);
	} else if (flags & ~0x8017) {
		return fail("Unsupported graphic flags");
	}
	if (flags & 1) {
		graphic.hasPalette = true;
		if (!readPalette(stream, graphic))
			return false;
	} else if (flags & 2) {
		const uint16 id = stream.readUint16BE();
		if (id) {
			graphic.hasPalette = true;
			Common::SeekableReadStream *palette = _resources.readResource(id);
			if (!palette)
				return fail("Missing graphic palette");
			const bool valid = readPalette(*palette, graphic) && palette->pos() == palette->size();
			delete palette;
			if (!valid)
				return fail("Invalid graphic palette");
		}
	}
	return true;
}

bool Scene::decode(Common::SeekableReadStream &stream, Graphic &graphic) {
	uint16 flags;
	if (!readGraphicHeader(stream, graphic, flags))
		return false;
	if (flags & 4)
		return fail("Expected a still graphic, found a movie");
	return readRaster(stream, graphic, flags & 0x10);
}

bool Scene::readRaster(Common::SeekableReadStream &stream, Graphic &graphic, bool packet) {
	graphic.packet = packet;
	if (stream.size() - stream.pos() < 8)
		return fail("Truncated raster header");
	const uint16 stride = stream.readUint16BE();
	graphic.width = stream.readUint16BE();
	graphic.height = stream.readUint16BE();
	stream.readUint16BE();
	const uint32 size = uint32(graphic.width) * graphic.height;
	// Bound allocations independently of the compressed resource size.
	if (!size || size > 16 * 1024 * 1024 || stride < graphic.width)
		return fail("Invalid graphic dimensions");
	graphic.pixels.resize(size);
	graphic.coverage.resize(size);
	memset(graphic.pixels.data(), 0, size);
	memset(graphic.coverage.data(), 0, size);
	for (uint y = 0; y < graphic.height; ++y) {
		byte *pixels = graphic.pixels.data() + y * graphic.width;
		byte *coverage = graphic.coverage.data() + y * graphic.width;
		if (!packet) {
			if (stream.size() - stream.pos() < stride || stream.read(pixels, graphic.width) != graphic.width)
				return fail("Truncated raw raster");
			memset(coverage, 1, graphic.width);
			if (!stream.skip(stride - graphic.width))
				return fail("Truncated raster padding");
			continue;
		}
		uint x = 0;
		while (x < graphic.width) {
			if (stream.pos() >= stream.size())
				return fail("Truncated sprite row");
			byte control = 0;
			if (stream.read(&control, 1) != 1)
				return fail("Sprite control read failed");
			const uint count = control & 0x7f;
			if (count > graphic.width - x)
				return fail("Sprite packet crosses row boundary");
			if (!(control & 0x80)) {
				if (stream.read(pixels + x, count) != count)
					return fail("Truncated sprite literal");
				memset(coverage + x, 1, count);
			}
			x += count;
		}
	}
	if (stream.err())
		return fail("Graphic read failed");
	const int64 residual = stream.size() - stream.pos();
	if (residual > (packet ? 2 : 0))
		return fail("Unrecognized graphic residual");
	// Orpheo's packet rasters leave one or two alignment bytes after
	// the final row. Their values do not describe pixels.
	return stream.skip(residual) || fail("Truncated raster padding");
}

Graphic *Scene::loadGraphic(uint16 id) {
	for (uint i = 0; i < _graphics.size(); ++i) {
		if (_graphics[i]->id == id) {
			++_graphics[i]->references;
			return _graphics[i];
		}
	}
	Common::SeekableReadStream *stream = _resources.readResource(id);
	if (!stream) {
		fail("Missing graphic resource");
		return nullptr;
	}
	Graphic *graphic = new Graphic();
	graphic->id = id;
	graphic->references = 1;
	const bool valid = decode(*stream, *graphic);
	delete stream;
	if (!valid) {
		delete graphic;
		return nullptr;
	}
	_graphics.push_back(graphic);
	return graphic;
}

void Scene::releaseGraphic(Graphic *graphic) {
	if (!graphic || --graphic->references)
		return;
	for (uint i = 0; i < _graphics.size(); ++i) {
		if (_graphics[i] == graphic) {
			_graphics.remove_at(i);
			break;
		}
	}
	delete graphic;
}

void Scene::discardWindow(uint index) {
	for (uint i = 0; i < _windows[index].parts.size(); ++i)
		releaseGraphic(_windows[index].parts[i].graphic);
	_windows.remove_at(index);
}

Common::Rect Scene::clippedBounds(const Window &window) const {
	int32 left = 640;
	int32 top = 480;
	int32 right = 0;
	int32 bottom = 0;
	for (uint i = 0; i < window.parts.size(); ++i) {
		const GraphicPart &part = window.parts[i];
		left = MIN<int32>(left, part.x);
		top = MIN<int32>(top, part.y);
		right = MAX<int32>(right, int32(part.x) + part.graphic->width);
		bottom = MAX<int32>(bottom, int32(part.y) + part.graphic->height);
	}
	left = MAX<int32>(left, 0);
	top = MAX<int32>(top, 0);
	right = MIN<int32>(right, 640);
	bottom = MIN<int32>(bottom, 480);
	if (left >= right || top >= bottom)
		return Common::Rect();
	return Common::Rect(left, top, right, bottom);
}

static void includeRect(Common::Array<Common::Rect> &region, const Common::Rect &rect) {
	for (uint i = 0; i < region.size();) {
		if (region[i].contains(rect))
			return;
		if (rect.contains(region[i]))
			region.remove_at(i);
		else
			++i;
	}
	region.push_back(rect);
}

void Scene::invalidate(const Window &window) {
	const Common::Rect rect = clippedBounds(window);
	if (!rect.isEmpty())
		includeRect(_redraw, rect);
}

static Common::Rect screenRect(int x, int y, uint16 width, uint16 height) {
	return Common::Rect(CLIP<int>(x, 0, 640), CLIP<int>(y, 0, 480),
			CLIP<int>(x + width, 0, 640), CLIP<int>(y + height, 0, 480));
}

Graphics::Surface *Scene::paintArea(int x, int y, uint16 width, uint16 height, byte color) {
	const Common::Rect rect = screenRect(x, y, width, height);
	if (rect.isEmpty())
		return nullptr;
	if (!color) {
		// Index zero asks the window manager to repaint the background.
		includeRect(_redraw, rect);
		compose();
	} else {
		compose();
		_surface.fillRect(rect, color);
		includeRect(_damage, rect);
	}
	return &_surface;
}

void Scene::blitGraphic(const Graphic &graphic, int16 x, int16 y, const Common::Rect &rect, bool opaque) {
	// Raw overlays use index 1 for transparency on both Orpheo discs.
	// Wiener and Indian use index 0. Packet sprites carry their own mask.
	const byte transparent = _windowsPalette ? 0 : 1;
	for (int row = rect.top; row < rect.bottom; ++row) {
		byte *dst = (byte *)_surface.getBasePtr(rect.left, row);
		uint at = (row - y) * graphic.width + rect.left - x;
		for (int col = rect.left; col < rect.right; ++col, ++dst, ++at) {
			if (graphic.coverage[at] && (opaque || graphic.packet || graphic.pixels[at] != transparent))
				*dst = graphic.pixels[at];
		}
	}
}

bool Scene::drawGraphic(uint16 resource, int16 x, int16 y, uint32 effect) {
	Graphic *graphic = loadGraphic(resource);
	if (!graphic)
		return false;
	// Indian paints intro frames directly. They persist until painted over
	// and have no window record to close when the script changes views.
	compose();
	const bool grayDestination = !_windowsPalette && effect == 0x03000064;
	const bool blackDestination = !_windowsPalette && effect == 0x01000064;
	const Common::Rect rect = screenRect(x, y, graphic->width, graphic->height);
	if (!rect.isEmpty()) {
		stagePalette(*graphic);
		if (blackDestination) {
			// After Alex's capture, dissolve the illustrated area to index
			// 255. The low effect word 100 leaves the source picture out.
			_surface.fillRect(rect, 255);
		} else if (grayDestination) {
			// Orpheo grays the preceding illustration when the next panel
			// appears. The resource gives the area, even for offscreen draws.
			byte map[256];
			if (!grayMap(map, _hasPendingPalette ? _pendingPalette : _paletteSource)) {
				releaseGraphic(graphic);
				return false;
			}
			for (int row = rect.top; row < rect.bottom; ++row) {
				byte *dst = (byte *)_surface.getBasePtr(rect.left, row);
				for (int col = rect.left; col < rect.right; ++col, ++dst)
					*dst = map[*dst];
			}
		} else {
			blitGraphic(*graphic, x, y, rect, false);
		}
		includeRect(_damage, rect);
	}
	releaseGraphic(graphic);
	return present((grayDestination || blackDestination) ? 1 : effect);
}

void Scene::setOrpheoMacPalette(bool white) {
	memset(_pendingPalette, white ? 255 : 0, sizeof(_pendingPalette));
	// The Macintosh colour table reserves white at 0 and black at 255.
	memset(_pendingPalette, 255, 3);
	memset(_pendingPalette + 255 * 3, 0, 3);
	for (uint i = 0; i < ARRAYSIZE(_pendingWrites); ++i)
		_pendingWrites[i] = true;
	_hasPendingPalette = true;
	installPalette();
}

void Scene::drawOrpheoFrame(const Graphic &frame, int16 x, int16 y, bool enlarged) {
	const int scale = enlarged ? 2 : 1;
	const Common::Rect rect = screenRect(x, y, scale * frame.width, scale * frame.height);
	if (rect.isEmpty())
		return;
	compose();
	stagePalette(frame);
	for (int row = rect.top; row < rect.bottom; ++row) {
		byte *dst = (byte *)_surface.getBasePtr(rect.left, row);
		const byte *previous = (const byte *)_visible.getBasePtr(rect.left, row);
		const uint start = (row - y) / scale * frame.width;
		for (int col = rect.left; col < rect.right; ++col, ++dst, ++previous) {
			const uint index = start + (col - x) / scale;
			*dst = frame.coverage[index] ? frame.pixels[index] : *previous;
		}
	}
	includeRect(_damage, rect);
	update(0);
}

void Scene::drawOrpheoSprite(const Graphic &frame, int x, int y, Graphics::Surface *backdrop, Common::Rect &previous) {
	compose();
	// Mode 3 erases the previous sprite against the picture present at
	// entry. Mode 1 draws cumulatively onto the preceding frame.
	if (backdrop) {
		if (!backdrop->getPixels())
			backdrop->copyFrom(_surface);
		if (!previous.isEmpty()) {
			_surface.copyRectToSurface(*backdrop, previous.left, previous.top, previous);
			includeRect(_damage, previous);
		}
	}
	previous = screenRect(x, y, frame.width, frame.height);
	if (!previous.isEmpty()) {
		blitGraphic(frame, x, y, previous, false);
		includeRect(_damage, previous);
	}
	update(0);
}

bool Scene::hasWindow(uint64 id) const {
	for (uint i = 0; i < _windows.size(); ++i) {
		if (_windows[i].id == id)
			return true;
	}
	return false;
}

bool Scene::windowBounds(uint64 id, int32 &left, int32 &top, int32 &right, int32 &bottom) const {
	left = top = right = bottom = 0;
	for (uint i = 0; i < _windows.size(); ++i) {
		const Window &window = _windows[i];
		if (window.id != id)
			continue;
		for (uint j = 0; j < window.parts.size(); ++j) {
			const GraphicPart &part = window.parts[j];
			left = j ? MIN<int32>(left, part.x) : part.x;
			top = j ? MIN<int32>(top, part.y) : part.y;
			right = j ? MAX<int32>(right, int32(part.x) + part.graphic->width) : int32(part.x) + part.graphic->width;
			bottom = j ? MAX<int32>(bottom, int32(part.y) + part.graphic->height) : int32(part.y) + part.graphic->height;
		}
		return true;
	}
	return false;
}

bool Scene::windowRowCoverage(uint64 id, int y, int32 &left, int32 &right, bool &hasInk) const {
	for (uint i = 0; i < _windows.size(); ++i) {
		const Window &window = _windows[i];
		if (window.id != id || window.parts.size() != 1)
			continue;
		const GraphicPart &part = window.parts[0];
		const Graphic &graphic = *part.graphic;
		if (y < part.y || y >= part.y + graphic.height)
			return false;
		left = part.x;
		right = part.x + graphic.width;
		const byte *scanline = &graphic.coverage[(y - part.y) * graphic.width];
		hasInk = memchr(scanline, 1, graphic.width) != nullptr;
		return true;
	}
	return false;
}

void Scene::closeWindow(uint64 id) {
	for (uint i = 0; i < _windows.size(); ++i) {
		if (_windows[i].id == id) {
			invalidate(_windows[i]);
			discardWindow(i);
			return;
		}
	}
}

void Scene::clear() {
	// Native view cleanup removes records without erasing the displayed pixels.
	while (!_windows.empty())
		discardWindow(_windows.size() - 1);
}

void Scene::discardOrpheoScreen() {
	_windows.swap(_orpheoScreen.windows);
	clear();
	_windows.swap(_orpheoScreen.windows);
	_orpheoScreen.surface.free();
}

bool Scene::saveOrpheoScreen(bool mac) {
	// The panels have their own window lists. Mac keeps the first
	// saved scene if a second panel replaces one already on screen.
	if (_orpheoScreen.surface.getPixels()) {
		if (mac) {
			clear();
			return true;
		}
		discardOrpheoScreen();
	}
	if (!present())
		return false;
	_orpheoScreen.windows.swap(_windows);
	_orpheoScreen.surface.copyFrom(_surface);
	memcpy(_orpheoScreen.palette, _palette, sizeof(_palette));
	memcpy(_orpheoScreen.paletteSource, _paletteSource, sizeof(_paletteSource));
	return true;
}

bool Scene::restoreOrpheoScreen(uint32 effect) {
	if (!_orpheoScreen.surface.getPixels())
		return true;
	clear();
	_windows.swap(_orpheoScreen.windows);
	const Common::Rect screen(640, 480);
	_surface.copyRectToSurface(_orpheoScreen.surface, 0, 0, screen);
	_orpheoScreen.surface.free();
	memcpy(_pendingPalette, _orpheoScreen.palette, sizeof(_pendingPalette));
	for (uint i = 0; i < ARRAYSIZE(_pendingWrites); ++i)
		_pendingWrites[i] = true;
	_hasPendingPalette = true;
	_redraw.clear();
	_damage.clear();
	_damage.push_back(screen);
	const bool restored = update(effect);
	memcpy(_paletteSource, _orpheoScreen.paletteSource, sizeof(_paletteSource));
	return restored;
}

void Scene::putWindow(uint64 id, uint16 layer, const Common::Array<GraphicPart> &parts, bool usePalette, bool opaque) {
	Window window;
	window.id = id;
	window.layer = layer;
	window.usePalette = usePalette;
	window.opaque = opaque;
	window.parts = parts;
	for (uint i = 0; i < parts.size(); ++i)
		++parts[i].graphic->references;
	invalidate(window);
	for (uint i = 0; i < _windows.size(); ++i) {
		if (_windows[i].id != id)
			continue;
		const uint16 oldLayer = _windows[i].layer;
		invalidate(_windows[i]);
		discardWindow(i);
		if (oldLayer == layer) {
			_windows.insert_at(i, window);
			return;
		}
		break;
	}
	// Lower layers are in front; a new equal-layer window is also in front.
	uint position = 0;
	while (position < _windows.size() && _windows[position].layer > layer)
		++position;
	while (position < _windows.size() && _windows[position].layer == layer)
		++position;
	_windows.insert_at(position, window);
}

void Scene::stagePalette(const Graphic &graphic, bool immediate) {
	if (graphic.hasPalette) {
		memcpy(_pendingPalette, graphic.palette, sizeof(_pendingPalette));
		memcpy(_pendingWrites, graphic.paletteWrites, sizeof(_pendingWrites));
		_hasPendingPalette = true;
	}
	if (immediate && !_offscreenDepth)
		installPalette();
}

bool Scene::openGraphic(uint64 id, uint16 resource, int16 x, int16 y, uint16 layer,
		uint32 effect, bool opaque, bool hideCursor) {
	if (!supportsEffect(effect))
		return fail("Graphic transition effects are not implemented", true);
	const uint32 started = _clock.ticks();
	const bool wasVisible = CursorMan.isVisible();
	if (hideCursor)
		CursorMan.showMouse(false);
	compose();
	Graphic *graphic = loadGraphic(resource);
	bool result = graphic != nullptr;
	if (graphic) {
		stagePalette(*graphic);
		Common::Array<GraphicPart> parts;
		GraphicPart part;
		part.graphic = graphic;
		part.x = x;
		part.y = y;
		parts.push_back(part);
		// Reopening a static graphic reinserts it in front of equal-layer windows.
		closeWindow(id);
		putWindow(id, layer, parts, true, opaque);
		releaseGraphic(graphic);
		result = present(effect);
	}
	if (hideCursor)
		CursorMan.showMouse(wasVisible);
	_clock.exclude(started);
	return result;
}

void Scene::compose() {
	if (_redraw.empty())
		return;
	Common::Array<Common::Array<Common::Rect> > clips;
	clips.resize(_windows.size());
	Common::Array<Common::Rect> remaining = _redraw;
	for (int i = int(_windows.size()) - 1; i >= 0; --i) {
		const Common::Rect bounds = clippedBounds(_windows[i]);
		Common::Array<Common::Rect> next;
		for (uint r = 0; r < remaining.size(); ++r) {
			const Common::Rect &rect = remaining[r];
			Common::Rect overlap = rect;
			overlap.clip(bounds);
			if (!overlap.isEmpty())
				clips[i].push_back(overlap);
			if (!_windows[i].opaque || overlap.isEmpty()) {
				next.push_back(rect);
				continue;
			}
			if (rect.top < overlap.top)
				next.push_back(Common::Rect(rect.left, rect.top, rect.right, overlap.top));
			if (overlap.bottom < rect.bottom)
				next.push_back(Common::Rect(rect.left, overlap.bottom, rect.right, rect.bottom));
			if (rect.left < overlap.left)
				next.push_back(Common::Rect(rect.left, overlap.top, overlap.left, overlap.bottom));
			if (overlap.right < rect.right)
				next.push_back(Common::Rect(overlap.right, overlap.top, rect.right, overlap.bottom));
		}
		remaining = next;
	}
	// Uncovered canvas is retained; removing a window is not a black fill.
	for (uint i = 0; i < _windows.size(); ++i) {
		const Window &window = _windows[i];
		for (uint r = 0; r < clips[i].size(); ++r) {
			const Common::Rect &rect = clips[i][r];
			for (uint j = 0; j < window.parts.size(); ++j) {
				const GraphicPart &part = window.parts[j];
				const Graphic &graphic = *part.graphic;
				const int left = MAX<int>(rect.left, part.x);
				const int top = MAX<int>(rect.top, part.y);
				const int right = MIN<int>(rect.right, int(part.x) + graphic.width);
				const int bottom = MIN<int>(rect.bottom, int(part.y) + graphic.height);
				if (left >= right || top >= bottom)
					continue;
				if (window.usePalette)
					stagePalette(graphic);
				blitGraphic(graphic, part.x, part.y, Common::Rect(left, top, right, bottom), window.opaque);
			}
		}
	}
	for (uint r = 0; r < _redraw.size(); ++r)
		includeRect(_damage, _redraw[r]);
	_redraw.clear();
}

void Scene::installPalette() {
	if (!_hasPendingPalette)
		return;
	// Only the last packed update in an offscreen batch is installed.
	memcpy(_paletteSource, _pendingPalette, sizeof(_paletteSource));
	const uint first = _windowsPalette ? 10 : 0;
	const uint end = _windowsPalette ? 246 : 256;
	for (uint i = first; i < end; ++i) {
		if (_pendingWrites[i])
			memcpy(_palette + i * 3, _pendingPalette + i * 3, 3);
	}
	_hasPendingPalette = false;
	_system.getPaletteManager()->setPalette(_palette, 0, 256);
}

bool Scene::grayMap(byte *map, const byte *palette) {
	for (int i = 0; i < 256; ++i)
		map[i] = i;
	const int first = _windowsPalette ? 10 : 2;
	int last = first - 1;
	for (int i = first; i < 255; ++i) {
		const byte *rgb = palette + i * 3;
		if (rgb[0] != rgb[1] || rgb[0] != rgb[2])
			break;
		last = i;
	}
	// The native path has no defined search range without an initial gray entry.
	if (_windowsPalette && last < first)
		return fail("Transition palette has no gray ramp");
	if (last == 254)
		return true;
	for (int i = _windowsPalette ? 1 : last + 1; i < 255; ++i) {
		if (i >= first && i <= last)
			continue;
		const byte *rgb = palette + i * 3;
		const int value = (307 * rgb[0] + 604 * rgb[1] + 113 * rgb[2]) >> 10;
		// DOS and Macintosh also have black at index 255. It wins ties.
		int distance = _windowsPalette ? 1000 : value;
		if (!_windowsPalette)
			map[i] = 255;
		for (int j = first; j <= last; ++j) {
			const int delta = ABS(value - palette[j * 3]);
			if (delta < distance) {
				distance = delta;
				map[i] = j;
			}
		}
	}
	return true;
}

void Scene::reveal(const Common::Rect &bounds, const Graphics::Surface &source,
		const byte *map, int step, int phase, byte fill) {
	int carry = 0;
	for (int y = bounds.top; y < bounds.bottom; ++y) {
		const byte *src = (const byte *)source.getBasePtr(bounds.left, y);
		byte *dst = (byte *)_visible.getBasePtr(bounds.left, y);
		while (carry < bounds.width() && carry + phase < bounds.width()) {
			const int x = carry + phase;
			// Windows skips zero even in the single-pass path; Mac does not always.
			if (fill)
				dst[x] = fill;
			else if (src[x])
				dst[x] = map[src[x]];
			carry += step;
		}
		carry -= bounds.width();
	}
}

void Scene::copyToScreen() {
	// The effect modifies the bounding box, but host copies use the dirty shape.
	for (uint i = 0; i < _damage.size(); ++i) {
		const Common::Rect &rect = _damage[i];
		_system.copyRectToScreen(_visible.getBasePtr(rect.left, rect.top), _visible.pitch,
			rect.left, rect.top, rect.width(), rect.height());
	}
	_system.updateScreen();
}

void Scene::pixelate(const Common::Rect &bounds,
		const Graphics::Surface &source, uint ticks, byte fill) {
	byte map[256];
	for (uint i = 0; i < 256; ++i)
		map[i] = i;
	static const byte kDissolvePassOrder[15][15] = {
		{0}, {0, 1}, {0, 2, 1}, {0, 3, 2, 1},
		{0, 3, 2, 1, 4}, {0, 3, 2, 5, 1, 4},
		{0, 3, 2, 5, 1, 4, 6},
		{0, 3, 7, 2, 5, 1, 4, 6},
		{0, 3, 7, 2, 5, 1, 8, 4, 6},
		{0, 3, 7, 2, 5, 1, 8, 4, 9, 6},
		{0, 3, 7, 2, 10, 5, 1, 8, 4, 9, 6},
		{0, 3, 11, 7, 2, 10, 5, 1, 8, 4, 9, 6},
		{0, 3, 11, 7, 2, 10, 5, 1, 12, 8, 4, 9, 6},
		{0, 3, 11, 7, 2, 13, 10, 5, 1, 12, 8, 4, 9, 6},
		{0, 3, 11, 7, 2, 14, 10, 5, 1, 12, 8, 4, 9, 13, 6}
	};
	uint passes = MIN<uint>(15, ticks * 30720 / (bounds.width() * bounds.height()));
	while (passes > 1 && bounds.width() % passes == 0)
		--passes;
	passes = MAX<uint>(1, passes);
	const uint delay = (((ticks << 10) / passes) + 512) >> 10;
	const uint32 start = _system.getMillis();
	const uint32 fraction = (uint64(start) << 8) % 4266;
	for (uint i = 0; i < passes; ++i) {
		reveal(bounds, source, map, passes, kDissolvePassOrder[passes - 1][i], fill);
		if (passes > 1) {
			// Preserve the native first deadline of one tick, also across millis wrap.
			while (((uint64(uint32(_system.getMillis() - start)) << 8) + fraction) / 4266 < 1 + i * delay)
				_system.delayMillis(1);
		}
		copyToScreen();
	}
}

// The native blitter clips each pass to the dirty region. Leave the gaps
// untouched even when two moving images share a larger bounding rectangle.
void Scene::slideBlit(const Graphics::Surface &source, const Common::Rect &bounds,
		const Common::Point &from, const Common::Point &to) {
	if (&source == &_visible && from == to)
		return;
	Common::Rect rect = bounds;
	rect.translate(to.x, to.y);
	rect.clip(bounds);
	const int dx = from.x - to.x;
	const int dy = from.y - to.y;
	byte scanline[640];
	for (int row = 0; row < rect.height(); ++row) {
		// Downward moves read bottom-up. Horizontal moves keep the source
		// row intact when partially overlapping dirty rectangles share it.
		const int y = dy < 0 ? rect.bottom - 1 - row : rect.top + row;
		const byte *pixels = (const byte *)source.getBasePtr(0, y + dy);
		if (&source == &_visible && dx) {
			memcpy(scanline, pixels, source.w);
			pixels = scanline;
		}
		for (uint i = 0; i < _damage.size(); ++i) {
			const Common::Rect &clip = _damage[i];
			const int left = MAX<int>(rect.left, clip.left);
			const int right = MIN<int>(rect.right, clip.right);
			if (y >= clip.top && y < clip.bottom && left < right)
				memcpy(_visible.getBasePtr(left, y), pixels + left + dx, right - left);
		}
	}
}

void Scene::slide(const Common::Rect &bounds, uint kind) {
	// Effects 6-9 slide the new picture over the old, 10-13 push both
	// pictures, and 14-17 move the outgoing picture over the new one.
	static const int8 kSlideDirections[4][2] = {{-1, 0}, {1, 0}, {0, 1}, {0, -1}};
	const int8 *direction = kSlideDirections[(kind - 6) % 4];
	const Common::Point extent(direction[0] * bounds.width(), direction[1] * bounds.height());
	const int passes = CLIP(1499999 / (bounds.width() * bounds.height()), 1, 15);
	const int delay = (((30 << 10) / passes) + 512) >> 10;
	const Common::Point step(-extent.x / passes, -extent.y / passes);
	Common::Point outgoing;
	Common::Point incoming = kind < 14 ? extent : Common::Point();
	const uint32 start = _clock.ticks();
	for (int i = 0; i < passes; ++i) {
		const Common::Point previous = outgoing;
		if (kind >= 10)
			outgoing += step;
		if (kind < 14)
			incoming += step;
		const uint32 due = 1 + i * delay;
		if (_clock.ticks() - start > due)
			continue;
		if (kind >= 14)
			slideBlit(_surface, bounds, Common::Point(), incoming);
		if (kind >= 10)
			slideBlit(_visible, bounds, previous, outgoing);
		if (kind < 14)
			slideBlit(_surface, bounds, Common::Point(), incoming);
		while (_clock.ticks() - start < due)
			_system.delayMillis(1);
		copyToScreen();
	}
}

bool Scene::supportsEffect(uint32 effect) {
	const uint32 base = effect & ~0x00100000U;
	return base <= 17 || base == 0x01000001 || base == 0x06000000 || base == 0x06000001;
}

bool Scene::update(uint32 effect) {
	if (!supportsEffect(effect))
		return fail("Screen transition effect is not implemented", true);
	if (_damage.empty())
		return true;
	Common::Rect bounds = _damage[0];
	for (uint i = 1; i < _damage.size(); ++i)
		bounds.extend(_damage[i]);
	uint32 ticks = _dissolveTicks;
	if (!ticks)
		ticks = (effect & 0x00100000) ? 15 : 30;
	if ((effect >> 24) == 1)
		pixelate(bounds, _visible, ticks, _windowsPalette ? 10 : 255);
	const bool gray = (effect >> 24) == 6;
	if (gray) {
		byte map[256];
		if (!grayMap(map, _paletteSource))
			return false;
		reveal(bounds, _visible, map, 1, 0);
		copyToScreen();
	}
	installPalette();
	const uint kind = effect & 0xfffff;
	if (kind != 1) {
		// Effects 2 through 5 also use an immediate copy on Windows.
		if (kind >= 6)
			slide(bounds, kind);
		for (uint i = 0; i < _damage.size(); ++i) {
			const Common::Rect &rect = _damage[i];
			for (int y = rect.top; y < rect.bottom; ++y)
				memcpy(_visible.getBasePtr(rect.left, y), _surface.getBasePtr(rect.left, y), rect.width());
		}
		copyToScreen();
	} else {
		pixelate(bounds, _surface, ticks);
	}
	_damage.clear();
	return true;
}

bool Scene::closeGraphic(uint64 id, uint32 effect) {
	if (!supportsEffect(effect))
		return fail("Graphic transition effects are not implemented", true);
	const uint32 started = _clock.ticks();
	compose();
	closeWindow(id);
	const bool result = present(effect);
	_clock.exclude(started);
	return result;
}

bool Scene::present(uint32 effect) {
	compose();
	if (!_offscreenDepth && !update(effect)) {
		_unsupported = true;
		return false;
	}
	return true;
}

bool Scene::offScreen() {
	if (_offscreenDepth == 0xffffffffU)
		return fail("Offscreen nesting overflow");
	if (!present())
		return false;
	++_offscreenDepth;
	return true;
}

bool Scene::onScreen(uint32 effect) {
	if (!_offscreenDepth)
		return true;
	if (_offscreenDepth == 1 && !supportsEffect(effect))
		return fail("Screen transition effects are not implemented", true);
	compose();
	if (_offscreenDepth == 1 && !update(effect)) {
		_unsupported = true;
		return false;
	}
	--_offscreenDepth;
	return true;
}

bool Scene::finishBatch() {
	_offscreenDepth = 0;
	return present();
}

} // End of namespace VNM
