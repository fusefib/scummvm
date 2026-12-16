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

#include "vnm/clubdead/font.h"
#include "vnm/clubdead/clubdead.h"
#include "common/archive.h"
#include "common/macresman.h"
#include "graphics/fontman.h"

namespace VNM {

namespace ClubDead {

bool PanelFont::open(ResourceFile &catalog, bool mac, uint16 dosId, uint16 macId) {
	_macFont = nullptr;
	if (mac) {
		Common::MacResManager app;
		if (app.open("Club Dead") && app.hasResFork()) {
			Common::ScopedPtr<Common::SeekableReadStream> font(app.getResource(MKTAG('N', 'F', 'N', 'T'), macId));
			if (font && _face.loadFont(*font))
				_macFont = &_face;
		}
		if (!_macFont)
			_macFont = FontMan.getFontByUsage(Graphics::FontManager::kGUIFont);
		return _macFont != nullptr;
	}

	ResourceFile fonts;
	if (!fonts.open(SearchMan.createReadStreamForMember(readPath(catalog, 2))))
		return false;
	_dosFont.reset(fonts.readResource(dosId));
	return _dosFont.get() != nullptr;
}

bool PanelFont::draw(Graphics::Surface &dst, const char *text, uint length, int left, int top,
		byte ink, int centerWidth) const {
	if (_macFont) {
		int width = 0;
		for (uint i = 0; i < length && centerWidth; ++i)
			width += _macFont->getCharWidth(text[i]);
		int x = left + (centerWidth - width) / 2;
		for (uint i = 0; i < length; ++i) {
			_macFont->drawChar(&dst, text[i], x, top, ink);
			x += _macFont->getCharWidth(text[i]);
		}
		return true;
	}

	Common::SeekableReadStream &font = *_dosFont;
	if (!font.seek(0))
		return false;
	const int ascent = font.readUint16BE();
	font.skip(6);
	const int first = font.readUint16BE();
	const int count = font.readUint16BE();
	int width = 0;
	for (uint i = 0; i < length; ++i) {
		const int glyph = text[i] - first;
		if (glyph < 0 || glyph >= count || !font.seek(12 + 4 * glyph))
			return false;
		const uint32 offset = font.readUint32BE();
		if (offset > font.size() - 10 || !font.seek(offset + 8))
			return false;
		width += font.readUint16BE();
	}

	int pen = left + (centerWidth ? (centerWidth - width) / 2 : 0);
	for (uint i = 0; i < length; ++i) {
		if (!font.seek(12 + 4 * (text[i] - first)))
			return false;
		const uint32 offset = font.readUint32BE();
		if (!font.seek(offset))
			return false;
		const int w = font.readUint16BE();
		const int h = font.readUint16BE();
		const int x = pen - font.readSint16BE();
		const int y = top + ascent - font.readSint16BE();
		pen += font.readUint16BE();
		if (x < 0 || y < 0 || x + w > dst.w || y + h > dst.h)
			return false;
		for (int row = 0; row < h; ++row) {
			byte *out = (byte *)dst.getBasePtr(x, y + row);
			byte mask = 0;
			for (int col = 0; col < w; ++col) {
				if (!(col & 7))
					mask = font.readByte();
				if (mask & (0x80 >> (col & 7)))
					out[col] = ink;
			}
		}
	}
	return !font.err() && !font.eos();
}

// The clock centers one digit per field. The journal stamp uses the
// same face, with advances and bearings for the whole line.
bool ClubDeadEngine::drawFields(const uint16 *fields, uint count, const Common::String &text) {
	PanelFont font;
	if (!font.open(_catalog, _mac, 4, 1769))
		return false;

	Graphics::Surface &dst = _screen.canvas();
	const uint length = text.size() / count;
	for (uint i = 0; i < count; ++i) {
		uint16 label[11];
		if (!readWords(_catalog, fields[i], label, ARRAYSIZE(label)))
			return false;
		const uint16 *field = label;
		const char *line = text.c_str() + i * length;
		if (!font.draw(dst, line, length, field[7], field[8],
				field[2], field[9]))
			return false;
	}
	return true;
}

} // End of namespace ClubDead

} // End of namespace VNM
