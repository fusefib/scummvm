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

#include "earthrise/resident_ui.h"

#include "common/util.h"

namespace Earthrise {

namespace {

static const byte kTopLeft = 0xC9;
static const byte kTopRight = 0xBB;
static const byte kBottomLeft = 0xC8;
static const byte kBottomRight = 0xBC;
static const byte kHorizontal = 0xCD;
static const byte kVertical = 0xBA;
static const byte kDividerLeft = 0xC7;
static const byte kDividerHorizontal = 0xC4;
static const byte kDividerRight = 0xB6;

} // End of anonymous namespace

MenuState::MenuState()
	: _x(2), _y(2), _selectedVisible(0), _acceptedSlot(0) {
}

bool MenuState::configure(const Common::String &title,
								   const Common::Array<Common::String> &slots, int16 x, int16 y) {
	if (slots.size() > kMenuSlotCount)
		return false;
	_title = title;
	_options.clear();
	_x = x;
	_y = y;
	_selectedVisible = 0;
	_acceptedSlot = 0;
	for (uint index = 0; index < slots.size(); ++index) {
		if (slots[index].c_str()[0] == 0)
			continue;
		MenuOption option;
		option.sourceSlot = (byte)(index + 1);
		option.text = slots[index];
		_options.push_back(option);
	}
	return true;
}

bool MenuState::feed(byte ascii, uint16 scanCode) {
	if (_options.empty())
		return true;
	if (ascii == 13) {
		_acceptedSlot = _options[_selectedVisible].sourceSlot;
		return true;
	}
	if (ascii == 27 && scanCode == 0)
		return true;
	if (ascii == 27 && scanCode == kMenuUpScan) {
		_selectedVisible = _selectedVisible == 0 ? _options.size() - 1 : _selectedVisible - 1;
	} else if (ascii == 27 && scanCode == kMenuDownScan) {
		_selectedVisible = (_selectedVisible + 1) % _options.size();
	}
	return false;
}

Common::Rect MenuState::geometry() const {
	uint width = _title.size();
	for (uint i = 0; i < _options.size(); ++i)
		width = MAX<uint>(width, _options[i].text.size());
	return Common::Rect(_x, _y, _x + width + 5, _y + _options.size() + 4);
}

ResidentUIRenderer::ResidentUIRenderer() : _graphicsProfile(kGraphicsEga), _loaded(false) {
}

bool ResidentUIRenderer::load(ResourceManager &resources) {
	_graphicsProfile = resources.graphicsProfile();
	_loaded = selectTextFont(resources, 1) && resources.loadFontPage(2, _cs2);
	return _loaded;
}

void ResidentUIRenderer::drawGlyph(Common::Array<byte> &frame, byte code,
											int cellX, int cellY, byte foreground, byte background) const {
	if (cellX < 0 || cellX >= 40 || cellY < 0 || cellY >= 25)
		return;
	const FontPageData &font = code < 128 ? _cs1 : _cs2;
	byte *dst = frame.begin() + cellY * 8 * kScreenWidth + cellX * 8;
	font.drawGlyph(dst, code & 0x7F, canonicalLiveColor(_graphicsProfile, foreground),
			canonicalLiveColor(_graphicsProfile, background));
}

void ResidentUIRenderer::drawPanelBorder(Common::Array<byte> &frame, int rows, byte border, byte fill) const {
	memset(frame.begin(), canonicalLiveColor(_graphicsProfile, fill), rows * 8 * kScreenWidth);
	for (int x = 1; x < 39; ++x) {
		drawGlyph(frame, kHorizontal, x, 0, border, fill);
		drawGlyph(frame, kHorizontal, x, rows - 1, border, fill);
	}
	for (int y = 1; y < rows - 1; ++y) {
		drawGlyph(frame, kVertical, 0, y, border, fill);
		drawGlyph(frame, kVertical, 39, y, border, fill);
	}
	drawGlyph(frame, kTopLeft, 0, 0, border, fill);
	drawGlyph(frame, kTopRight, 39, 0, border, fill);
	drawGlyph(frame, kBottomLeft, 0, rows - 1, border, fill);
	drawGlyph(frame, kBottomRight, 39, rows - 1, border, fill);
}

void ResidentUIRenderer::drawBytes(Common::Array<byte> &frame,
											const byte *text, uint length, int cellX, int cellY,
											byte foreground, byte background) const {
	for (uint index = 0; index < length; ++index)
		drawGlyph(frame, text[index], cellX + (int)index, cellY, foreground, background);
}

void ResidentUIRenderer::drawString(Common::Array<byte> &frame,
											 const Common::String &text, int cellX, int cellY,
											 byte foreground, byte background) const {
	const byte *bytes = (const byte *)text.c_str();
	const uint length = text.size();
	drawBytes(frame, bytes, length, cellX, cellY, foreground, background);
}

bool ResidentUIRenderer::drawWindow(Common::Array<byte> &output, const Common::Rect &cells,
		const Common::String &title) const {
	if (!_loaded || output.size() != kScreenWidth * kScreenHeight)
		return false;
	for (int x = cells.left; x < cells.right; ++x) {
		const byte top = x == cells.left ? kTopLeft : x == cells.right - 1 ? kTopRight : kHorizontal;
		const byte middle = x == cells.left || x == cells.right - 1 ? kVertical : ' ';
		const byte divider = x == cells.left ? kDividerLeft : x == cells.right - 1 ? kDividerRight : kDividerHorizontal;
		const byte bottom = x == cells.left ? kBottomLeft : x == cells.right - 1 ? kBottomRight : kHorizontal;
		drawGlyph(output, top, x, cells.top, 0, 1);
		drawGlyph(output, middle, x, cells.top + 1, 0, 1);
		drawGlyph(output, divider, x, cells.top + 2, 0, 1);
		for (int y = cells.top + 3; y < cells.bottom - 1; ++y)
			drawGlyph(output, middle, x, y, 0, 1);
		drawGlyph(output, bottom, x, cells.bottom - 1, 0, 1);
	}
	drawString(output, title, cells.left + 2, cells.top + 1, graphicsColors(_graphicsProfile).menuTitle, 1);
	return true;
}

bool ResidentUIRenderer::drawMenu(Common::Array<byte> &output, const MenuState &menu) const {
	const Common::Rect cells = menu.geometry();
	if (menu.options().empty() || !drawWindow(output, cells, menu.title()))
		return false;
	// UTILITYS highlights only the selected option's Pascal string.
	for (uint row = 0; row < menu.options().size(); ++row) {
		const bool selected = row == menu.selectedVisible();
		drawString(output, menu.options()[row].text, cells.left + 2, cells.top + 3 + row,
				   selected ? 0 : 14, selected ? 14 : 1);
	}
	return true;
}

bool ResidentUIRenderer::drawQuery(Common::Array<byte> &output, const Common::Rect &cells,
		const Common::String &prompt, const Common::Array<byte> &value) const {
	if (!drawWindow(output, cells, prompt))
		return false;
	if (!value.empty())
		drawBytes(output, value.begin(), value.size(), cells.left + 2, cells.top + 3, 14, 1);
	drawGlyph(output, '_', cells.left + 2 + (int)value.size(), cells.top + 3, 14, 1);
	return true;
}

} // End of namespace Earthrise
