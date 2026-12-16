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

#ifndef VNM_SCREEN_H
#define VNM_SCREEN_H

#include "vnm/graphics.h"
#include "vnm/resource.h"
#include "common/path.h"
#include "graphics/managed_surface.h"

namespace Common {
struct Event;
}

namespace VNM {

enum DisplayMode { kSVGA, kVGA, kMac };

bool readWords(ResourceFile &file, uint16 id, uint16 *words, uint count);
Common::Path readPath(ResourceFile &file, uint16 id, uint offset = 0);

class Screen {
public:
	struct Image {
		Graphic bitmap;
		int16 x, y;
		bool hit(const Common::Point &pos) const;
		void clipBehind(const Image &front);
	};

	Screen(OSystem &system, ResourceFile &catalog, ResourceFile &art, DisplayMode mode);

	void clear();
	bool tracking() const { return _capture >= 0 || _grip >= 0; }
	uint buttonCount() const { return _buttons.size(); }
	void clearButtons(uint keep = 0);
	bool palette(uint16 id);
	bool still(uint16 id, bool keyed = false, Image *retain = nullptr);
	Graphics::Surface &canvas() {
		_dirty = true;
		return *_canvas.surfacePtr();
	}
	void clipButtons(const Image &image);
	bool button(uint16 id, uint action, uint variant = 0, bool disabled = false);
	void enableButton(uint action, bool enabled);
	uint buttonAt(const Common::Point &pos) const;
	uint input(const Common::Event &event);
	bool movieFrame(const Graphic &frame, int x, int y, bool doubled, bool border);
	bool slider(uint16 track, uint16 thumb, bool interactive = false);
	bool dragSlider(const Common::Event &event, uint last, uint &target, bool snap = false);
	void progress(uint frame, uint last);
	void present();

private:
	struct Button {
		uint action;
		uint16 key;
		byte modifiers;
		bool enabled;
		Image up, down;
	};

	OSystem &_system;
	ResourceFile &_catalog;
	ResourceFile &_art;
	const bool _mac;
	Graphics::ManagedSurface _canvas;
	Common::Array<Button> _buttons;
	Graphics::ManagedSurface _track, _buttonBack;
	Image _thumb, _thumbDown;
	int _origin, _travel, _trackHeight, _grip;
	int _capture;
	bool _pressed, _keyHeld, _vertical;
	bool _dirty;

	bool load(Image &image, uint16 bitmap, int16 x, int16 y, bool packet = false);
	void draw(const Image &image, bool keyed);
	void drawButton(const Image &image);
	void pressButton(const Button &button, bool down);
	int thumbPosition(uint frame, uint last) const;
	void moveThumb(int position);
	void setPalette(const Graphic &graphic);
};

} // End of namespace VNM

#endif // VNM_SCREEN_H
