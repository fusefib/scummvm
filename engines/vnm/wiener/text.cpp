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

#include "vnm/wiener/text.h"
#include "vnm/clock.h"
#include "vnm/graphics.h"
#include "vnm/resource.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "graphics/blit.h"

namespace VNM {

namespace Wiener {

BitmapFont::BitmapFont() : _height(0) {
}

bool BitmapFont::fail(const char *message) {
	_error = message;
	return false;
}

bool BitmapFont::load(ResourceFile &resources, uint16 id) {
	_error.clear();
	_data.clear();
	_glyphs.clear();
	_height = 0;
	Common::ScopedPtr<Common::SeekableReadStream> source(resources.readResource(id));
	if (!source || source->size() < 11)
		return fail("Invalid bitmap font header");
	_data.resize(source->size());
	if (source->read(_data.data(), _data.size()) != _data.size() || source->err()) {
		_data.clear();
		return fail("Font read failed");
	}
	source.reset();
	Common::MemoryReadStream stream(_data.data(), _data.size());
	if (!readFont(stream)) {
		_data.clear();
		_glyphs.clear();
		_height = 0;
		return false;
	}
	return true;
}

bool BitmapFont::readFont(Common::SeekableReadStream &stream) {
	if (stream.readUint16BE() != 0xf0aa)
		return fail("Invalid bitmap font header");
	_height = stream.readUint16BE();
	if (!_height || _height > 4096)
		return fail("Invalid bitmap font height");
	for (;;) {
		Glyph glyph;
		byte ch = 0;
		do {
			if (stream.read(&ch, 1) != 1)
				return fail("Truncated font character list");
			if (ch)
				glyph.characters += char(ch);
		} while (ch);
		if (stream.size() - stream.pos() < 6)
			return fail("Truncated font character record");
		glyph.advance = stream.readUint16BE();
		glyph.offset = stream.readUint32BE();
		glyph.stride = glyph.width = glyph.height = 0;
		_glyphs.push_back(glyph);
		if (glyph.characters.empty())
			break;
	}
	const uint32 directoryEnd = stream.pos();
	for (uint i = 0; i < _glyphs.size(); ++i) {
		Glyph &glyph = _glyphs[i];
		if (!glyph.offset)
			continue;
		if (glyph.offset < directoryEnd || uint64(glyph.offset) + 8 > uint64(stream.size()) ||
			!stream.seek(glyph.offset))
			return fail("Invalid font glyph offset");
		glyph.stride = stream.readUint16BE();
		glyph.width = stream.readUint16BE();
		glyph.height = stream.readUint16BE();
		stream.readUint16BE();
		if (glyph.stride < glyph.width || !glyph.width || !glyph.height ||
			glyph.width > 32767 || glyph.height > 32767 ||
			uint64(glyph.offset) + 8 + uint32(glyph.stride) * glyph.height > uint64(stream.size()))
			return fail("Invalid font glyph raster");
	}
	return !stream.err() || fail("Font read failed");
}

const BitmapFont::Glyph *BitmapFont::findGlyph(uint32 character) const {
	const Glyph *space = nullptr;
	for (uint i = 0; i < _glyphs.size(); ++i) {
		const Glyph &glyph = _glyphs[i];
		bool found = false;
		for (uint c = 0; c < glyph.characters.size(); ++c) {
			const byte ch = glyph.characters[c];
			if (ch == ' ')
				space = &glyph;
			if (ch == character)
				found = true;
		}
		if (found || glyph.characters.empty())
			return glyph.offset ? &glyph : space && space->offset ? space : nullptr;
	}
	return nullptr;
}

int BitmapFont::getMaxCharWidth() const {
	uint width = 0;
	for (uint i = 0; i < _glyphs.size(); ++i) {
		if (_glyphs[i].offset)
			width = MAX<uint>(width, _glyphs[i].advance);
	}
	return width;
}

int BitmapFont::getCharWidth(uint32 character) const {
	const Glyph *glyph = findGlyph(character);
	return glyph ? glyph->advance : 0;
}

Common::Rect BitmapFont::getBoundingBox(uint32 character) const {
	const Glyph *glyph = findGlyph(character);
	return glyph ? Common::Rect(glyph->width, glyph->height) : Common::Rect();
}

void BitmapFont::drawChar(Graphics::Surface *surface, uint32 character, int x, int y, uint32) const {
	// The original glyphs carry palette indices; the requested ink colour is unused.
	if (!surface || surface->format.bytesPerPixel != 1)
		return;
	const Glyph *glyph = findGlyph(character);
	if (glyph)
		drawGlyph(*surface, *glyph, x, y);
}

void BitmapFont::drawGlyph(Graphics::Surface &surface, const Glyph &glyph, int x, int y) const {
	const int left = MAX(x, 0);
	const int top = MAX(y, 0);
	const int right = MIN<int64>(int64(x) + glyph.width, surface.w);
	const int bottom = MIN<int64>(int64(y) + glyph.height, surface.h);
	for (int row = top; row < bottom && left < right; ++row) {
		const byte *src = _data.data() + glyph.offset + 8 +
			uint32(row - y) * glyph.stride + (left - x);
		byte *dst = (byte *)surface.getBasePtr(left, row);
		for (int column = left; column < right; ++column, ++src, ++dst) {
			// Glyph zeroes do not erase strokes of an overlapping glyph.
			if (*src)
				*dst = *src;
		}
	}
}

static int nextCharacter(const Common::String &text, uint &pos) {
	int ch = int8(text[pos++]);
	if (ch == '\r' && pos < text.size() && text[pos] == '\n')
		++pos;
	if (ch == '\n')
		ch = '\r';
	if (ch == '\\' && pos < text.size() && text[pos] == 'n') {
		++pos;
		ch = '\r';
	}
	return ch;
}

bool BitmapFont::render(const Common::String &text, Graphic &graphic, uint32 *textEnd) {
	uint32 width = 0;
	uint32 x = 0;
	uint32 height = _height;
	if (textEnd)
		*textEnd = 0;
	for (uint pos = 0; pos < text.size();) {
		const int ch = nextCharacter(text, pos);
		if (ch == '\r') {
			x = 0;
			height += _height;
		} else {
			const Glyph *glyph = findGlyph(ch);
			if (glyph) {
				x += glyph->advance;
				width = MAX(width, x);
				if (textEnd && ch > ' ')
					*textEnd = x;
			}
		}
		if (width > 32767 || height > 32767)
			return fail("Bitmap text dimensions exceed the supported canvas");
	}
	const uint32 area = width * height;
	if (!area || area > 16 * 1024 * 1024)
		return fail("Invalid bitmap text dimensions");
	graphic.width = width;
	graphic.height = height;
	graphic.hasPalette = graphic.packet = false;
	graphic.pixels.resize(area);
	graphic.coverage.resize(area);
	memset(graphic.pixels.data(), 0, graphic.pixels.size());
	Graphics::Surface surface;
	surface.init(width, height, width, graphic.pixels.data(), Graphics::PixelFormat::createFormatCLUT8());
	x = 0;
	uint32 y = 0;
	for (uint pos = 0; pos < text.size();) {
		const int ch = nextCharacter(text, pos);
		if (ch == '\r') {
			x = 0;
			y += _height;
			continue;
		}
		const Glyph *glyph = findGlyph(ch);
		if (glyph) {
			drawGlyph(surface, *glyph, x, y);
			x += glyph->advance;
		}
	}
	for (uint i = 0; i < graphic.pixels.size(); ++i)
		graphic.coverage[i] = graphic.pixels[i] != 0;
	return true;
}

Text::Text(ResourceFile &resources, Scene &scene, Clock &clock)
	: _resources(resources), _scene(scene), _clock(clock), _unsupported(false),
	_active(-1), _cursor(0), _hidden(' '), _result(0), _bonusBuzzers(0),
	_nameControls(false), _nameHover(kNameNone), _namePressed(kNameNone) {
}

BitmapFont *Text::getFont(uint16 id) {
	Common::ScopedPtr<BitmapFont> &font = _fonts[id];
	if (!font) {
		font.reset(new BitmapFont());
		if (!font->load(_resources, id)) {
			fail(font->getError().c_str());
			_fonts.erase(id);
			return nullptr;
		}
	}
	return font.get();
}

bool Text::draw() {
	const Field &field = _fields[_active];
	BitmapFont *font = getFont(field.font);
	return font && drawWindow(field.id, *font, _buffer, field.x, field.y, field.layer);
}

void Text::shadeSelectedAnswer(Graphic &graphic) {
	// Font 116 uses solid pale blue from shade 26 of the ordinary glyphs.
	// Keep that stroke weight and graduate the outer edge into the TV blue.
	static const byte edgeShades[] = {20, 22, 23, 24, 25, 27, 9, 9, 9, 9, 9, 9};
	for (uint i = 0; i < graphic.pixels.size(); ++i) {
		byte &pixel = graphic.pixels[i];
		if (pixel == 11)
			pixel = 9;
		else if (pixel >= 20 && pixel <= 31)
			pixel = edgeShades[pixel - 20];
	}
}

bool Text::drawWindow(uint64 id, BitmapFont &font, const Common::String &text,
		int16 x, int16 y, byte layer, uint alignment, bool selectedAnswer, int maxWidth) {
	Graphic *graphic = new Graphic();
	graphic->references = 1;
	uint32 textEnd = 0;
	if (!font.render(text, *graphic, alignment == 1 ? &textEnd : nullptr)) {
		delete graphic;
		return fail(font.getError().c_str());
	}
	if (selectedAnswer)
		shadeSelectedAnswer(*graphic);
	// Seven wide letters can exceed a three-player bonus slot. Fit the whole
	// name about its center, preserving the font's proportions and palette.
	if (maxWidth && graphic->width > maxWidth) {
		const int height = MAX(1, (graphic->height * maxWidth + graphic->width / 2) / graphic->width);
		Common::Array<byte> pixels(maxWidth * height);
		Graphics::scaleBlit(pixels.data(), graphic->pixels.data(), maxWidth, graphic->width,
				maxWidth, height, graphic->width, graphic->height, Graphics::PixelFormat::createFormatCLUT8());
		textEnd = textEnd * maxWidth / graphic->width;
		y += graphic->height / 2 - height / 2;
		graphic->width = maxWidth;
		graphic->height = height;
		graphic->pixels.swap(pixels);
		graphic->coverage.resize(graphic->pixels.size());
		for (uint i = 0; i < graphic->pixels.size(); ++i)
			graphic->coverage[i] = graphic->pixels[i] != 0;
	}
	Common::Array<GraphicPart> parts;
	GraphicPart part;
	part.graphic = graphic;
	// Center through the last non-space advance, not the padded raster width.
	part.x = int16(x - (alignment == 1 ? textEnd >> 1 : alignment == 2 ? graphic->width : 0));
	part.y = y;
	parts.push_back(part);
	_scene.closeWindow(id);
	_scene.putWindow(id, layer, parts);
	_scene.releaseGraphic(graphic);
	return true;
}

bool Text::fail(const char *message, bool unsupported) {
	_error = message;
	_unsupported = unsupported;
	return false;
}

uint Text::positionField(uint32 id, uint16 font, int16 x, int16 y, byte layer, bool create) {
	id = fieldWindowId(id);
	uint index = 0;
	while (index < _fields.size() && _fields[index].id != id)
		++index;
	if (index == _fields.size()) {
		if (!create)
			return index;
		_fields.push_back(Field());
		_fields[index].id = id;
	}
	Field &field = _fields[index];
	field.font = font;
	field.x = x;
	field.y = y;
	field.layer = layer;
	return index;
}

bool Text::begin(uint32 id, uint16 font, int16 x, int16 y, byte layer, uint16 length, bool nameControls) {
	_error.clear();
	closeNameControls();
	const uint index = positionField(id, font, x, y, layer, true);
	Field &field = _fields[index];
	field.length = length;
	field.value.clear();
	_result = 0;
	_active = -1;
	if (!length || length >= 255)
		return _scene.present() || fail(_scene.getError().c_str());
	if (!getFont(font))
		return false;
	_active = index;
	_cursor = 0;
	_hidden = ' ';
	_buffer.clear();
	for (uint i = 0; i <= length; ++i)
		_buffer += ' ';
	_buffer.setChar('|', 0);
	_nameControls = nameControls;
	return draw() && (!_nameControls || drawNameControls()) &&
		(_scene.present() || fail(_scene.getError().c_str()));
}

bool Text::show(uint32 id, uint16 font, int16 x, int16 y, byte layer, uint32 effect) {
	if (effect)
		return fail("Stored text effects are not implemented", true);
	_scene.compose();
	_error.clear();
	const uint index = positionField(id, font, x, y, layer, false);
	return index == _fields.size() || display(_fields[index], 1);
}

bool Text::showNumber(uint32 id, uint16 font, int16 x, int16 y, byte layer, int32 value, uint32 effect) {
	if (effect)
		return fail("Numeric text effects are not implemented", true);
	_scene.compose();
	_error.clear();
	Field &field = _fields[positionField(id, font, x, y, layer, true)];
	field.length = 19;
	field.value = Common::String::format("%d", value);
	return display(field, 2);
}

bool Text::display(const Field &field, uint alignment) {
	if (!field.font || field.value.empty())
		return true;
	BitmapFont *font = getFont(field.font);
	if (!font || !drawWindow(field.id, *font, field.value, field.x, field.y, field.layer, alignment))
		return false;
	return _scene.present() || fail(_scene.getError().c_str());
}

bool Text::key(byte character) {
	if (!active())
		return true;
	Field &field = _fields[_active];
	switch (character) {
	case 5:
	case 127:
		break;
	case 8:
		if (_cursor) {
			// Native backspace blanks both the caret cell and the previous cell.
			_buffer.setChar(' ', _cursor--);
			_buffer.setChar('|', _cursor);
			_hidden = ' ';
		}
		break;
	case 13:
	case 27:
		_buffer.setChar(_hidden, _cursor);
		if (character == 13) {
			field.value = _buffer.substr(0, field.length);
			for (uint i = 0; i < field.value.size(); ++i)
				if (field.value[i] > ' ')
					++_result;
		}
		// Completion stores text but does not redraw the last caret image.
		closeNameControls();
		_active = -1;
		return true;
	case 28:
	case 29:
		if ((character == 28 && _cursor) || (character == 29 && _cursor < field.length)) {
			_buffer.setChar(_hidden, _cursor);
			if (character == 28)
				--_cursor;
			else
				++_cursor;
			_hidden = _buffer[_cursor];
			_buffer.setChar('|', _cursor);
		}
		break;
	default:
		if (_cursor < field.length) {
			if (character > 31 && character < 127) {
				_buffer.setChar(character, _cursor++);
				_hidden = _buffer[_cursor];
			} else {
				// Other control bytes move to the end without restoring the old caret.
				_cursor = field.length;
				_hidden = ' ';
			}
			_buffer.setChar('|', _cursor);
		}
	}
	return draw();
}

bool Text::open(uint32 id, const Common::String &text, uint16 font, int16 x, int16 y, byte layer, uint32 effect) {
	if (!Scene::supportsEffect(effect))
		return fail("Text transition effects are not implemented", true);
	const uint32 started = _clock.ticks();
	_scene.compose();
	// Windows draws the selected answer with font 116. Font 115 has the same
	// glyph coverage and spacing, with finer edge shades for the highlight.
	const bool selectedAnswer = font == 116;
	BitmapFont *bitmap = getFont(selectedAnswer ? 115 : font);
	bool result = bitmap && drawWindow(id, *bitmap, text, x, y, layer, 0, selectedAnswer);
	if (result)
		result = _scene.present(effect) || fail(_scene.getError().c_str());
	_scene.excludeDrawTime(started);
	return result;
}

bool Text::handleKey(byte character) {
	if (!key(character))
		return false;
	return _scene.present() || fail(_scene.getError().c_str());
}

} // End of namespace Wiener

} // End of namespace VNM
