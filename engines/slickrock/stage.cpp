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

#include "slickrock/stage.h"

#include "common/algorithm.h"
#include "common/events.h"
#include "common/stream.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "graphics/blit.h"
#include "graphics/cursorman.h"
#include "graphics/paletteman.h"
#include "graphics/surface.h"
#include "graphics/wincursor.h"

#include "slickrock/congo/inventory.h"
#include "slickrock/hyperman/mine.h"
#include "slickrock/script.h"
#include "slickrock/slickrock.h"
#include "slickrock/srf.h"

namespace SlickRock {

Stage::Stage(SlickRockEngine &engine)
	: _engine(engine), _srf(engine.srf()), _pointerActor(nullptr), _movieSprite(kMovie, 0, 0),
	  _cursor(0xffff), _scene(0), _hover(0),
	  _width(engine.isCongo() ? 640 : 512), _height(engine.isCongo() ? 480 : 384),
	  _scroll(0), _pan(0), _hideDepth(0), _running(false), _cleared(false), _dirty(false),
	  _restoreColors(false), _faded(false),
	  _lastTick(0), _random(1) {
	memset(_palette, 0, sizeof(_palette));
	memset(_palette + 255 * 3, 255, 3);
	if (engine.isCongo())
		memset(_palette + 254 * 3, 255, 3);
}

Stage::~Stage() {
	for (uint i = 0; i < _sprites.size(); ++i)
		delete _sprites[i];
}

Stage::Sprite::Sprite(Kind kind_, uint16 id_, uint16 scene_)
	: kind(kind_), id(id_), scene(scene_), extension(0), selected(0), z(0),
	  render(true), mask(false), mirrored(false) {
}

byte Stage::Sprite::pixel(int x, int y) const {
	if (kind == kRegion)
		return render && viewport.contains(x, y);
	if (!image)
		return 0;
	const int w = image->crop.width();
	x -= pos.x + image->crop.left;
	y -= pos.y + image->crop.top;
	// Hyperman 10:2505 reflects the hit coordinate about the exclusive
	// right edge before applying the ordinary half-open bitmap test.
	if (mirrored)
		x = w - x;
	if (x < 0 || y < 0 || x >= w || y >= image->crop.height())
		return 0;
	return image->pixels[y * w + x];
}

Common::Rect Stage::readRect(const Common::String &text) {
	int l, t, r, b;
	if (sscanf(text.c_str(), "%d %d %d %d", &l, &t, &r, &b) != 4 ||
		l < -32768 || t < -32768 || r <= l || b <= t || r > 32767 || b > 32767 ||
		r - l > 32767 || b - t > 32767)
		return Common::Rect();
	return Common::Rect(l, t, r, b);
}

void Stage::loadPalette(uint16 id, uint16 scene) {
	const int first = _srf.number(id, "ClrFirst");
	const int count = _srf.number(id, "ClrCount");
	if (first < 0 || first >= 256 || count <= 0 || count > 256 - first)
		return;

	// A Congo declaration can share a page without providing colors.
	PalettePage *page = _engine.isCongo() ? &acquirePalette(id, scene) : nullptr;
	Common::ScopedPtr<Common::SeekableReadStream> in(_srf.stream(_srf.child(id, "palette")));
	byte colors[1024];
	if (!in || !in->seek(first * 4) || in->read(colors, count * 4) != (uint)count * 4)
		return;
	for (int i = 0; i < count; ++i) {
		byte *rgb = (page ? page->colors : _palette) + (first + i) * 3;
		// RKSTAGE 2:2bb1 preserves occupied slots on a shared page.
		// The German scanner reserves 2..68 before Stcroom loads.
		if (page && (rgb[0] || rgb[1] || rgb[2]))
			continue;
		rgb[0] = colors[4 * i + 2];
		rgb[1] = colors[4 * i + 1];
		rgb[2] = colors[4 * i];
	}
	if (page && page == &_pages.back())
		memcpy(_palette, page->colors, sizeof(_palette));
}

Stage::ImagePtr Stage::readImage(uint16 id) {
	const Common::Rect crop = readRect(_srf.info(id, "CropRect"));
	const bool mask = _srf.number(id, "IsMask") != 0;
	const int w = crop.width(), h = crop.height();
	const int pitch = mask ? (w + 31) / 32 * 4 : (w + 3) & ~3;
	Common::ScopedPtr<Common::SeekableReadStream> in(_srf.stream(_srf.child(id, "dibits")));
	if (!in || !w || !h || in->size() != pitch * h) {
		warning("Invalid SlickRock image %u", id);
		return ImagePtr();
	}

	ImagePtr image(new Image());
	image->crop = crop;
	image->pixels.resize(w * h);
	Common::Array<byte> row;
	row.resize(pitch);
	for (int y = h - 1; y >= 0; --y) {
		if (in->read(row.data(), pitch) != (uint)pitch)
			return ImagePtr();
		byte *dst = &image->pixels[y * w];
		if (mask) {
			// A clear bit exposes the backdrop and receives mouse presses.
			for (int x = 0; x < w; ++x)
				dst[x] = !(row[x / 8] & (0x80 >> (x % 8)));
		} else {
			memcpy(dst, row.data(), w);
		}
	}
	return image;
}

Stage::Sprite *Stage::find(Kind kind, const Common::String &name) const {
	for (uint i = 0; i < _sprites.size(); ++i) {
		Sprite *s = _sprites[i];
		if (s->kind == kind && s->name.equalsIgnoreCase(name))
			return s;
	}
	return nullptr;
}

Stage::Sprite *Stage::add(Kind kind, uint16 id, uint16 scene) {
	Sprite *s = new Sprite(kind, id, scene);
	s->name = kind == kBackdrop ? "backdrop" : _srf.name(id);
	s->pointer = _srf.info(id, "Pointer");
	// RKSTAGE 2:7624 defaults stand-ins such as the river goggles to 10.
	s->z = _srf.number(id, "Z", kind == kStandin && _engine.isCongo() ? 10 : 0);
	_sprites.push_back(s);
	return s;
}

void Stage::hide(Sprite *sprite) {
	Common::Array<Sprite *>::iterator it = Common::find(_visible.begin(), _visible.end(), sprite);
	if (it != _visible.end()) {
		_visible.erase(it);
		_dirty = true;
	}
}

void Stage::show(Sprite *sprite, int z) {
	_dirty = true;
	if (sprite->z != z)
		hide(sprite);
	else if (Common::find(_visible.begin(), _visible.end(), sprite) != _visible.end())
		return;
	// New entries go before older ones of equal depth. Hit testing walks
	// this same list backwards, including the invisible control masks.
	sprite->z = z;
	uint i = 0;
	while (i < _visible.size() && _visible[i]->z < z)
		++i;
	_visible.insert_at(i, sprite);
}

void Stage::loadSet(uint16 id, uint16 scene) {
	// A secondary Congo group can declare another set while the foreground
	// set is still attached. RKSTAGE declines that second load.
	if (_scene)
		return;
	_scene = scene;
	loadPalette(id, scene);
	const uint start = _sprites.size();
	for (uint16 child = _srf.first(id); child; child = _srf.next(child)) {
		const Common::String type = _srf.type(child);
		if (type != ".scene.set.backdrop" && type != ".scene.set.layer")
			continue;
		Sprite *s = add(type == ".scene.set.backdrop" ? kBackdrop : kLayer, child, scene);
		s->render = _srf.number(child, "Render", 1) != 0;
		s->mask = _srf.number(child, "IsMask") != 0;
		s->image = readImage(child);
	}
	for (uint i = _sprites.size(); i > start; --i) {
		Sprite *s = _sprites[i - 1];
		if (_srf.number(s->id, "Visible", 1))
			show(s, s->z);
	}
	if (!_engine.isCongo())
		selectCursor(0);
}

void Stage::load(uint16 id, uint16 scene, const Common::String &type) {
	if (type == ".scene.set") {
		loadSet(id, scene);
	} else if (type == ".palette") {
		loadPalette(id, scene);
	} else if (type == ".actor") {
		if (_engine.isCongo())
			loadPalette(id, scene);
		// Local scores can extend a persistent actor, as in the Laboratory.
		Sprite *actor = find(kActor, _srf.name(id));
		if (actor)
			actor->extension = id;
		else
			add(kActor, id, scene);
	} else if (type == ".standin") {
		Sprite *s = add(kStandin, id, scene);
		s->viewport = readRect(_srf.info(id, "Viewport"));
		if (_engine.isCongo()) {
			loadPalette(id, scene);
			s->pos = point(_srf.info(id, "Origin"), s->z);
			if (_srf.number(id, "Visible"))
				selectStandin(s);
		} else if (_srf.number(id, "Visible", 1)) {
			// Hyperman registers the stand-in before selecting its image.
			show(s, s->z);
		}
	} else if (type == ".mouseregion") {
		// RKSTAGE 3:7d22 also registers regions in the render list.
		// Visibility changes leave their position among equal depths intact.
		Sprite *s = add(kRegion, id, scene);
		s->viewport = readRect(_srf.info(id, "Rectangle"));
		s->render = _srf.number(id, "Visible", 1) != 0;
		show(s, _srf.number(id, "Z", 10));
	}
}

void Stage::unload(uint16 scene) {
	if (_engine.isCongo())
		releasePalettes(scene);
	if (scene == _scene) {
		// In Congo the PDA and other scene groups outlive the room.
		// Hyperman resets the whole set, including persistent root actors.
		if (!_engine.isCongo()) {
			_animations.clear();
			_dissolves.clear();
			_hiddenLayers.clear();
			_visible.clear();
		}
		_preloaded.clear();
		_cleared = _dirty = false;
		_scroll = _pan = _scene = 0;
	}
	for (uint i = _sprites.size(); i > 0; --i) {
		Sprite *s = _sprites[i - 1];
		if (s->scene == scene) {
			if (s == _pointerActor)
				stopPointer();
			if (s == _scan.sprite)
				_scan = Scan();
			if (_hover == s->id) {
				// RKDIRECT 1:26fc lets PACURS retire the old arrow
				// even when the mouse hasn't moved since the segue.
				if (_srf.number(s->id, "MouseEventMask") & 0x200) {
					Cue leave(s->name, "mouse leave");
					_engine.send(leave);
				}
				_hover = 0;
			}
			hide(s);
			stop(s);
			delete s;
			_sprites.remove_at(i - 1);
		} else if (s->kind == kActor && !_scene && !_engine.isCongo()) {
			s->extension = 0;
			s->image.reset();
		} else if (s->extension && _srf.child(scene, s->name) == s->extension) {
			s->extension = 0;
		}
	}
	if (!_engine.isCongo() && !_scene && _animations.empty())
		_running = false;
}

Common::Point Stage::standinPosition(const Sprite &s) const {
	Common::Point pos = s.pos;
	const Common::String x = _srf.info(s.id, "Position.x");
	const Common::String y = _srf.info(s.id, "Position.y");
	if (!x.empty())
		pos.x = _engine.value(x);
	if (!y.empty())
		pos.y = _engine.value(y);
	return pos;
}

Common::String Stage::address(uint16 id) const {
	Common::String result;
	for (int i = 0;; ++i) {
		Common::String name = _srf.info(id, Common::String::format("Variable.%d", i));
		if (name.empty())
			break;
		result += Common::String::format(i ? ".%d" : "%d", (int)_engine.value(name));
	}
	return result.empty() ? "0" : result;
}

uint16 Stage::standinLayer(const Sprite *s) const {
	const Common::String key = address(s->id);
	for (uint16 id = _srf.first(s->id); id; id = _srf.next(id)) {
		if (_srf.type(id) == ".standin.layer" && _srf.info(id, "address", _srf.name(id)) == key)
			return id;
	}
	return 0;
}

bool Stage::selectStandin(Sprite *s) {
	const uint16 id = standinLayer(s);
	if (!id)
		return false;
	if (s->selected != id) {
		ImagePtr image = readImage(id);
		if (!image)
			return false;
		s->image = image;
		s->selected = id;
		if (!_engine.isCongo())
			loadPalette(s->id);
	}
	// A refresh at the same position must not undo a hide. The Terrarium
	// refreshes the hidden card while retaining the selected animal.
	const Common::Point pos = standinPosition(*s);
	if (_engine.isCongo() || pos != s->pos) {
		s->pos = pos;
		show(s, s->z);
	} else {
		_dirty = true;
	}
	return true;
}

uint Stage::randomIndex(uint limit) {
	// RKSTAGE shares a CRT sequence between dissolves and random scores.
	_random = _random * 214013U + 2531011U;
	return limit * ((_random >> 16) & 0x7fff) / 32767;
}

uint32 Stage::dissolve(Sprite *s, uint16 id, const Cue &cue) {
	if (s->selected == id)
		return 0;
	ImagePtr target;
	if (id) {
		target = readImage(id);
		if (!target || (s->image && s->image->crop != target->crop))
			return 0xa6;
		if (!s->image) {
			s->image.reset(new Image());
			s->image->crop = target->crop;
			s->image->pixels.resize(target->pixels.size(), 0);
		}
		loadPalette(s->id);
	} else if (!s->image) {
		return 0;
	}

	s->selected = id;
	show(s, s->z);
	_dissolves.resize(_dissolves.size() + 1);
	Dissolve &d = _dissolves.back();
	d.sprite = s;
	d.target = target;
	d.ret = cue.ret;
	d.next = 0;

	// RKSTAGE 14:0052..02fa shuffles offsets into the original padded DIB.
	const int pitch = (s->image->crop.width() + 3) & ~3;
	const uint count = MIN(3193, pitch * s->image->crop.height());
	d.order.resize(count);
	for (uint i = 0; i < count; ++i)
		d.order[i] = i;
	_random = _engine.now() & 0xffff;
	for (uint swaps = 0; swaps < count * 2;) {
		uint a = randomIndex(count - 1);
		uint b = randomIndex(count - 1);
		if (a != b) {
			SWAP(d.order[a], d.order[b]);
			++swaps;
		}
	}
	startTimer();
	return d.ret ? 1 : 0;
}

void Stage::advanceDissolves() {
	for (uint i = _dissolves.size(); i > 0; --i) {
		Dissolve &d = _dissolves[i - 1];
		Image &image = *d.sprite->image;
		const int w = image.crop.width(), h = image.crop.height();
		const int pitch = (w + 3) & ~3;
		// 19:0029 visits each chosen offset in every block before advancing
		// to the next one. Flag 1 clears those pixels instead of copying.
		uint end = MIN<uint>(d.next + 172, d.order.size());
		while (d.next < end) {
			for (int pos = d.order[d.next]; pos < pitch * h; pos += d.order.size()) {
				int x = pos % pitch;
				if (x >= w)
					continue;
				int index = (h - 1 - pos / pitch) * w + x;
				image.pixels[index] = d.target ? d.target->pixels[index] : 0;
			}
			++d.next;
		}
		_dirty = true;
		if (d.next == d.order.size()) {
			if (!d.target) {
				hide(d.sprite);
				d.sprite->image.reset();
			}
			if (d.ret)
				_engine.post(*d.ret);
			_dissolves.remove_at(i - 1);
		}
	}
}

void Stage::advanceScan() {
	if (!_scan.sprite)
		return;

	// Congo RKSTAGE 2:8c50 samples the mouse once per sweep. The view and
	// the source crop have different top edges, so retain both origins.
	const Common::Rect &view = _scan.image.crop;
	const int w = view.width(), h = view.height();
	if (!_scan.row) {
		const Common::Rect &input = _scan.input;
		_scan.offset.x = CLIP(_mouse.x - input.left - (w + 1) / 2, 0, input.width() - w);
		_scan.offset.y = CLIP(_mouse.y - input.top - (h + 1) / 2, 0, input.height() - h);
	}

	// Each tick replaces ten rows and draws a white line over the next
	// row (2:9fe6, 2:a2b9). Other bands retain the preceding sweep.
	const int end = MIN(_scan.row + 10, h);
	byte *dst = &_scan.image.pixels[_scan.row * w];
	for (int y = _scan.row; y < end; ++y) {
		for (int x = 0; x < w; ++x)
			*dst++ = _scan.sprite->pixel(view.left + _scan.offset.x + x, view.top + _scan.offset.y + y);
	}
	if (end < h)
		memset(dst, 255, w);
	_scan.row = end == h ? 0 : end;
	_dirty = true;
}

uint32 Stage::standin(const Common::String &port, const Common::String &command, const Cue &cue) {
	Sprite *s = find(kStandin, cue.get("StaI", cue.get("ResI")));
	if (!s)
		return 0xa6;
	if (command == "refresh" || command == "dissolve") {
		for (uint i = 0; i < _dissolves.size(); ++i) {
			if (_dissolves[i].sprite == s)
				return 0;
		}
	}
	if (port == "$stage.standin.layer") {
		// Only the Microscope hides individual labels, once on entry.
		// It tests the new address before refreshing the picture.
		if (command == "hide") {
			const uint16 id = _srf.child(s->id, cue.get("ValZ"));
			if (id)
				_hiddenLayers.push_back(id);
		} else if (command == "invisible?") {
			const uint16 id = standinLayer(s);
			if (Common::find(_hiddenLayers.begin(), _hiddenLayers.end(), id) != _hiddenLayers.end())
				return 0x10000;
		}
	} else if (command == "scan" && _engine.isCongo()) {
		const Common::Rect input = readRect(_srf.info(s->id, "Input"));
		if (!_scan.sprite && !s->viewport.isEmpty() && input.width() >= s->viewport.width() &&
			input.height() >= s->viewport.height() && Common::Rect(_width, _height).contains(s->viewport) &&
			selectStandin(s)) {
			_scan.sprite = s;
			_scan.input = input;
			_scan.image.crop = s->viewport;
			_scan.image.pixels.resize(s->viewport.width() * s->viewport.height(), 0);
			startTimer();
		}
	} else if (command == "stop" && _engine.isCongo()) {
		if (_scan.sprite == s)
			_scan = Scan();
	} else if (command == "hide") {
		hide(s);
	} else if (command == "show") {
		hide(s);
		show(s, s->z);
	} else if (command == "move") {
		int z = s->z;
		s->pos = point(cue.get("OrgX"), z);
		show(s, z);
	} else if (command == "dissolve" && !_engine.isCongo()) {
		if (cue.number("Flag") & 1)
			return dissolve(s, 0, cue);
		const uint16 id = standinLayer(s);
		return id ? dissolve(s, id, cue) : 0;
	} else if (command == "refresh") {
		selectStandin(s);
	} else {
		warning("Unsupported SlickRock stand-in command '%s'", command.c_str());
	}
	return 0;
}

uint32 Stage::handle(const Common::String &port, const Common::String &command, const Cue &cue) {
	if (_engine.isCongo() && port == "$stage.palette")
		return paletteCommand(command, cue);
	if (port == "$stage.mouseregion") {
		Sprite *region = find(kRegion, cue.get("ResI"));
		if (!region)
			return 0;
		if (command == "is visible")
			return region->render ? 0x10000 : 0;
		if ((command == "show" || command == "hide") && region->render != (command == "show")) {
			region->render = command == "show";
			_engine.nudgeMouse();
		}
		return 0;
	}
	if (port == "$stage.pointer") {
		if (command == "set")
			return _engine.inventory().setPointer(cue);
		if (command == "hide") {
			++_hideDepth;
			// RKSTAGE 3:63b7 forces a refresh only on the first hide.
			if (_engine.isCongo() && _hideDepth == 1 && (cue.number("Flag") & 1))
				refresh();
		} else if (command == "show" && _hideDepth) {
			--_hideDepth;
			if (!_hideDepth && _engine.isCongo())
				_engine.nudgeMouse();
		}
		CursorMan.showMouse(!_hideDepth);
		g_system->updateScreen();
		return 0;
	}
	if (port == "$stage.standin" || port == "$stage.standin.layer")
		return standin(port, command, cue);
	if (command == "animate" || command == "preload")
		return animate(cue, command == "preload");
	if (port == "$stage.actor") {
		Sprite *s = find(kActor, cue.get("ActI"));
		if (s && command == "stop")
			stop(s);
		else if (s && command == "hide")
			hide(s);
	} else if (port == "$stage.layer" || command == "show layer" || command == "hide layer") {
		Sprite *s = find(kLayer, cue.get("LayI"));
		if (s) {
			if (command == "show" || command == "show layer")
				show(s, s->z);
			else
				hide(s);
		}
	} else if (command == "pan" || command == "move") {
		int z = 0;
		_pan = point(cue.get("OrgX"), z).x;
		if (command == "move")
			_scroll = _pan;
		_dirty = true;
	} else if (command == "clear") {
		_cleared = true;
		paint();
	} else if (command == "enable refresh") {
		startTimer();
	} else if (command == "refresh") {
		const bool immediate = (cue.number("Flag") & 2) != 0;
		// Congo primes an unfade with an immediate refresh. A normal
		// refresh must take the new palette even without an unfade,
		// as on the raft crossing from M40N to M42N.
		if (!immediate)
			_faded = false;
		_cleared = false;
		_dirty = true;
		if (!_running || immediate)
			refresh();
	} else {
		warning("Unsupported SlickRock stage command '%s'", command.c_str());
	}
	return 0;
}

void Stage::showCursorImage(const Image &image, Common::Point hotspot) {
	CursorMan.disableCursorPalette(true);
	CursorMan.replaceCursor(image.pixels.data(), image.crop.width(), image.crop.height(), hotspot.x, hotspot.y, 0);
	g_system->updateScreen();
}

void Stage::selectCursor(uint16 id) {
	if (id == _cursor)
		return;
	Common::ScopedPtr<Graphics::Cursor> cursor;
	if (id) {
		Common::ScopedPtr<Common::SeekableReadStream> in(_srf.stream(_srf.child(id, "pointer")));
		if (in && in->size() == 326 && in->readUint16LE() == 0 &&
			in->readUint16LE() == 2 && in->readUint16LE() == 1) {
			in->skip(4);
			uint16 x = in->readUint16LE();
			uint16 y = in->readUint16LE();
			uint32 size = in->readUint32LE();
			uint32 offset = in->readUint32LE();
			// All six supplied CURs are monochrome 32x32, with one XOR
			// and one AND plane. Validate both before entering the reader.
			if (offset == 22 && size == 304 && in->readUint32LE() == 40 &&
				in->readUint32LE() == 32 && in->readUint32LE() == 64 &&
				in->readUint16LE() == 1 && in->readUint16LE() == 1 &&
				in->seek(offset + 32) && in->readUint32LE() <= 2 && in->seek(offset))
				cursor.reset(Graphics::loadWindowsCursorFromDIB(*in, x, y));
		}
	}
	if (!cursor)
		cursor.reset(Graphics::makeDefaultWinCursor());
	CursorMan.replaceCursor(cursor.get());
	CursorMan.showMouse(true);
	g_system->updateScreen();
	_cursor = id;
}

void Stage::mouse(Common::Point pos, bool down) {
	if (_engine.windowActive() && _engine.movieWindow().contains(pos)) {
		// The AVI child window covers the stage. Drop the PDA button hand
		// when the pointer enters the film.
		if (!_engine.isCongo() && !_hideDepth)
			selectCursor(0);
		return;
	}
	_mouse = pos;
	if (_hideDepth)
		return;
	// In Congo the director sends mask-selected events synchronously.
	// An unhandled press falls through to the stage (2:6770), where
	// hover-only MoveCenter regions also receive posted clicks.
	if (_engine.isCongo() && _engine.inventory().mouse(pos, down))
		return;
	pos.x += _scroll;
	for (uint i = _visible.size(); i > 0; --i) {
		const Sprite *s = _visible[i - 1];
		if (s->kind == kMovie || !s->pixel(pos.x, pos.y))
			continue;
		if (!_engine.isCongo())
			selectCursor(s->pointer.empty() ? 0 : _srf.child(1, s->pointer));
		if (down) {
			Cue press(s->name, "mouse down");
			press.scene = _scene;
			// WORKAROUND: A second Title press can be queued behind the
			// segue. Both screens call their background "backdrop", so
			// delivering it to the new script skips the narration.
			if (!_engine.isCongo())
				press.target = _engine.scriptSerial();
			_engine.post(press);
		}
		return;
	}
	if (!_engine.isCongo())
		selectCursor(0);
}

void Stage::paint() {
	if (_engine.isCongo() && _engine.windowActive())
		return;
	const Graphics::PixelFormat format = g_system->getScreenFormat();
	const int pitch = _width * format.bytesPerPixel;
	_screen.resize(pitch * _height);
	memset(_screen.data(), 0, _width * _height);
	const Sprite *backdrop = find(kBackdrop, "backdrop");
	const int depth = _engine.isCongo() ? _engine.inventory().depth() : _engine.mine().depth();
	bool overlay = depth != 0x7fff;
	for (uint i = 0; !_cleared && i <= _visible.size(); ++i) {
		if (overlay && (i == _visible.size() || _visible[i]->z >= depth)) {
			if (_engine.isCongo())
				_engine.inventory().draw();
			else
				_engine.mine().draw(_engine, _screen.data(), _width, _height);
			overlay = false;
		}
		if (i == _visible.size())
			break;
		const Sprite &s = *_visible[i];
		if (!s.render || !s.image)
			continue;

		// RKSTAGE 7:373a samples position variables again for drawing.
		// Hits still use the origin retained by the last stand-in refresh.
		const Common::Point pos = s.kind == kStandin ? standinPosition(s) : s.pos;
		const Image &image = &s == _scan.sprite ? _scan.image : *s.image;
		Common::Rect bounds = image.crop;
		bounds.translate(pos.x, pos.y);
		Common::Rect clip = bounds;
		clip.clip(Common::Rect(_scroll, 0, _scroll + _width, _height));
		if (!s.viewport.isEmpty())
			clip.clip(s.viewport);
		if (clip.isEmpty())
			continue;
		for (int y = clip.top; y < clip.bottom; ++y) {
			const byte *src = &image.pixels[(y - bounds.top) * bounds.width()];
			byte *dst = &_screen[y * _width + clip.left - _scroll];
			for (int x = clip.left; x < clip.right; ++x, ++dst) {
				byte color = src[s.mirrored ? bounds.right - x - 1 : x - bounds.left];
				if (color)
					*dst = s.mask && backdrop ? backdrop->pixel(x, y) : color;
			}
		}
	}
	if (!format.isCLUT8()) {
		// Expand the composed stage in place, after all mask operations.
		uint32 colors[256];
		Graphics::convertPaletteToMap(colors, _palette, 256, format);
		Graphics::crossBlitMap(_screen.data(), _screen.data(), pitch, _width, _width, _height, format.bytesPerPixel, colors);
	}
	if (_engine.windowActive()) {
		// Leave the AVI child window intact when a PDA button changes.
		const Common::Rect &r = _engine.movieWindow();
		const byte *top = _screen.data() + r.top * pitch;
		g_system->copyRectToScreen(_screen.data(), pitch, 0, 0, _width, r.top);
		g_system->copyRectToScreen(top, pitch, 0, r.top, r.left, r.height());
		g_system->copyRectToScreen(top + r.right * format.bytesPerPixel, pitch, r.right, r.top, _width - r.right, r.height());
		g_system->copyRectToScreen(_screen.data() + r.bottom * pitch, pitch, 0, r.bottom, _width, _height - r.bottom);
	} else {
		if (format.isCLUT8() && !_faded)
			g_system->getPaletteManager()->setPalette(_palette, 0, 256);
		g_system->copyRectToScreen(_screen.data(), pitch, 0, 0, _width, _height);
	}
	g_system->updateScreen();
	_dirty = false;
}

void Stage::setMovieSprite(uint16 id, Common::Point pos) {
	_movieSprite.id = id;
	_movieSprite.pos = pos;
	_movieSprite.image.reset();
	if (!id) {
		hide(&_movieSprite);
		return;
	}
	// Play inserts the sprite before actors subsequently placed at the
	// same depth. Its last image stays in the list until Close.
	show(&_movieSprite, _srf.number(id, "Z", 100));
	startTimer();
}

void Stage::updateMovieSprite(const Graphics::Surface &frame) {
	if (!_movieSprite.image)
		_movieSprite.image.reset(new Image());
	Image &image = *_movieSprite.image;
	image.crop = Common::Rect(frame.w, frame.h);
	image.pixels.resize(frame.w * frame.h);
	Graphics::copyBlit(image.pixels.data(), (const byte *)frame.getPixels(),
					   frame.w, frame.pitch, frame.w, frame.h, 1);
	_dirty = true;
}

bool Stage::refresh() {
	if (_cleared)
		return false;
	if (_movieSprite.id)
		_engine.updateMovie(true);
	advanceActors();
	advanceDissolves();
	advanceScan();
	if (_scroll != _pan) {
		_scroll += CLIP(_pan - _scroll, -32, 32);
		_dirty = true;
	}
	if (!_dirty)
		return false;
	// RKSTAGE 4:1bdd samples the cursor again after moving the scene.
	if (!_engine.isCongo())
		mouse(_engine.getEventManager()->getMousePos(), false);
	paint();
	return true;
}

void Stage::startTimer() {
	if (!_running) {
		_lastTick = _engine.now();
		_running = true;
	}
}

bool Stage::tick(uint32 now) {
	// RKSTAGE allows only one outstanding refresh message.
	const uint period = _engine.isCongo() ? 100 : 83;
	const uint32 elapsed = now - _lastTick;
	if (elapsed < period)
		return false;
	_lastTick = now - elapsed % period;
	if (_running && refresh())
		return true;

	// A resize can leave part of a still scene blank. Let the backend
	// redraw even when the script hasn't enabled stage refresh.
	if (!_engine.windowActive())
		g_system->updateScreen();
	return _running;
}

} // namespace SlickRock
