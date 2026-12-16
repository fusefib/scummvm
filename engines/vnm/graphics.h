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

#ifndef VNM_GRAPHICS_H
#define VNM_GRAPHICS_H

#include "common/array.h"
#include "common/str.h"
#include "graphics/surface.h"

namespace Common {
class SeekableReadStream;
class WriteStream;
}

class OSystem;

namespace VNM {

class Clock;
class ResourceFile;

struct Graphic {
	uint16 id;
	uint16 width;
	uint16 height;
	uint references;
	Common::Array<byte> pixels;
	Common::Array<byte> coverage; // Empty means full coverage. A mask can paint the color key.
	byte palette[768];
	bool paletteWrites[256];
	bool hasPalette;

	// Return a diagnostic on failure, or nullptr on success.
	const char *readPalette(Common::SeekableReadStream &stream);
	const char *readRaster(Common::SeekableReadStream &stream, bool packet);
	bool covers(uint32 index) const { return coverage.empty() || coverage[index]; }
};

struct GraphicPart {
	Graphic *graphic;
	int16 x;
	int16 y;
};

class Scene {
public:
	Scene(ResourceFile &resources, OSystem &system, Clock &clock, bool windowsPalette = true,
			bool alphaDissolves = false);
	~Scene();
	static bool supportsEffect(uint32 effect);
	void setDissolveTicks(uint32 ticks) { _dissolveTicks = ticks; }
	void smoothNextSlide() { _smoothNextSlide = true; }
	void preserveOrderedDissolves(bool preserve) { _preserveOrderedDissolves = preserve; }
	bool transitioning() const { return _dissolve.passes || _slide.kind; }
	void advanceTransition();
	void excludeDrawTime(uint32 started);

