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
#include "graphics/blit.h"
#include "graphics/cursorman.h"
#include "graphics/paletteman.h"

namespace VNM {

Scene::Scene(ResourceFile &resources, OSystem &system, Clock &clock, bool windowsPalette, bool alphaDissolves)
	: _resources(resources), _system(system), _clock(clock), _windowsPalette(windowsPalette), _alphaDissolves(alphaDissolves),
	_smoothNextSlide(false), _preserveOrderedDissolves(false), _offscreenDepth(0), _dissolveTicks(0),
	_unsupported(false), _sceneCursorPalette(false), _hasPendingPalette(false), _restoreOrpheoPalette(false),
	_drawEventStart(0), _excludeTransitionTime(false) {
	_dissolve.passes = 0;
	_slide.kind = 0;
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
	const Graphics::PixelFormat format = _system.getScreenFormat();
	if (format.bytesPerPixel == 2 || format.bytesPerPixel == 4)
		_output.create(_visible.w, _visible.h, format);
	applyPalette(false);
	copyRectToScreen(Common::Rect(_visible.w, _visible.h));
	_system.updateScreen();
}

Scene::~Scene() {
	discardOrpheoScreen();
	clear();
	for (uint i = 0; i < _graphics.size(); ++i)
		delete _graphics[i];
	_surface.free();
	_visible.free();
	_saveThumbnail.free();
	_output.free();
	_dissolve.before.free();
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
		if (stream.read(graphic.palette + first * 3, count * 3) != count * 3)
			return fail("Palette read failed");
		for (uint i = first; i < first + count; ++i)
			graphic.paletteWrites[i] = true;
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
	if (!packet && uint32(stride) * graphic.height > stream.size() - stream.pos())
		return fail("Truncated raw raster");
	graphic.pixels.resize(size);
	if (!packet) {
		graphic.coverage.clear();
		const uint padding = stride - graphic.width;
		const uint32 chunkSize = padding ? graphic.width : size;
		for (uint32 offset = 0; offset < size; offset += chunkSize) {
			if (stream.read(graphic.pixels.data() + offset, chunkSize) != chunkSize)
				return fail("Truncated raw raster");
			if (padding && !stream.skip(padding))
				return fail("Truncated raster padding");
		}
	} else {
		graphic.coverage.resize(size);
		memset(graphic.pixels.data(), 0, size);
		memset(graphic.coverage.data(), 0, size);
		for (uint y = 0; y < graphic.height; ++y) {
			byte *pixels = graphic.pixels.data() + y * graphic.width;
			byte *coverage = graphic.coverage.data() + y * graphic.width;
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

// Keep the parts of rect outside the clipped intersection.
static void appendExposed(Common::Array<Common::Rect> &region, const Common::Rect &rect,
		const Common::Rect &overlap) {
	if (overlap.isEmpty()) {
		region.push_back(rect);
		return;
	}
	if (rect.top < overlap.top)
		region.push_back(Common::Rect(rect.left, rect.top, rect.right, overlap.top));
	if (overlap.bottom < rect.bottom)
		region.push_back(Common::Rect(rect.left, overlap.bottom, rect.right, rect.bottom));
	if (rect.left < overlap.left)
		region.push_back(Common::Rect(rect.left, overlap.top, overlap.left, overlap.bottom));
	if (overlap.right < rect.right)
		region.push_back(Common::Rect(overlap.right, overlap.top, rect.right, overlap.bottom));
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

void Scene::invalidateRemoval(uint index) {
	// Windows redraws all overlapping survivors. DOS and Mac redraw the
	// area exposed behind the removed window. A region with no repaint
	// keeps its pixels and must not become the destination of a fade.
	if (!_windowsPalette && !index)
		return;
	Common::Array<Common::Rect> exposed;
	const Window &window = _windows[index];
	for (uint i = 0; i < window.parts.size(); ++i) {
		const GraphicPart &part = window.parts[i];
		const Common::Rect bounds = screenRect(part.x, part.y, part.graphic->width, part.graphic->height);
		if (!bounds.isEmpty())
			includeRect(exposed, bounds);
	}
	for (uint i = index + 1; !_windowsPalette && i < _windows.size() && !exposed.empty(); ++i) {
		if (!_windows[i].opaque)
			continue;
		const Common::Rect cover = clippedBounds(_windows[i]);
		Common::Array<Common::Rect> next;
		for (uint j = 0; j < exposed.size(); ++j) {
			Common::Rect overlap = exposed[j];
			overlap.clip(cover);
			appendExposed(next, exposed[j], overlap);
		}
		exposed.swap(next);
	}
	const uint layers = _windowsPalette ? _windows.size() : index;
	for (uint i = 0; i < layers; ++i) {
		if (i == index)
			continue;
		for (uint j = 0; j < _windows[i].parts.size(); ++j) {
			const GraphicPart &part = _windows[i].parts[j];
			const Common::Rect bounds = screenRect(part.x, part.y, part.graphic->width, part.graphic->height);
			for (uint k = 0; k < exposed.size(); ++k) {
				Common::Rect overlap = exposed[k];
				overlap.clip(bounds);
				if (!overlap.isEmpty())
					includeRect(_redraw, overlap);
			}
		}
	}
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
	// Orpheo's raw overlays use index 1 for transparency.
	// Wiener and Indian use index 0. Packet sprites carry their own mask.
	const byte transparent = _windowsPalette ? 0 : 1;
	const bool useKey = !opaque && !graphic.packet;
	const uint offset = (rect.top - y) * graphic.width + (rect.left - x);
	const byte *src = graphic.pixels.data() + offset;
	const int w = rect.width(), h = rect.height();
	if (graphic.coverage.empty()) {
		if (useKey)
			_surface.copyRectToSurfaceWithKey(src, graphic.width, rect.left, rect.top, w, h, transparent);
		else
			_surface.copyRectToSurface(src, graphic.width, rect.left, rect.top, w, h);
		return;
	}
	const byte *mask = graphic.coverage.data() + offset;
	byte *dst = (byte *)_surface.getBasePtr(rect.left, rect.top);
	if (!useKey) {
		Graphics::maskBlit(dst, src, mask, _surface.pitch, graphic.width, graphic.width, w, h, 1);
		return;
	}
	for (int row = 0; row < h; ++row) {
		const uint start = row * graphic.width;
		for (int col = 0; col < w; ++col) {
			if (mask[start + col] && src[start + col] != transparent)
				dst[row * _surface.pitch + col] = src[start + col];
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
	const bool ordered = grayDestination || blackDestination;
	return present(ordered ? 1 : effect, ordered);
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
			*dst = frame.covers(index) ? frame.pixels[index] : *previous;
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
		const uint row = (y - part.y) * graphic.width;
		hasInk = graphic.coverage.empty() || memchr(&graphic.coverage[row], 1, graphic.width) != nullptr;
		return true;
	}
	return false;
}

void Scene::closeWindow(uint64 id) {
	for (uint i = 0; i < _windows.size(); ++i) {
		if (_windows[i].id == id) {
			invalidateRemoval(i);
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
	const bool nested = _orpheoScreen.surface.getPixels() != nullptr;
	if (nested) {
		if (mac) {
			clear();
			return true;
		}
		discardOrpheoScreen();
	}
	if (!present())
		return false;
	if (!nested)
		captureSaveThumbnail();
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
	memcpy(_pendingPalette, _orpheoScreen.palette, sizeof(_pendingPalette));
	for (uint i = 0; i < ARRAYSIZE(_pendingWrites); ++i)
		_pendingWrites[i] = true;
	_hasPendingPalette = true;
	_restoreOrpheoPalette = true;
	_redraw.clear();
	_damage.clear();
	_damage.push_back(screen);
	const bool restored = update(effect);
	if (!restored)
		_restoreOrpheoPalette = false;
	_orpheoScreen.surface.free();
	return restored;
}

void Scene::putWindow(uint64 id, uint16 layer, const GraphicPart &part, bool usePalette, bool opaque) {
	putWindow(id, layer, Common::Array<GraphicPart>(1, part), usePalette, opaque);
}

void Scene::putWindow(uint64 id, uint16 layer, Common::Array<GraphicPart> parts, bool usePalette, bool opaque) {
	Window window;
	window.id = id;
	window.layer = layer;
	window.usePalette = usePalette;
	window.opaque = opaque;
	window.parts.swap(parts);
	for (uint i = 0; i < window.parts.size(); ++i)
		++window.parts[i].graphic->references;
	invalidate(window);
	for (uint i = 0; i < _windows.size(); ++i) {
		if (_windows[i].id != id)
			continue;
		const uint16 oldLayer = _windows[i].layer;
		invalidateRemoval(i);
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
		const GraphicPart part = {graphic, x, y};
		// Reopening a static graphic reinserts it in front of equal-layer windows.
		closeWindow(id);
		putWindow(id, layer, part, true, opaque);
		releaseGraphic(graphic);
		result = present(effect);
	}
	if (hideCursor)
		CursorMan.showMouse(wasVisible);
	excludeDrawTime(started);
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
			if (_windows[i].opaque)
				appendExposed(next, rect, overlap);
		}
		if (_windows[i].opaque)
			remaining.swap(next);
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

void Scene::useSceneCursorPalette(bool enable) {
	_sceneCursorPalette = enable;
	if (enable && _output.getPixels())
		CursorMan.replaceCursorPalette(_palette, 0, 256);
	CursorMan.disableCursorPalette(enable && !_output.getPixels());
}

void Scene::applyPalette(bool repaint) {
	if (!_output.getPixels()) {
		_system.getPaletteManager()->setPalette(_palette, 0, 256);
		return;
	}
	Graphics::convertPaletteToMap(_colorMap, _palette, 256, _output.format);
	if (_sceneCursorPalette)
		CursorMan.replaceCursorPalette(_palette, 0, 256);
	// Changing an indexed palette recolors even pixels outside the dirty area.
	if (repaint)
		copyRectToScreen(Common::Rect(_visible.w, _visible.h));
}

void Scene::installPalette(bool repaint) {
	if (!_hasPendingPalette)
		return;
	// Only the last packed update in an offscreen batch is installed.
	// A restored scene has a separate gray ramp for the next draw.
	const byte *source = _restoreOrpheoPalette ? _orpheoScreen.paletteSource : _pendingPalette;
	memcpy(_paletteSource, source, sizeof(_paletteSource));
	_restoreOrpheoPalette = false;
	const uint first = _windowsPalette ? 10 : 0;
	const uint end = _windowsPalette ? 246 : 256;
	bool changed = false;
	for (uint i = first; i < end; ++i) {
		if (_pendingWrites[i] && memcmp(_palette + i * 3, _pendingPalette + i * 3, 3)) {
			memcpy(_palette + i * 3, _pendingPalette + i * 3, 3);
			changed = true;
		}
	}
	_hasPendingPalette = false;
	if (changed || !_output.getPixels())
		applyPalette(repaint);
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
	// Keep the native pattern anchored to the enclosing rectangle. Only the
	// dirty pixels belong to the displayed image when a later palette changes.
	for (uint i = 0; i < _damage.size(); ++i) {
		const Common::Rect &rect = _damage[i];
		for (int y = rect.top; y < rect.bottom; ++y) {
			const byte *src = (const byte *)source.getBasePtr(rect.left, y);
			byte *dst = (byte *)_visible.getBasePtr(rect.left, y);
			const int offset = (y - bounds.top) * bounds.width() + rect.left - bounds.left;
			for (int x = (phase + step - offset % step) % step; x < rect.width(); x += step) {
				if (fill)
					dst[x] = fill;
				else if (src[x])
					dst[x] = map ? map[src[x]] : src[x];
			}
		}
	}
}

void Scene::copyRectToScreen(const Common::Rect &rect) {
	copyRectToScreen(_visible, rect);
}

void Scene::presentIndexedSurface(const Graphics::Surface &surface) {
	copyRectToScreen(surface, Common::Rect(surface.w, surface.h));
}

void Scene::copyRectToScreen(const Graphics::Surface &source, const Common::Rect &rect) {
	const byte *pixels = (const byte *)source.getBasePtr(rect.left, rect.top);
	if (_output.getPixels()) {
		byte *rgb = (byte *)_output.getBasePtr(rect.left, rect.top);
		Graphics::crossBlitMap(rgb, pixels, _output.pitch, source.pitch,
				rect.width(), rect.height(), _output.format.bytesPerPixel, _colorMap);
		_system.copyRectToScreen(rgb, _output.pitch, rect.left, rect.top, rect.width(), rect.height());
	} else {
		_system.copyRectToScreen(pixels, source.pitch, rect.left, rect.top, rect.width(), rect.height());
	}
}

void Scene::copyToScreen() {
	for (uint i = 0; i < _damage.size(); ++i)
		copyRectToScreen(_damage[i]);
	_system.updateScreen();
}

// A native tick is 2133/128 ms. Split off whole periods before scaling
// and keep the starting phase when the millisecond counter wraps.
static uint32 dissolveTicksSince(uint32 start, uint32 now) {
	const uint32 delta = now - start;
	const uint32 phase = (start % 2133 * 128) % 2133;
	return delta / 2133 * 128 + (delta % 2133 * 128 + phase) / 2133;
}

void Scene::crossfade(uint alpha) {
	// Blend the two displayed colors. The same index can mean different
	// colors on successive pages. Weights totaling 256 keep static text exact.
	const Common::Rect &rect = _dissolve.blendRect;
	for (int y = rect.top; y < rect.bottom; ++y) {
		const byte *from = (const byte *)_dissolve.before.getBasePtr(0, y - rect.top);
		const byte *to = (const byte *)_visible.getBasePtr(rect.left, y);
		for (int x = rect.left; x < rect.right; ++x) {
			const byte *a = _dissolve.oldPalette + *from++ * 3;
			const byte *b = _palette + *to++ * 3;
			const byte r = (a[0] * (256 - alpha) + b[0] * alpha + 128) >> 8;
			const byte g = (a[1] * (256 - alpha) + b[1] * alpha + 128) >> 8;
			const byte blue = (a[2] * (256 - alpha) + b[2] * alpha + 128) >> 8;
			_output.setPixel(x, y, _output.format.RGBToColor(r, g, blue));
		}
	}
	_system.copyRectToScreen(_output.getBasePtr(rect.left, rect.top), _output.pitch,
			rect.left, rect.top, rect.width(), rect.height());
	_system.updateScreen();
}

bool Scene::startDissolve(const Common::Rect &bounds, uint32 ticks, bool gray, byte fill, bool ordered, bool quick) {
	byte grayIndices[256];
	if (gray && !grayMap(grayIndices, _paletteSource))
		return false;
	// The original area budget gives a full-screen dissolve three passes,
	// or one immediate pass for a short effect. Keep those frame deadlines.
	uint passes = MIN<uint>(15, MIN<uint32>(ticks, 150) * 30720 / (bounds.width() * bounds.height()));
	while (passes > 1 && bounds.width() % passes == 0)
		--passes;
	passes = MAX<uint>(1, passes);
	uint32 delay = ticks / passes + (2 * (ticks % passes) >= passes);
	if (quick) {
		// End the single menu fade on tick 3 (50 ms). Indexed output
		// uses three ordered reveals on the same deadline.
		passes = 3;
		delay = 1;
	}
	const bool blend = _alphaDissolves && !ordered && _output.getPixels() &&
			passes > 1 && (quick || delay > 2);
	_dissolve.bounds = bounds;
	_dissolve.delay = delay;
	_dissolve.passes = passes;
	_dissolve.fill = fill;
	startDissolvePass(gray ? grayIndices : nullptr, blend);
	if (passes == 1)
		advanceDissolve();
	return true;
}

void Scene::startDissolvePass(const byte *grayIndices, bool blend) {
	if (blend) {
		memcpy(_dissolve.oldPalette, _palette, sizeof(_palette));
		if (!_dissolve.fill)
			installPalette(false);
		// A palette change can recolor pixels outside the dirty rectangle.
		_dissolve.blendRect = memcmp(_dissolve.oldPalette, _palette, sizeof(_palette)) ?
				_visible.getRect() : _dissolve.bounds;
		_dissolve.before.copyFrom(_visible.getSubArea(_dissolve.blendRect));
	}
	if (grayIndices) {
		// The gray underlay survives wherever the incoming picture skips zero.
		// On RGB the viewer sees a single blend into those final colors.
		reveal(_dissolve.bounds, _visible, grayIndices, 1, 0);
		if (!blend)
			copyToScreen();
	}
	_dissolve.started = _clock.millis();
	_dissolve.pass = 0;
	_dissolve.tick = 0;
	if (blend)
		reveal(_dissolve.bounds, _surface, nullptr, 1, 0, _dissolve.fill);
}

void Scene::advanceDissolve() {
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
	while (_dissolve.passes) {
		const uint passes = _dissolve.passes;
		const uint32 tick = dissolveTicksSince(_dissolve.started, _clock.millis());
		const bool blend = _dissolve.before.getPixels() != nullptr;
		if (blend) {
			const uint32 duration = 1 + (passes - 1) * _dissolve.delay;
			if (tick < duration) {
				if (tick > _dissolve.tick) {
					_dissolve.tick = tick;
					crossfade(tick * 256 / duration);
				}
				return;
			}
			copyRectToScreen(_dissolve.blendRect);
			_system.updateScreen();
			_dissolve.before.free();
		} else {
			while (_dissolve.pass < passes) {
				const uint pass = _dissolve.pass;
				if (passes > 1 && tick < 1 + pass * _dissolve.delay)
					return;
				// A cursor refresh must not expose the incoming palette
				// before the first ordered pixels are ready to display.
				if (!pass && !_dissolve.fill)
					installPalette();
				reveal(_dissolve.bounds, _surface, nullptr, passes, kDissolvePassOrder[passes - 1][pass], _dissolve.fill);
				copyToScreen();
				++_dissolve.pass;
			}
		}
		if (_dissolve.fill) {
			// Finish the black leg before installing the incoming palette.
			_dissolve.fill = 0;
			startDissolvePass(nullptr, blend);
		} else {
			completeTransition();
		}
	}
}

void Scene::advanceTransition() {
	if (_slide.kind)
		advanceSlide();
	else
		advanceDissolve();
}

void Scene::completeTransition() {
	if (_excludeTransitionTime)
		_clock.exclude(_drawEventStart);
	_excludeTransitionTime = false;
	_dissolve.passes = 0;
	_slide.kind = 0;
	_damage.clear();
}

void Scene::excludeDrawTime(uint32 started) {
	_clock.exclude(started);
	if (transitioning()) {
		_excludeTransitionTime = true;
		_drawEventStart = _clock.ticks();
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

void Scene::startSlide(const Common::Rect &bounds, uint kind, bool smooth) {
	// Effects 6-9 slide the new picture over the old, 10-13 push both
	// pictures, and 14-17 move the outgoing picture over the new one.
	static const int8 kSlideDirections[4][2] = {{-1, 0}, {1, 0}, {0, 1}, {0, -1}};
	const int8 *direction = kSlideDirections[(kind - 6) % 4];
	const Common::Point extent(direction[0] * bounds.width(), direction[1] * bounds.height());
	const int passes = CLIP(1499999 / (bounds.width() * bounds.height()), 1, 15);
	const int delay = (((30 << 10) / passes) + 512) >> 10;
	const Common::Point step(-extent.x / passes, -extent.y / passes);
	// The original moves by a whole step each time. Fill the gaps between
	// positions, except when a push would carry pixels across disjoint damage.
	const bool push = kind >= 10 && kind < 14;
	_slide.bounds = bounds;
	_slide.extent = extent;
	_slide.step = step;
	_slide.position = Common::Point();
	_slide.started = _clock.ticks();
	_slide.kind = kind;
	_slide.delay = delay;
	_slide.parts = smooth && passes > 1 && delay > 2 && (!push || _damage.size() == 1) ? delay : 1;
	_slide.frame = 0;
	_slide.lastFrame = (passes - 1) * _slide.parts;
}

void Scene::advanceSlide() {
	const uint32 tick = _clock.ticks() - _slide.started;
	if (tick < 1 + _slide.frame * _slide.delay / _slide.parts)
		return;
	// Install the palette with the first picture so a cursor refresh in
	// the meantime cannot recolor the outgoing frame.
	if (!_slide.frame)
		installPalette();
	while (_slide.frame < _slide.lastFrame && tick >= 1 + (_slide.frame + 1) * _slide.delay / _slide.parts)
		++_slide.frame;

	const int frame = _slide.frame++;
	const int parts = _slide.parts;
	const Common::Point &step = _slide.step;
	const Common::Point position(step.x + step.x * frame / parts, step.y + step.y * frame / parts);
	if (_slide.kind >= 14)
		slideBlit(_surface, _slide.bounds, Common::Point(), Common::Point());
	if (_slide.kind >= 10) {
		// A push reads from the last position actually drawn.
		const int phase = (frame + parts - 1) / parts;
		const Common::Point previous(step.x * phase, step.y * phase);
		slideBlit(_visible, _slide.bounds, _slide.kind < 14 ? _slide.position : previous, position);
	}
	if (_slide.kind < 14)
		slideBlit(_surface, _slide.bounds, Common::Point(), _slide.extent + position);
	_slide.position = position;
	copyToScreen();
	if (_slide.frame > _slide.lastFrame) {
		copyDamageToVisible();
		completeTransition();
	}
}

bool Scene::supportsEffect(uint32 effect) {
	const uint32 base = effect & ~0x00100000U;
	return base <= 17 || base == 0x01000001 || base == 0x06000000 || base == 0x06000001;
}

bool Scene::update(uint32 effect, bool ordered) {
	assert(!transitioning());
	const bool smoothSlide = _smoothNextSlide;
	_smoothNextSlide = false;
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
	const uint kind = effect & 0xfffff;
	const bool panel = kind == 1 && _orpheoScreen.surface.getPixels();
	// The only Orpheo dissolve confined to the top 40 pixels is the
	// game's hover strip. Its icons must be ready before the player clicks.
	const bool strip = kind == 1 && !_windowsPalette &&
			bounds == Common::Rect(0, 0, _surface.w, 40);
	const bool quick = panel || strip;
	const bool gray = !quick && (effect >> 24) == 6;
	// Orpheo holds a saved screen while a modal panel owns the controls.
	// Give panel changes a direct fade and copy small edits immediately.
	if (kind == 1 && (!panel || bounds.width() * bounds.height() >= _surface.w * _surface.h / 8)) {
		// Opacity is measured in 256ths. The retail scripts use at most 40 ticks.
		if (ticks > 0xffffff)
			return fail("Dissolve duration exceeds the presentation clock range");
		const byte fill = !quick && (effect >> 24) == 1 ? (_windowsPalette ? 10 : 255) : 0;
		return startDissolve(bounds, ticks, gray, fill, ordered || _preserveOrderedDissolves, quick);
	}
	if (gray) {
		byte map[256];
		if (!grayMap(map, _paletteSource))
			return false;
		reveal(bounds, _visible, map, 1, 0);
		copyToScreen();
	}
	if (kind >= 6) {
		startSlide(bounds, kind, smoothSlide);
		return true;
	}
	installPalette();
	// Effects 2 through 5 also use an immediate copy on Windows.
	copyDamageToVisible();
	_damage.clear();
	return true;
}

void Scene::copyDamageToVisible() {
	for (uint i = 0; i < _damage.size(); ++i) {
		const Common::Rect &rect = _damage[i];
		_visible.copyRectToSurface(_surface, rect.left, rect.top, rect);
	}
	copyToScreen();
}

bool Scene::closeGraphic(uint64 id, uint32 effect) {
	if (!supportsEffect(effect))
		return fail("Graphic transition effects are not implemented", true);
	const uint32 started = _clock.ticks();
	compose();
	closeWindow(id);
	const bool result = present(effect);
	excludeDrawTime(started);
	return result;
}

bool Scene::present(uint32 effect, bool ordered) {
	compose();
	return _offscreenDepth || update(effect, ordered);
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
	if (_offscreenDepth == 1 && !update(effect))
		return false;
	--_offscreenDepth;
	return true;
}

bool Scene::finishBatch() {
	_offscreenDepth = 0;
	return present();
}

} // End of namespace VNM
