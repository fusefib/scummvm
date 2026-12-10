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

#include "common/array.h"
#include "common/compression/deflate.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/file.h"
#include "common/language.h"
#include "common/macresman.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "graphics/cursorman.h"
#include "graphics/paletteman.h"

#include "prisoner/prisoner.h"
#include "prisoner/mac/archive.h"
#include "prisoner/mac/language.h"
#include "prisoner/mac/presentation.h"
#include "prisoner/resource.h"
#include "prisoner/screen.h"

namespace Prisoner {

struct MacLanguageData {
	char prefix;
	Common::Language language;
	uint16 resourceOffset;
};

static const MacLanguageData kMacLanguages[] = {
	{'A', Common::EN_ANY, 0},
	{'B', Common::PT_BRA, 7000},
	{'D', Common::DE_DEU, 4000},
	{'E', Common::EN_ANY, 0},
	{'F', Common::FR_FRA, 1000},
	{'I', Common::IT_ITA, 6000},
	{'N', Common::NL_NLD, 2000},
	{'S', Common::ES_ESP, 5000},
	{'W', Common::SV_SWE, 8000}
};

static const MacLanguageData *findMacLanguage(char prefix) {
	for (uint i = 0; i < ARRAYSIZE(kMacLanguages); ++i) {
		if (kMacLanguages[i].prefix == prefix)
			return &kMacLanguages[i];
	}
	return nullptr;
}

Common::Language getMacLanguage(char prefix) {
	const MacLanguageData *data = findMacLanguage(prefix);
	return data ? data->language : Common::UNK_LANG;
}

uint16 getMacLanguageResourceOffset(char prefix) {
	const MacLanguageData *data = findMacLanguage(prefix);
	if (!data)
		error("Unsupported Macintosh data-language prefix '%c'", prefix);
	return data->resourceOffset;
}

static bool hasMacLanguageFiles(char prefix) {
	return Common::MacResManager::exists(Common::Path(Common::String::format("%c_KLANG.BIN", prefix))) &&
		Common::MacResManager::exists(Common::Path(Common::String::format("%c_KLANG.KRO", prefix)));
}

char resolveMacLanguagePrefix(Common::Language language, char currentPrefix) {
	if (language == Common::EN_GRB || language == Common::EN_USA)
		language = Common::EN_ANY;
	if (getMacLanguage(currentPrefix) == language && hasMacLanguageFiles(currentPrefix))
		return currentPrefix;
	for (uint i = 0; i < ARRAYSIZE(kMacLanguages); ++i) {
		if (kMacLanguages[i].language == language && hasMacLanguageFiles(kMacLanguages[i].prefix))
			return kMacLanguages[i].prefix;
	}
	return currentPrefix;
}

static const uint32 kMacLanguageMaxMemberSize = 64 * 1024 * 1024;

struct MacLanguageChoice {
	uint16 element;
	char prefix;
	Common::String name;
	Common::Rect bounds;
};

static bool readMacLanguageChoices(Common::SeekableReadStream &stream, Common::Array<MacLanguageChoice> &choices) {
	while (stream.pos() < stream.size()) {
		byte ch = stream.readByte();
		if (!ch)
			return !choices.empty() && stream.pos() == stream.size() && !stream.err();
		if (ch != '(' || choices.size() == 8)
			return false;
		MacLanguageChoice choice;
		uint32 element = 0;
		uint digits = 0;
		while (stream.pos() < stream.size()) {
			ch = stream.readByte();
			if (ch < '0' || ch > '9')
				break;
			element = element * 10 + ch - '0';
			if (++digits > 5 || element > 0xffff)
				return false;
		}
		if (!digits || ch != ',' || stream.size() - stream.pos() < 4)
			return false;
		choice.element = element;
		choice.prefix = stream.readByte();
		if (choice.prefix < 'A' || choice.prefix > 'Z' || stream.readByte() != ',')
			return false;
		while (stream.pos() < stream.size()) {
			ch = stream.readByte();
			if (ch == ')')
				break;
			if (!ch || choice.name.size() == 24)
				return false;
			choice.name += ch;
		}
		if (ch != ')' || choice.name.empty())
			return false;
		for (uint i = 0; i < choices.size(); ++i) {
			if (choices[i].prefix == choice.prefix)
				return false;
		}
		choices.push_back(choice);
	}
	return false;
}

static Common::MemoryReadStream *readMacLanguageMember(Common::SeekableReadStream &stream, uint index) {
	if (index > 1 || stream.size() < 16 || stream.size() > 0xffffffffU || !stream.seek(4))
		return nullptr;
	const uint32 first = stream.readUint32BE();
	const uint32 second = stream.readUint32BE();
	if (first < 16 || second <= first || second >= stream.size())
		return nullptr;
	const uint32 start = index ? second : first;
	const uint32 end = index ? stream.size() : second;
	if (end - start < 16 || !stream.seek(start + 4))
		return nullptr;
	const uint32 packedSize = stream.readUint32BE();
	const uint32 size = stream.readUint32BE();
	const byte codec = stream.readByte();
	stream.readByte();
	const uint16 extraSize = stream.readUint16BE();
	if (codec != 4 || !packedSize || !size || size > kMacLanguageMaxMemberSize ||
			packedSize > kMacLanguageMaxMemberSize ||
			extraSize > end - start - 16 || packedSize != end - start - 16 - extraSize ||
			(index == 1 && size != 768) || !stream.skip(extraSize))
		return nullptr;
	Common::Array<byte> packed;
	packed.resize(packedSize);
	if (stream.read(&packed[0], packedSize) != packedSize || stream.err())
		return nullptr;
	byte *data = (byte *)malloc(size);
	if (!data)
		return nullptr;
	uint outputSize = size;
	if (!Common::inflateZlibHeaderless(data, &outputSize, &packed[0], packedSize) || outputSize != size) {
		free(data);
		return nullptr;
	}
	return new Common::MemoryReadStream(data, size, DisposeAfterUse::YES);
}

static bool loadMacLanguageResource(MacKroArchive &archive, const char *pakName, uint16 slot, BaseResource &resource) {
	uint32 base;
	uint32 size;
	if (!archive.findMacPakBase(pakName, base))
		return false;
	byte *data = archive.loadMacEntry(base + slot, size);
	if (!data)
		return false;
	Common::MemoryReadStream stream(data, size, DisposeAfterUse::YES);
	resource.loadMac(stream);
	return true;
}

static void drawMacLanguageText(Screen &screen, FontResource &font, const Common::Rect &bounds, const Common::String &text) {
	const int x = (bounds.left + bounds.right - 1 - screen.getTextWidth(&font, text)) / 2;
	const int y = (bounds.top + bounds.bottom - 1 + font.getUnk1()) / 2 - font.getUnk2();
	screen.drawText(&font, text, x, y);
}

static int moveMacLanguageRow(int selected, int count, int direction) {
	const int rows = (count + 2) / 3;
	if (rows == 1)
		return selected;
	const int row = selected / 3;
	const int column = count - row * 3 == 1 ? 1 : selected % 3;
	const int target = (row + direction + rows) % rows;
	return MIN(target * 3 + column, count - 1);
}

char MacPresentation::selectMacLanguage(char currentLanguage) {
	Common::EventManager *events = _vm._system->getEventManager();
	if ((events->getModifierState() & Common::KBD_NON_STICKY) != Common::KBD_META)
		return currentLanguage;

	Common::ScopedPtr<Common::SeekableReadStream> description(_application.getResource(MKTAG('D', 'A', 'T', 'A'), 139));
	Common::Array<MacLanguageChoice> choices;
	if (!description || !readMacLanguageChoices(*description, choices)) {
		warning("Invalid Macintosh language description DATA 139");
		return currentLanguage;
	}
	for (uint i = choices.size(); i > 0; --i) {
		const char prefix = choices[i - 1].prefix;
		if (getMacLanguage(prefix) == Common::UNK_LANG || !hasMacLanguageFiles(prefix))
			choices.remove_at(i - 1);
	}
	if (choices.size() < 2)
		return currentLanguage;

	Common::File file;
	if (!file.open(Common::Path("S_MULTI.PAK"))) {
		warning("Cannot open Macintosh language assets S_MULTI.PAK");
		return currentLanguage;
	}
	Common::ScopedPtr<Common::MemoryReadStream> flagStream(readMacLanguageMember(file, 0));
	Common::ScopedPtr<Common::MemoryReadStream> paletteStream(readMacLanguageMember(file, 1));
	if (!flagStream || !paletteStream) {
		warning("Invalid Macintosh language assets S_MULTI.PAK");
		return currentLanguage;
	}
	AnimationResource flags;
	AnimationResource panel;
	AnimationResource cursors;
	FontResource font;
	flags.loadMac(*flagStream);
	byte palette[768];
	if (paletteStream->read(palette, sizeof(palette)) != sizeof(palette) || paletteStream->err())
		return currentLanguage;
	for (uint i = 0; i < choices.size(); ++i) {
		if (choices[i].element >= flags._elements.size()) {
			warning("Invalid Macintosh language flag %u", choices[i].element);
			return currentLanguage;
		}
	}
	if (flags._elements.empty() || flags._elements[0]->commands.empty() ||
			flags._elements[0]->commands[0]->cmd != kActCelSprite) {
		warning("Invalid Macintosh language selection frame");
		return currentLanguage;
	}
	const uint frameCel = flags._elements[0]->commands[0]->argAsInt16() & 0x0fff;
	if (frameCel >= flags._cels.size()) {
		warning("Invalid Macintosh language selection cel");
		return currentLanguage;
	}
	const int halfWidth = flags._cels[frameCel]->width / 2;

	MacKroArchive archive;
	Common::ScopedPtr<Common::SeekableReadStream> directory(_application.getResource(MKTAG('D', 'A', 'T', 'A'), 132));
	if (!directory || !archive.openMac(Common::Path("KSVGA.KRO")) || !archive.readMacDirectory(*directory) ||
			!loadMacLanguageResource(archive, "S_PANEL", 9, panel) ||
			!loadMacLanguageResource(archive, "S_FONT", 0, font) ||
			!loadMacLanguageResource(archive, "S_CURSOR", 0, cursors)) {
		warning("Cannot load Macintosh language panel resources");
		return currentLanguage;
	}
	if (panel._elements.empty() || cursors._anims.size() <= 6 || cursors._anims[6]->frames.empty()) {
		warning("Invalid Macintosh language panel or cursor");
		return currentLanguage;
	}
	const uint cursorElement = cursors._anims[6]->frames[0]->elementIndex;
	if (cursorElement >= cursors._elements.size() || cursors._elements[cursorElement]->commands.empty()) {
		warning("Invalid Macintosh language cursor element");
		return currentLanguage;
	}
	const AnimationCommand *cursorCommand = cursors._elements[cursorElement]->commands[0];
	if (cursorCommand->cmd != kActCelSprite || cursorCommand->points.empty() ||
			(uint16)cursorCommand->argAsInt16() >= cursors._cels.size()) {
		warning("Invalid Macintosh language cursor sprite");
		return currentLanguage;
	}

	int selected = 0;
	for (uint i = 0; i < choices.size(); ++i) {
		const uint rowCount = MIN<uint>(3, choices.size() - (i / 3) * 3);
		const uint column = i % 3;
		int center = 316;
		if (rowCount == 2)
			center = column ? 392 : 240;
		else if (rowCount == 3)
			center = column == 0 ? 214 : column == 1 ? 316 : 417;
		const int top = 200 + (i / 3) * 57;
		choices[i].bounds = Common::Rect(center - halfWidth, top, center + halfWidth + 1, top + 42);
		if (choices[i].prefix == currentLanguage)
			selected = i;
	}

	Screen screen(&_vm);
	screen.setClipRect(0, 0, 639, 479);
	screen.setFontColorTable(2, 255);
	screen.setFontInterletter(1);
	byte savedPalette[768];
	_vm._system->getPaletteManager()->grabPalette(savedPalette, 0, 256);
	const bool cursorVisible = CursorMan.isVisible();
	CursorMan.pushCursor(nullptr, 0, 0, 0, 0, 0);
	_vm.setMouseCursor(cursorElement, &cursors);
	_vm._system->getPaletteManager()->setPalette(palette, 0, 256);
	const Common::Rect title(165, 90, 481, 116);
	const Common::Rect accept(271, 379, 363, 407);
	bool done = false;
	bool redraw = true;
	while (!done && !_vm.shouldQuit()) {
		if (redraw) {
			screen.clear();
			screen.drawAnimationElement(&panel, 0, 67, 77);
			for (uint i = 0; i < choices.size(); ++i)
				screen.drawAnimationElement(&flags, choices[i].element, choices[i].bounds.left, choices[i].bounds.top);
			screen.drawAnimationElement(&flags, 0, choices[selected].bounds.left, choices[selected].bounds.top);
			drawMacLanguageText(screen, font, title, choices[selected].name);
			drawMacLanguageText(screen, font, accept, "OK");
			screen.update();
			redraw = false;
		}
		Common::Event event;
		while (!done && events->pollEvent(event)) {
			const int previous = selected;
			if (event.type == Common::EVENT_LBUTTONDOWN) {
				if (accept.contains(event.mouse)) {
					done = true;
				} else {
					for (uint i = 0; i < choices.size(); ++i) {
						if (choices[i].bounds.contains(event.mouse))
							selected = i;
					}
				}
			} else if (event.type == Common::EVENT_KEYDOWN) {
				switch (event.kbd.keycode) {
				case Common::KEYCODE_RETURN:
				case Common::KEYCODE_KP_ENTER:
					done = true;
					break;
				case Common::KEYCODE_HOME:
					selected = 0;
					break;
				case Common::KEYCODE_END:
					selected = choices.size() - 1;
					break;
				case Common::KEYCODE_LEFT:
					selected = (selected + choices.size() - 1) % choices.size();
					break;
				case Common::KEYCODE_RIGHT:
					selected = (selected + 1) % choices.size();
					break;
				case Common::KEYCODE_UP:
					selected = moveMacLanguageRow(selected, choices.size(), -1);
					break;
				case Common::KEYCODE_DOWN:
					selected = moveMacLanguageRow(selected, choices.size(), 1);
					break;
				default:
					break;
				}
			}
			redraw = redraw || selected != previous;
		}
		_vm._system->updateScreen();
		_vm._system->delayMillis(10);
	}
	_vm._system->getPaletteManager()->setPalette(savedPalette, 0, 256);
	CursorMan.popCursor();
	CursorMan.showMouse(cursorVisible);
	_vm._screen->update();
	if (!done)
		return currentLanguage;
	const char language = choices[selected].prefix;
	ConfMan.set("language", Common::getLanguageCode(getMacLanguage(language)));
	ConfMan.flushToDisk();
	return language;
}

} // End of namespace Prisoner
