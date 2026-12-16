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
		byte ink, int centerWidth, int *stops) const {
	if (_macFont) {
		int width = 0;
		for (uint i = 0; i < length && centerWidth; ++i)
			width += _macFont->getCharWidth(text[i]);
		int x = left + (centerWidth - width) / 2;
		if (stops)
			stops[0] = x;
		for (uint i = 0; i < length; ++i) {
			_macFont->drawChar(&dst, text[i], x, top, ink);
			x += _macFont->getCharWidth(text[i]);
			if (stops)
				stops[i + 1] = x;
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
	if (stops)
		stops[0] = pen;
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
		if (stops)
			stops[i + 1] = pen;
		// The left bearing of a leading T extends outside the guide list.
		if (y < 0 || x + w > dst.w || y + h > dst.h)
			return false;
		for (int row = 0; row < h; ++row) {
			byte *out = (byte *)dst.getBasePtr(0, y + row);
			byte mask = 0;
			for (int col = 0; col < w; ++col) {
				if (!(col & 7))
					mask = font.readByte();
				if (x + col >= 0 && (mask & (0x80 >> (col & 7))))
					out[x + col] = ink;
			}
		}
	}
	return !font.err() && !font.eos();
}

bool PanelFont::drawGuideLine(Graphics::Surface &dst, const Common::String &text, int top, byte ink) const {
	if (_macFont != &_face)
		return draw(dst, text.c_str(), text.size(), 0, top, ink);

	// TemplateGothic's FOND lists only the 12-point face. QuickDraw
	// shrinks the whole line to 10 points, combining ink where pixels
	// coincide. Scaling each glyph separately changes the spacing.
	byte mask[12][114] = {}; // 95 pixels at 10 points
	const int width = _face.getStringWidth(text);
	if (width <= 0 || width > (int)sizeof(mask[0]))
		return false;
	Graphics::Surface line;
	line.init(width, 12, sizeof(mask[0]), mask, dst.format);
	if (!draw(line, text.c_str(), text.size(), 0, 0, 1))
		return false;

	const int scaled = (5 * width + 2) / 6;
	if (scaled > dst.w || top + 10 > dst.h)
		return false;
	for (int y = 0; y < 12; ++y) {
		byte *out = (byte *)dst.getBasePtr(0, top + ((2 * y + 1) * 10 - 1) / 24);
		for (int x = 0; x < width; ++x) {
			if (mask[y][x])
				out[((2 * x + 1) * scaled - 1) / (2 * width)] = ink;
		}
	}
	return true;
}

// The clock centers one digit per field. The journal stamp uses the
// same face, with advances and bearings for the whole line.
bool ClubDeadEngine::drawFields(const uint16 *fields, uint count, const Common::String &text, int *stops) {
	PanelFont font;
	if (!font.open(_catalog, _mac, stops ? 7 : 4, stops ? 24332 : 1769))
		return false;

	Graphics::Surface &dst = _screen.canvas();
	const uint length = text.size() / count;
	for (uint i = 0; i < count; ++i) {
		// The editor already has its descriptor and needs the caret stops.
		uint16 label[11];
		if (!stops && !readWords(_catalog, fields[i], label, ARRAYSIZE(label)))
			return false;
		const uint16 *field = stops ? fields : label;
		const char *line = text.c_str() + i * length;
		if (!font.draw(dst, line, length, stops ? field[5] : field[7], stops ? field[6] : field[8],
				field[2], stops ? 0 : field[9], stops))
			return false;
	}
	return true;
}

} // End of namespace ClubDead

} // End of namespace VNM
