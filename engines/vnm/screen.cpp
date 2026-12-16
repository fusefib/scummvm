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

#include "vnm/screen.h"
#include "common/events.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/system.h"
#include "graphics/blit.h"
#include "graphics/paletteman.h"

namespace VNM {

bool readWords(ResourceFile &file, uint16 id, uint16 *words, uint count) {
	Common::ScopedPtr<Common::SeekableReadStream> in(file.readResource(id));
	if (!in || in->size() < count * 2)
		return false;
	for (uint i = 0; i < count; ++i)
		words[i] = in->readUint16BE();
	return !in->err() && !in->eos();
}

Common::Path readPath(ResourceFile &file, uint16 id, uint offset) {
	Common::ScopedPtr<Common::SeekableReadStream> in(file.readResource(id));
	if (!in || offset >= in->size() || in->size() - offset > 64 || !in->seek(offset))
		return Common::Path();
	const Common::String name = in->readString();
	if (in->err() || in->eos() || name.contains('/') || name.contains(".."))
		return Common::Path();
	// Scene catalogues use DOS or classic Macintosh relative paths.
	if (name.hasPrefix(".\\SCENES\\"))
		return Common::Path(name.c_str() + 2, '\\');
	if (name.hasPrefix(":SCENES:"))
		return Common::Path(name.c_str() + 1, ':');
	if (name.contains('\\') || name.contains(':'))
		return Common::Path();
	return Common::Path(name);
}

Screen::Screen(OSystem &system, ResourceFile &catalog, ResourceFile &art, DisplayMode mode)
	: _system(system), _catalog(catalog), _art(art), _mac(mode == kMac) {
	_canvas.create(mode == kVGA ? 320 : 640, mode == kVGA ? 200 : 480, Graphics::PixelFormat::createFormatCLUT8());
	clear();
}

void Screen::clearButtons(uint keep) {
	_buttons.resize(keep);
	_trackHeight = 0;
	_vertical = false;
	_capture = -1;
	_pressed = false;
	_keyHeld = false;
}

void Screen::clear() {
	clearButtons();
	_grip = -1;
	_canvas.clear(_mac ? 255 : 0);
	_dirty = true;
}

bool Screen::load(Image &image, uint16 bitmap, int16 x, int16 y, bool packet) {
	Common::ScopedPtr<Common::SeekableReadStream> in(_art.readResource(bitmap));
	if (!in || image.bitmap.readRaster(*in, packet))
		return false;
	image.x = x;
	image.y = y;
	return x >= 0 && y >= 0 && x + image.bitmap.width <= _canvas.w && y + image.bitmap.height <= _canvas.h;
}

void Screen::draw(const Image &image, bool keyed) {
	const Graphic &g = image.bitmap;
	if (!g.coverage.empty())
		Graphics::maskBlit((byte *)_canvas.getBasePtr(image.x, image.y), g.pixels.data(),
				g.coverage.data(), _canvas.pitch, g.width, g.width, g.width, g.height, 1);
	else if (keyed)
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
		if (_mac) {
			// QuickDraw uses the original RGB bytes, reserving white and black.
			memcpy(colors + first * 3, graphic.palette + first * 3, (i - first) * 3);
			if (first == 0)
				memset(colors, 255, 3);
			if (i == 256)
				memset(colors + 255 * 3, 0, 3);
		} else {
			// DOS applies gamma before writing the six-bit VGA DAC. Keep
			// the original samples in the bitmap and the movie decoder.
			for (uint j = first * 3; j < i * 3; ++j) {
				const uint dac = MIN(63U, uint(64 * pow(graphic.palette[j] / 256.0, 1.0 / 1.36) + 0.5));
				colors[j] = (dac * 255 + 31) / 63;
			}
		}
		_system.getPaletteManager()->setPalette(colors + first * 3, first, i - first);
	}
}

bool Screen::palette(uint16 id) {
	Common::ScopedPtr<Common::SeekableReadStream> in(_art.readResource(id));
	Graphic colors = {};
	if (!in || colors.readPalette(*in) || in->pos() != in->size())
		return false;
	setPalette(colors);
	return true;
}

