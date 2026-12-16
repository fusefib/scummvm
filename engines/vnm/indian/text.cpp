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

#include "vnm/script.h"
#include "vnm/clock.h"
#include "vnm/graphics.h"
#include "graphics/font.h"
#include "graphics/fontman.h"

namespace VNM {

void Script::drawIndianText(const Common::String &text, int16 x, int16 y, byte ink, byte background, bool editing) {
	// Windows draws its System font in 11-pixel cells, on a baseline at
	// y + 11. The disc supplies the panel artwork but no system font.
	const Graphics::Font *font = FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont);
	// Repaint the lower hook of an initial 'j' on the transparent slot labels.
	const int margin = background ? 0 : 1;
	const uint chars = MIN<uint>(text.size(), MAX(0, (640 - x + 10) / 11));
	const uint width = (chars + (editing ? 1 : 0)) * 11;
	Graphics::Surface *surface = _scene.paintArea(x - margin, y, width + margin, 14, background);
	if (!surface)
		return;
	for (uint i = 0; i < chars; ++i)
		font->drawChar(surface, byte(text[i]), x + int(i) * 11, y + 11 - font->getFontAscent(), ink);
	if (editing && _slotCaret >= 0) {
		const int left = x + _slotCaret * 11;
		surface->hLine(left, y + 13, left + 10, ink);
	}
	_scene.present();
}

void Script::startSlotName(int16 x, int16 y) {
	_slotEditStarted = _clock.ticks();
	_indianCursor.show(false);
	_slotNamePos = Common::Point(x, y);
	_saveSlotName = Common::String::format("%-12.12s", _saveSlotName.c_str());
	_previousSlotName = _saveSlotName;
	// A name with only its first cell occupied opens with the caret on it.
	_slotCaret = 0;
	for (uint i = 1; i < _saveSlotName.size(); ++i) {
		if (_saveSlotName[i] > ' ')
			_slotCaret = i + 1;
	}
	drawIndianText(_saveSlotName, x, y, 10, 0, true);
}

void Script::editSlotName(byte key) {
	switch (key) {
	case 8: // Backspace blanks the cell to the left, keeping the rest in place.
		if (_slotCaret)
			_saveSlotName.setChar(' ', --_slotCaret);
		break;
	case 28: // Left
		if (_slotCaret)
			--_slotCaret;
		break;
	case 29: // Right
		if (uint(_slotCaret) < _saveSlotName.size())
			++_slotCaret;
		break;
	case 13: // Enter
	case 27: // Escape
		_lastResult = key == 13;
		if (!_lastResult)
			_saveSlotName = _previousSlotName;
		_slotCaret = -1;
		break;
	default:
		if (key < 32 || key >= 127 || uint(_slotCaret) >= _saveSlotName.size())
			return;
		_saveSlotName.setChar(key, _slotCaret++);
		break;
	}
	drawIndianText(_saveSlotName, _slotNamePos.x, _slotNamePos.y, 10, 0, true);
	if (_slotCaret < 0) {
		_indianCursor.show(true);
		_clock.exclude(_slotEditStarted);
	}
}

} // End of namespace VNM
