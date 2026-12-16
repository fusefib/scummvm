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
#include "common/ustr.h"
#include "graphics/font.h"
#include "graphics/fontman.h"

namespace VNM {

void Script::printText(byte ink, byte background) {
	uint32 x = 40, y = 460;
	if (_opcode == kOpPrintAt && (!readValue(x) || !readValue(y)))
		return;
	Item item;
	Common::String text;
	if (!readItem(item))
		return;
	if (item.type == 9) {
		if (!_program.readInlineString(_pc, item.value, text)) {
			fail(kInvalidData, "Invalid inline text");
			return;
		}
	} else {
		uint32 number;
		if (!evaluateItem(item, number))
			return;
		text = Common::String::format("%d", int32(number));
	}
	drawFixedText(text, int16(x), int16(y), ink, background);
}

void Script::drawFixedText(const Common::String &text, int16 x, int16 y, byte ink, byte background, bool editing) {
	const bool indian = _game == kGameIndian;
	const int cell = indian ? 11 : 9;
	if (!_slotFont) {
		if (!indian)
			loadOrpheoSlotFont();
		if (!_slotFont) {
			// Indian uses the Windows System font, which the disc does not supply.
			_slotFont.reset(FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont), DisposeAfterUse::NO);
		}
	}
	// Repaint the lower hook of an initial 'j' on the transparent slot labels.
	const int margin = background ? 0 : 1;
	const uint chars = MIN<uint>(text.size(), MAX(0, (640 - x + cell - 1) / cell));
	const uint width = (chars + (indian && editing ? 1 : 0)) * cell;
	Graphics::Surface *surface = _scene.paintArea(x - margin, y, width + margin, 14, background);
	if (!surface)
		return;
	for (uint i = 0; i < chars; ++i)
		_slotFont->drawChar(surface, byte(text[i]), x + int(i) * cell, y + 11 - _slotFont->getFontAscent(), ink);
	if (editing && _slotCaret >= 0)
		drawSlotCaret(_slotCaret, ink);
	_scene.present();
}

void Script::drawSlotCaret(int caret, byte color) {
	const int cell = _game == kGameIndian ? 11 : 9;
	// With the same x + 9 endpoint, QuickDraw includes the final pixel
	// and the DOS player fills a rectangle nine pixels wide.
	const int width = cell + (_game == kGameOrpheo && _platform == Common::kPlatformMacintosh ? 1 : 0);
	_scene.paintArea(_slotNamePos.x + caret * cell, _slotNamePos.y + 13, width, 1, color);
}

void Script::drawSlotName(const Common::String &name, bool editing) {
	const bool indian = _game == kGameIndian;
	drawFixedText(name, _slotNamePos.x, _slotNamePos.y, indian ? 10 : 2, indian ? 0 : 255, editing);
}

void Script::slotName() {
	uint32 x, y;
	if (!readValue(x) || !readValue(y))
		return;
	_slotNamePos = Common::Point(int16(x), int16(y));
	const bool indian = _game == kGameIndian;
	const int length = indian ? 12 : 15;
	// The GMM keeps the full UTF-8 description. The original panels have
	// fixed-width fields and accept printable ASCII from the keyboard.
	const Common::String label = _saveSlotName.decode().encode(Common::kASCII).substr(0, length);
	if (_opcode == kOpDrawSlotName) {
		drawSlotName(label, false);
		return;
	}
	_slotEditStarted = _clock.ticks();
	if (indian)
		_indianCursor.show(false);
	_saveSlotName = Common::String::format("%-*s", length, label.c_str());
	_previousSlotName = _saveSlotName;
	// A name with only its first cell occupied opens with the caret on it.
	_slotCaret = 0;
	for (uint i = 1; i < _saveSlotName.size(); ++i) {
		if (_saveSlotName[i] > ' ')
			_slotCaret = i + 1;
	}
	drawSlotName(_saveSlotName, true);
}

void Script::editSlotName(byte key) {
	const int oldCaret = _slotCaret;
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
	// At the end of an Orpheo name only the underline extends past the field.
	if (_game == kGameOrpheo)
		drawSlotCaret(oldCaret, 255);
	drawSlotName(_saveSlotName, true);
	if (_slotCaret < 0) {
		if (_game == kGameIndian)
			_indianCursor.show(true);
		_clock.exclude(_slotEditStarted);
	}
}

} // End of namespace VNM