bool Screen::still(uint16 id, bool keyed, Image *retain) {
	// Club Dead's overlays carry two extra words, including the
	// packet flag. The PDA has a packet frame and raw pages.
	uint16 words[9];
	Image image;
	if (!readWords(_catalog, id, words, keyed ? 9 : 7) || words[1] != 1 ||
			!load(image, words[3], words[4], words[5], keyed && words[8]))
		return false;
	if (words[2] && !palette(words[2]))
		return false;
	draw(image, keyed);
	if (retain)
		*retain = Common::move(image);
	return true;
}

bool Screen::Image::hit(const Common::Point &pos) const {
	const int col = pos.x - x;
	const int row = pos.y - y;
	if (col < 0 || col >= bitmap.width || row < 0 || row >= bitmap.height)
		return false;
	const uint offset = row * bitmap.width + col;
	return bitmap.coverage.empty() ? bitmap.pixels[offset] != 1 : bitmap.coverage[offset] != 0;
}

void Screen::Image::clipBehind(const Image &front) {
	Common::Rect area(x, y, x + bitmap.width, y + bitmap.height);
	area.clip(Common::Rect(front.x, front.y, front.x + front.bitmap.width, front.y + front.bitmap.height));
	for (int row = area.top; row < area.bottom; ++row) {
		for (int col = area.left; col < area.right; ++col) {
			if (front.hit(Common::Point(col, row)))
				bitmap.pixels[(row - y) * bitmap.width + col - x] = 1;
		}
	}
}

void Screen::clipButtons(const Image &image) {
	// An exposed part of a door still works. Clip both states so a
	// press cannot repaint the door over the open tool.
	for (uint i = 0; i < _buttons.size(); ++i) {
		_buttons[i].up.clipBehind(image);
		_buttons[i].down.clipBehind(image);
	}
}

void Screen::drawButton(const Image &image) {
	draw(image, true);
	if (!_trackHeight || _vertical)
		return;

	// The arrows extend under the slider. Keep their current artwork
	// in the strip that restores the background when the thumb moves.
	const Graphic &g = image.bitmap;
	Common::Rect area(image.x, image.y, image.x + g.width, image.y + g.height);
	area.clip(Common::Rect(_origin, _thumb.y, _origin + _track.w, _thumb.y + _track.h));
	if (area.isEmpty())
		return;
	const byte *src = g.pixels.data() + (area.top - image.y) * g.width + (area.left - image.x);
	_track.copyRectToSurfaceWithKey(src, g.width, area.left - _origin, area.top - _thumb.y,
			area.width(), area.height(), 1);
	draw(_grip >= 0 ? _thumbDown : _thumb, true);
}

bool Screen::button(uint16 id, uint action, uint variant, bool disabled) {
	// Each variant has three bitmap IDs followed by their coordinate pairs.
	uint16 words[12 + 4 * 9];
	if (variant >= 4 || !readWords(_catalog, id, words, 12 + (variant + 1) * 9) ||
			words[1] >= 4 || variant > words[1] || words[8] != 1)
		return false;
	const uint16 *v = words + 12 + variant * 9;
	const uint phase = (disabled || words[3]) && v[2] ? 2 : 0;
	Button button = {};
	if (!load(button.up, v[phase], v[3 + phase * 2], v[4 + phase * 2]))
		return false;
	drawButton(button.up);
	if (!action)
		return true;
	button.action = action;
	button.enabled = !disabled && !words[3];
	if (!disabled) {
		if (v[1] && !load(button.down, v[1], v[5], v[6]))
			return false;
		button.key = words[10] >> 8;
		// Club Dead stores the Mac arrow characters on both discs.
		if (button.key == 0x1c)
			button.key = Common::KEYCODE_LEFT;
		else if (button.key == 0x1d)
			button.key = Common::KEYCODE_RIGHT;
		button.modifiers = (words[11] & 1 ? Common::KBD_SHIFT : 0) |
				(words[11] & 2 ? Common::KBD_CTRL : 0) | (words[11] & 4 ? Common::KBD_ALT : 0);
	}
	// The transport changes its Play and Pause buttons in place.
	for (uint i = 0; i < _buttons.size(); ++i) {
		if (_buttons[i].action == action) {
			_buttons[i] = Common::move(button);
			return true;
		}
	}
	_buttons.push_back(Common::move(button));
	return true;
}

