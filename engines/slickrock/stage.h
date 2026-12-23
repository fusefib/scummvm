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

#ifndef SLICKROCK_STAGE_H
#define SLICKROCK_STAGE_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/str.h"

namespace Graphics {
struct Surface;
}

namespace SlickRock {

struct Cue;
class SlickRockEngine;
class Srf;

class Stage {
public:
	explicit Stage(SlickRockEngine &engine);
	~Stage();

	void load(uint16 id, uint16 scene);
	void unload(uint16 scene);
	uint32 handle(const Common::String &port, const Common::String &command, const Cue &cue);
	bool tick(uint32 now);
	void mouse(Common::Point pos, bool down);
	void paint();
	void setMovieSprite(uint16 id, Common::Point pos);
	void updateMovieSprite(const Graphics::Surface &frame);
	const byte *palette() const { return _palette; }

private:
	friend class Inventory;

	struct Image {
		Common::Rect crop;
		Common::Array<byte> pixels;
	};
	typedef Common::SharedPtr<Image> ImagePtr;
	typedef Common::Array<ImagePtr> Frames;

	enum Kind {
		kBackdrop,
		kLayer,
		kStandin,
		kActor,
		kMovie
	};
	struct Sprite {
		Sprite(Kind kind, uint16 id, uint16 scene);
		byte pixel(int x, int y) const;

		Kind kind;
		uint16 id, scene, extension, selected;
		Common::String name, pointer;
		ImagePtr image;
		Common::Point pos, anchor;
		Common::Rect viewport;
		int z;
		bool render, mask, mirrored;
		Common::Array<Common::String> hidden;
	};

	struct Animation {
		Sprite *actor;
		Frames frames;
		Common::SharedPtr<Cue> ret;
		Common::Point start, target, step, residual;
		Common::Point control1, control2;
		int startZ, targetZ;
		int frame, progress, length, throttle, delay;
		bool reverse, random, loop, moving, curved;
	};

	struct Region {
		Common::Rect bounds;
		uint16 id, scene;
		int mask, z;
		bool hidden;
	};

	struct Dissolve {
		Sprite *sprite;
		ImagePtr target;
		Common::SharedPtr<Cue> ret;
		Common::Array<uint16> order;
		uint next;
	};

	struct Scan {
		Scan() : sprite(nullptr), row(0) {}
		Sprite *sprite;
		Common::Rect input;
		Common::Point offset;
		Image image;
		int row;
	};

	struct PalettePage {
		Common::String name;
		Common::Array<uint16> scenes;
		byte colors[768];
	};

	SlickRockEngine &_engine;
	Srf &_srf;
	Sprite *_pointerActor;
	Sprite _movieSprite;
	Common::Array<Sprite *> _sprites, _visible;
	Common::Array<Animation> _animations;
	Common::Array<Dissolve> _dissolves;
	Scan _scan;
	Common::HashMap<uint16, Frames> _preloaded;
	Common::Array<Region> _regions;
	Common::Array<byte> _screen;
	byte _palette[768];
	Common::Array<PalettePage> _pages;
	Common::Array<byte> _savedColors;
	Common::Point _mouse;
	uint16 _cursor, _scene, _hover;
	int _width, _height, _scroll, _pan;
	uint _hideDepth;
	bool _running, _cleared, _dirty, _restoreColors, _faded;
	uint32 _lastTick, _random;

	void loadPalette(uint16 id, uint16 scene = 0);
	PalettePage &acquirePalette(uint16 id, uint16 scene);
	void releasePalettes(uint16 scene);
	uint32 paletteCommand(const Common::String &command, const Cue &cue);
	ImagePtr readImage(uint16 id);
	Sprite *add(Kind kind, uint16 id, uint16 scene);
	Sprite *find(Kind kind, const Common::String &name) const;
	void show(Sprite *sprite, int z);
	void hide(Sprite *sprite);
	void loadSet(uint16 id, uint16 scene);
	Common::Point standinPosition(const Sprite &s) const;
	Common::String address(uint16 id) const;
	uint16 standinLayer(const Sprite *s) const;
	bool selectStandin(Sprite *s);
	uint32 standin(const Common::String &port, const Common::String &command, const Cue &cue);
	uint32 dissolve(Sprite *s, uint16 id, const Cue &cue);
	void advanceDissolves();
	void advanceScan();
	uint randomIndex(uint limit);
	void startTimer();
	void selectCursor(uint16 id);
	void showCursorImage(const Image &image, Common::Point hotspot);
	void stopPointer();
	void refresh();

	static Common::Rect readRect(const Common::String &text);
	static Common::Point point(const Common::String &text, int &z);
	uint32 animate(const Cue &cue, bool preload);
	uint32 startScore(Sprite *actor, uint16 score, const Cue &cue, bool pointer);
	bool loadFrames(Sprite *actor, uint16 score, Frames &frames);
	void stop(Sprite *actor);
	void advanceActors();
};

} // namespace SlickRock

#endif // SLICKROCK_STAGE_H
