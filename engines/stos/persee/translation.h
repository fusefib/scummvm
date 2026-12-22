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

#ifndef STOS_PERSEE_TRANSLATION_H
#define STOS_PERSEE_TRANSLATION_H

#include "common/str-array.h"

namespace Common {
class FSNode;
class SeekableReadStream;
}

namespace Stos {

namespace Persee {

enum TextProgram {
	kMainText = 0,
	kIntroText = 1
};

bool textGlyph(uint32 unicode, byte &glyph);

class Translation {
public:
	Translation() : _languageCode("fr") {}

	static Common::StringArray languages(const Common::FSNode &directory);
	bool load(Common::SeekableReadStream &stream, const Common::String &code);
	const Common::String &languageCode() const { return _languageCode; }

	// Packs follow program order. Missing entries use French.
	// Empty entries erase the text.
	class Reader {
	public:
		explicit Reader(const Translation *translation);
		bool atEnd() const { return _next == _end; }
		uint16 line() const;
		bool replace(uint16 line, uint16 ordinal, Common::String &text, byte program = kMainText);

	private:
		const byte *_next;
		const byte *_end;
	};

private:
	Common::String _languageCode;
	Common::Array<byte> _data;
};

} // namespace Persee

} // namespace Stos

#endif // STOS_PERSEE_TRANSLATION_H