void Screen::enableButton(uint action, bool enabled) {
	for (uint i = 0; i < _buttons.size(); ++i) {
		if (_buttons[i].action == action) {
			if (enabled && !_buttons[i].enabled)
				drawButton(_buttons[i].up);
			_buttons[i].enabled = enabled;
			return;
		}
	}
}

uint Screen::buttonAt(const Common::Point &pos) const {
	for (uint i = 0; i < _buttons.size(); ++i) {
		if (_buttons[i].enabled && _buttons[i].up.hit(pos))
			return _buttons[i].action;
	}
	return 0;
}

void Screen::pressButton(const Button &button, bool down) {
	_pressed = down;
	const Image &image = button.down;
	if (image.bitmap.pixels.empty())
		return;

	// The guide's Services button grows when pressed. Restore its
	// surroundings on release, including a drag off the button.
	// Movie controls already redraw over the moving slider.
	if (!_trackHeight || _vertical) {
		if (down)
			_buttonBack.copyFrom(_canvas.getSubArea(Common::Rect(image.x, image.y,
					image.x + image.bitmap.width, image.y + image.bitmap.height)));
		else
			_canvas.blitFrom(_buttonBack, Common::Point(image.x, image.y));
	}
	drawButton(down ? image : button.up);
}

uint Screen::input(const Common::Event &event) {
	if (_capture < 0) {
		for (uint i = 0; i < _buttons.size(); ++i) {
			const Button &button = _buttons[i];
			if (!button.enabled)
				continue;
			if (event.type == Common::EVENT_KEYDOWN) {
				if (!button.key || event.kbdRepeat || !event.kbd.hasFlags(button.modifiers))
					continue;
				if (button.key < 256 && !(button.modifiers & Common::KBD_ALT)) {
					if (button.key == event.kbd.ascii)
						return button.action;
					continue;
				}
				// Arrows and Alt shortcuts need a physical key match.
				// Keep the button pressed until that key is released.
				if (button.key != event.kbd.keycode)
					continue;
			} else if (event.type != Common::EVENT_LBUTTONDOWN || !button.up.hit(event.mouse)) {
				continue;
			}
			_capture = i;
			_keyHeld = event.type == Common::EVENT_KEYDOWN;
			pressButton(button, true);
			break;
		}
	} else if (_keyHeld) {
		const Button &button = _buttons[_capture];
		if (event.type == Common::EVENT_KEYUP && event.kbd.keycode == button.key) {
			pressButton(button, false);
			_capture = -1;
			return button.action;
		}
	} else if (event.type == Common::EVENT_MOUSEMOVE || event.type == Common::EVENT_LBUTTONUP) {
		const Button &button = _buttons[_capture];
		const bool hit = button.up.hit(event.mouse) || (_pressed && button.down.hit(event.mouse));
		const bool release = event.type == Common::EVENT_LBUTTONUP;
		if (_pressed != (hit && !release))
			pressButton(button, hit && !release);
		if (release) {
			_capture = -1;
			return hit ? button.action : 0;
		}
	}
	return 0;
}