	Graphic *loadGraphic(uint16 id);
	void releaseGraphic(Graphic *graphic);
	bool readGraphicHeader(Common::SeekableReadStream &stream, Graphic &graphic, uint16 &flags);
	void stagePalette(const Graphic &graphic, bool immediate = false);
	bool readRaster(Common::SeekableReadStream &stream, Graphic &graphic, bool packet);
	bool openGraphic(uint64 id, uint16 resource, int16 x, int16 y, uint16 layer, uint32 effect = 0,
		bool opaque = false, bool hideCursor = false);
	bool closeGraphic(uint64 id, uint32 effect);
	bool drawIndianRegion(int16 x, int16 y, uint16 width, uint16 height, uint32 color, uint32 effect);
	Graphics::Surface *paintArea(int x, int y, uint16 width, uint16 height, byte color);
	bool drawGraphic(uint16 resource, int16 x, int16 y, uint32 effect);
	void drawOrpheoFrame(const Graphic &frame, int16 x, int16 y, bool enlarged);
	void setOrpheoMacPalette(bool white);
	void drawOrpheoSprite(const Graphic &frame, int x, int y, Graphics::Surface *backdrop, Common::Rect &previous);
	void captureSaveThumbnail();
	bool writeSaveThumbnail(Common::WriteStream &out) const;
	bool saveOrpheoScreen(bool mac);
	bool restoreOrpheoScreen(uint32 effect);
	void discardOrpheoScreen();
	bool offScreen();
	bool onScreen(uint32 effect);
	bool finishBatch();
	bool present(uint32 effect = 0, bool ordered = false);
	const Graphics::Surface &visibleSurface() const { return _visible; }
	const byte *displayPalette() const { return _palette; }
	void presentIndexedSurface(const Graphics::Surface &surface);
	void useSceneCursorPalette(bool enable);
	void printIndianArtwork() const;
	bool unsupported() const { return _unsupported; }
	void putWindow(uint64 id, uint16 layer, const GraphicPart &part,
		bool usePalette = false, bool opaque = false);
	void putWindow(uint64 id, uint16 layer, Common::Array<GraphicPart> parts,
		bool usePalette = false, bool opaque = false);
	void closeWindow(uint64 id);
	bool hasWindow(uint64 id) const;
	bool windowBounds(uint64 id, int32 &left, int32 &top, int32 &right, int32 &bottom) const;
	bool windowRowCoverage(uint64 id, int y, int32 &left, int32 &right, bool &hasInk) const;
	void clear();
	void compose();
	const Common::String &getError() const { return _error; }

private:
	struct Window {
		uint64 id;
		uint16 layer;
		bool usePalette;
		bool opaque;
		Common::Array<GraphicPart> parts;
	};
	struct Dissolve {
		Graphics::Surface before;
		Common::Rect bounds;
		Common::Rect blendRect;
		byte oldPalette[768];
		uint32 started;
		uint32 delay;
		uint32 tick;
		uint passes;
		uint pass;
		byte fill;
	};
	struct Slide {
		Common::Rect bounds;
		Common::Point extent, step, position;
		uint32 started;
		uint kind, delay, parts, frame, lastFrame;
	};
	ResourceFile &_resources;
	OSystem &_system;
	Clock &_clock;
	const bool _windowsPalette;
	const bool _alphaDissolves;
	bool _smoothNextSlide;
	bool _preserveOrderedDissolves;
	uint32 _offscreenDepth;
	uint32 _dissolveTicks;
	bool _unsupported;
	Graphics::Surface _surface;
	Graphics::Surface _visible;
	Graphics::Surface _saveThumbnail;
	Graphics::Surface _output;
	uint32 _colorMap[256];
	bool _sceneCursorPalette;
	Common::Array<Graphic *> _graphics;
	Common::Array<Window> _windows;
	struct {
		Graphics::Surface surface;
		Common::Array<Window> windows;
		byte palette[768];
		byte paletteSource[768];
	} _orpheoScreen;
	byte _palette[768];
	byte _paletteSource[768];
	byte _pendingPalette[768];
	bool _pendingWrites[256];
	bool _hasPendingPalette;
	bool _restoreOrpheoPalette;
	Common::Array<Common::Rect> _redraw;
	Common::Array<Common::Rect> _damage;
	Common::String _error;
	Dissolve _dissolve;
	Slide _slide;
	uint32 _drawEventStart;
	bool _excludeTransitionTime;

	bool decode(Common::SeekableReadStream &stream, Graphic &graphic);
	bool fail(const char *message, bool unsupported = false);
	void discardWindow(uint index);
	void invalidate(const Window &window);
	void invalidateRemoval(uint index);
	Common::Rect clippedBounds(const Window &window) const;
	void blitGraphic(const Graphic &graphic, int16 x, int16 y, const Common::Rect &rect, bool opaque);
	bool update(uint32 effect, bool ordered = false);
	void installPalette(bool repaint = true);
	void applyPalette(bool repaint);
	bool grayMap(byte *map, const byte *palette);
	void reveal(const Common::Rect &bounds, const Graphics::Surface &source,
		const byte *map, int step, int phase, byte fill = 0);
	bool startDissolve(const Common::Rect &bounds, uint32 ticks, bool gray, byte fill, bool ordered, bool quick);
	void startDissolvePass(const byte *grayIndices, bool blend);
	void advanceDissolve();
	void crossfade(uint alpha);
	void slideBlit(const Graphics::Surface &source, const Common::Rect &bounds,
		const Common::Point &from, const Common::Point &to);
	void startSlide(const Common::Rect &bounds, uint kind, bool smooth);
	void advanceSlide();
	void completeTransition();
	void copyDamageToVisible();
	void copyToScreen();
	void copyRectToScreen(const Common::Rect &rect);
	void copyRectToScreen(const Graphics::Surface &source, const Common::Rect &rect);
	Scene(const Scene &);
	Scene &operator=(const Scene &);
};

} // End of namespace VNM

#endif // VNM_GRAPHICS_H
