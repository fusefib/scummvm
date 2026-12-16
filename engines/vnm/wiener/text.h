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

#ifndef VNM_WIENER_TEXT_H
#define VNM_WIENER_TEXT_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/random.h"
#include "common/str.h"
#include "graphics/font.h"

namespace Common {
struct Event;
class SeekableReadStream;
}

namespace VNM {

class Clock;
class ResourceFile;
struct Graphic;
class Scene;

namespace Wiener {

class BitmapFont : public Graphics::Font {
public:
	BitmapFont();
	bool load(ResourceFile &resources, uint16 id);
	bool render(const Common::String &text, Graphic &graphic, uint32 *textEnd = nullptr);
	const Common::String &getError() const { return _error; }
	int getFontHeight() const override { return _height; }
	int getMaxCharWidth() const override;
	int getCharWidth(uint32 character) const override;
	Common::Rect getBoundingBox(uint32 character) const override;
	void drawChar(Graphics::Surface *surface, uint32 character, int x, int y, uint32 color) const override;
	using Graphics::Font::getBoundingBox;
	using Graphics::Font::drawChar;

private:
	struct Glyph {
		Common::String characters;
		uint32 offset;
		uint16 advance;
		uint16 stride;
		uint16 width;
		uint16 height;
	};
	Common::Array<byte> _data;
	Common::Array<Glyph> _glyphs;
	uint16 _height;
	Common::String _error;
	const Glyph *findGlyph(uint32 character) const;
	void drawGlyph(Graphics::Surface &surface, const Glyph &glyph, int x, int y) const;
	bool readFont(Common::SeekableReadStream &stream);
	bool fail(const char *message);
	BitmapFont(const BitmapFont &);
	BitmapFont &operator=(const BitmapFont &);
};

class Text {
public:
	Text(ResourceFile &resources, Scene &scene, Clock &clock);
	BitmapFont *getFont(uint16 id);
	// Windows substitutes a fixed window ID when a stored text field is numbered zero.
	static uint32 fieldWindowId(uint32 id) { return id ? id : 1234567890U; }
	bool begin(uint32 id, uint16 font, int16 x, int16 y, byte layer, uint16 length, bool nameControls = false);
	bool show(uint32 id, uint16 font, int16 x, int16 y, byte layer, uint32 effect = 0);
	bool showNumber(uint32 id, uint16 font, int16 x, int16 y, byte layer, int32 value, uint32 effect = 0);
	bool open(uint32 id, const Common::String &text, uint16 font, int16 x, int16 y, byte layer, uint32 effect);
	bool handleKey(byte character);
	bool nameControlsAvailable() const { return active() && _nameControls; }
	bool handleNameControlPointer(const Common::Event &event, bool &confirm);
	bool setBonusBuzzers(byte mask, uint32 players);
	bool unsupported() const { return _unsupported; }
	bool active() const { return _active >= 0; }
	uint32 result() const { return _result; }
	const Common::String &getError() const { return _error; }

private:
	struct Field {
		uint32 id;
		uint16 font;
		uint16 length;
		int16 x;
		int16 y;
		byte layer;
		Common::String value;
	};
	ResourceFile &_resources;
	Scene &_scene;
	Clock &_clock;
	bool _unsupported;
	Common::HashMap<uint16, Common::ScopedPtr<BitmapFont> > _fonts;
	Common::Array<Field> _fields;
	Common::String _buffer;
	Common::String _error;
	int _active;
	uint _cursor;
	byte _hidden;
	uint32 _result;
	byte _bonusBuzzers;
	enum NameControl { kNameNone, kNameRandomize, kNameOK };
	bool _nameControls;
	NameControl _nameHover;
	NameControl _namePressed;
	Common::ScopedPtr<Common::RandomSource> _nameRandom;
	bool drawNameControls();
	void closeNameControls();
	bool randomizeName();
	bool fail(const char *message, bool unsupported = false);
	bool key(byte character);
	bool draw();
	uint positionField(uint32 id, uint16 font, int16 x, int16 y, byte layer, bool create);
	bool drawWindow(uint64 id, BitmapFont &font, const Common::String &text,
		int16 x, int16 y, byte layer, uint alignment = 0, bool selectedAnswer = false, int maxWidth = 0);
	static void shadeSelectedAnswer(Graphic &graphic);
	bool display(const Field &field, uint alignment);
	Text(const Text &);
	Text &operator=(const Text &);
};

} // End of namespace Wiener

} // End of namespace VNM

#endif // VNM_WIENER_TEXT_H