bool Screen::slider(uint16 track, uint16 thumb, bool interactive) {
	uint16 knob[12];
	if ((track && !still(track)) || !readWords(_catalog, thumb, knob, interactive ? 12 : 11) ||
			!load(_thumb, knob[3], knob[6], knob[7]))
		return false;
	_trackHeight = interactive ? knob[11] : 0;
	if (interactive && (!load(_thumbDown, knob[4], knob[8], knob[9]) ||
			_thumbDown.bitmap.width != _thumb.bitmap.width || _thumbDown.bitmap.height != _thumb.bitmap.height))
		return false;
	// Disk Access has a vertical slot exactly as wide as the thumb.
	const int width = knob[10];
	const int height = interactive ? knob[11] : _thumb.bitmap.height;
	_vertical = interactive && width == _thumb.bitmap.width && height > _thumb.bitmap.height;
	_origin = _vertical ? _thumb.y : _thumb.x;
	_travel = _vertical ? height - _thumb.bitmap.height : width - _thumb.bitmap.width;
	if (_travel < 0 || _thumb.x + width > _canvas.w || _thumb.y + height > _canvas.h)
		return false;
	// Save just the strip that the thumb can cover.
	_track.copyFrom(_canvas.getSubArea(Common::Rect(_thumb.x, _thumb.y, _thumb.x + width,
			_thumb.y + (_vertical ? height : _thumb.bitmap.height))));
	draw(_grip >= 0 ? _thumbDown : _thumb, true);
	return true;
}

void Screen::moveThumb(int position) {
	if (_vertical)
		_thumb.y = _thumbDown.y = position;
	else
		_thumb.x = _thumbDown.x = position;
	_canvas.blitFrom(_track, _vertical ? Common::Point(_thumb.x, _origin) : Common::Point(_origin, _thumb.y));
	draw(_grip >= 0 ? _thumbDown : _thumb, true);
}

bool Screen::dragSlider(const Common::Event &event, uint last, uint &target, bool snap) {
	if (_capture >= 0 || !_trackHeight || !_travel)
		return false;
	if (_grip < 0 ? event.type != Common::EVENT_LBUTTONDOWN :
			event.type != Common::EVENT_MOUSEMOVE && event.type != Common::EVENT_LBUTTONUP)
		return false;
	const int position = _vertical ? event.mouse.y : event.mouse.x;
	if (_grip < 0) {
		const int x = _vertical ? _thumb.x : _origin;
		const int y = _vertical ? _origin : _thumb.y;
		if (!Common::Rect(x, y, x + _track.w, y + _trackHeight).contains(event.mouse))
			return false;
		const int offset = position - (_vertical ? _thumb.y : _thumb.x);
		const int size = _vertical ? _thumb.bitmap.height : _thumb.bitmap.width;
		_grip = offset >= 0 && offset < size ? offset : size / 2;
	}

	const int delta = CLIP(position - _origin - _grip, 0, _travel);
	if (event.type == Common::EVENT_LBUTTONUP)
		_grip = -1;
	target = (((last << 13) / _travel) * delta + 0xfff) >> 13;
	if (snap)
		moveThumb(thumbPosition(target, last));
	else
		moveThumb(_origin + delta);
	return true;
}

int Screen::thumbPosition(uint frame, uint last) const {
	// The DOS slider truncates the step before rounding the position.
	return last ? _origin + ((((_travel << 15) / last) * MIN(frame, last) + 0x3fff) >> 15) : _origin;
}

void Screen::progress(uint frame, uint last) {
	const int position = thumbPosition(frame, last);
	if (position != (_vertical ? _thumb.y : _thumb.x))
		moveThumb(position);
}

bool Screen::movieFrame(const Graphic &frame, int x, int y, bool doubled, bool border) {
	const int w = doubled ? frame.width * 2 : frame.width;
	const int h = doubled ? frame.height * 2 : frame.height;
	if (x < 0 || y < 0 || x + w > _canvas.w || y + h > _canvas.h)
		return false;
	if (border)
		_canvas.fillRect(Common::Rect(x - 4, y - 4, x + w + 3, y + h + 3), 255);
	if (frame.hasPalette)
		setPalette(frame);
	_dirty = true;
	return Graphics::scaleBlit((byte *)_canvas.getBasePtr(x, y), frame.pixels.data(),
			_canvas.pitch, frame.width, w, h, frame.width, frame.height, _canvas.format);
}

void Screen::present() {
	if (_dirty) {
		_system.copyRectToScreen(_canvas.getPixels(), _canvas.pitch, 0, 0, _canvas.w, _canvas.h);
		_dirty = false;
	}
	_system.updateScreen();
}

} // End of namespace VNM
