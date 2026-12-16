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

#ifndef EARTHRISE_RESIDENT_UI_H
#define EARTHRISE_RESIDENT_UI_H

#include "earthrise/resources.h"

#include "common/array.h"
#include "common/rect.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Earthrise {

static const uint kMenuSlotCount = 15;
static const uint16 kMenuUpScan = 0x48;
static const uint16 kMenuDownScan = 0x50;

struct MenuOption {
	byte sourceSlot;
	Common::String text;
};

class MenuState {
public:
	MenuState();
	bool configure(const Common::String &title, const Common::Array<Common::String> &slots,
				   int16 x = 2, int16 y = 2);
	bool feed(byte ascii, uint16 scanCode = 0);
	const Common::String &title() const { return _title; }
	const Common::Array<MenuOption> &options() const { return _options; }
	uint selectedVisible() const { return _selectedVisible; }
	byte acceptedSlot() const { return _acceptedSlot; }
	Common::Rect geometry() const;

private:
	Common::String _title;
	Common::Array<MenuOption> _options;
	int16 _x;
	int16 _y;
	uint _selectedVisible;
	byte _acceptedSlot;
};

class ResidentUIRenderer {
public:
	ResidentUIRenderer();
	bool load(ResourceManager &resources);
	bool selectTextFont(const ResourceManager &resources, uint page) { return resources.loadFontPage(page, _cs1); }
	bool drawMenu(Common::Array<byte> &output, const MenuState &menu) const;
	bool drawQuery(Common::Array<byte> &output, const Common::Rect &cells,
			const Common::String &prompt, const Common::Array<byte> &value) const;
	void drawGlyph(Common::Array<byte> &frame, byte code, int cellX, int cellY,
				   byte foreground, byte background) const;
	void drawPanelBorder(Common::Array<byte> &frame, int rows, byte border, byte fill) const;
	void drawBytes(Common::Array<byte> &frame, const byte *text, uint length,
				   int cellX, int cellY, byte foreground, byte background) const;
	bool loaded() const { return _loaded; }

private:
	FontPageData _cs1;
	FontPageData _cs2;
	GraphicsProfile _graphicsProfile;
	bool _loaded;

	bool drawWindow(Common::Array<byte> &output, const Common::Rect &cells, const Common::String &title) const;
	void drawString(Common::Array<byte> &frame, const Common::String &text,
					int cellX, int cellY, byte foreground, byte background) const;
};

} // End of namespace Earthrise

#endif // EARTHRISE_RESIDENT_UI_H
