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

#include "common/algorithm.h"
#include "common/array.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/system.h"
#include "common/translation.h"

#include "engines/metaengine.h"
#include "engines/savestate.h"

#include "graphics/cursorman.h"
#include "graphics/font.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macmenu.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/palette.h"
#include "graphics/paletteman.h"
#include "graphics/primitives.h"

#include "gui/message.h"

#include "prisoner/prisoner.h"
#include "prisoner/mac/language.h"
#include "prisoner/mac/presentation.h"
#include "prisoner/screen.h"

namespace Prisoner {

struct MacDialogItem {
	Common::Rect bounds;
	Common::String text;
	byte type;
	bool enabled;
};

struct MacSaveEntry {
	int slot;
	Common::String name;
	bool writable;
};

static bool compareMacSaveEntries(const MacSaveEntry &a, const MacSaveEntry &b) {
	const int comparison = a.name.compareToIgnoreCase(b.name);
	return comparison ? comparison < 0 : a.slot < b.slot;
}

static Common::String readMacDialogString(Common::MacResManager &application, uint16 id) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(application.getResource(MKTAG('S', 'T', 'R', ' '), id));
	if (!stream || stream->size() < 1)
		return Common::String();
	const uint length = stream->readByte();
	if (length > stream->size() - 1)
		return Common::String();
	Common::String text;
	for (uint i = 0; i < length; ++i)
		text += (char)stream->readByte();
	return stream->err() ? Common::String() : text;
}

static bool readMacDialog(Common::MacResManager &application, uint16 resourceID, bool alert,
		Common::Rect &bounds, Common::Array<MacDialogItem> &items) {
	items.clear();
	Common::ScopedPtr<Common::SeekableReadStream> dialog(application.getResource(
		alert ? MKTAG('A', 'L', 'R', 'T') : MKTAG('D', 'L', 'O', 'G'), resourceID));
	if (!dialog || dialog->size() < (alert ? 12 : 21))
		return false;
	bounds.top = dialog->readSint16BE();
	bounds.left = dialog->readSint16BE();
	bounds.bottom = dialog->readSint16BE();
	bounds.right = dialog->readSint16BE();
	if (!alert)
		dialog->skip(10);
	const uint16 itemID = dialog->readUint16BE();
	if (dialog->err() || !bounds.isValidRect() || bounds.isEmpty())
		return false;
	Common::ScopedPtr<Common::SeekableReadStream> stream(application.getResource(MKTAG('D', 'I', 'T', 'L'), itemID));
	if (!stream || stream->size() < 2)
		return false;
	const uint count = stream->readUint16BE() + 1;
	if (count > (uint64)(stream->size() - stream->pos()) / 14)
		return false;
	for (uint i = 0; i < count; ++i) {
		if (stream->size() - stream->pos() < 14)
			return false;
		MacDialogItem item;
		stream->skip(4);
		item.bounds.top = stream->readSint16BE();
		item.bounds.left = stream->readSint16BE();
		item.bounds.bottom = stream->readSint16BE();
		item.bounds.right = stream->readSint16BE();
		const byte rawType = stream->readByte();
		item.type = rawType & 0x7f;
		item.enabled = !(rawType & 0x80);
		const uint length = stream->readByte();
		if (stream->size() - stream->pos() < length + (length & 1) ||
				!item.bounds.isValidRect() || item.bounds.left < 0 || item.bounds.top < 0 ||
				item.bounds.right > bounds.width() || item.bounds.bottom > bounds.height())
			return false;
		for (uint j = 0; j < length; ++j) {
			const byte value = stream->readByte();
			if (item.type == 4 || item.type == 8 || item.type == 16)
				item.text += (char)value;
		}
		if (length & 1)
			stream->skip(1);
		items.push_back(item);
	}
	return !stream->err();
}

static void drawMacDialogFrame(Graphics::ManagedSurface &screen,
		Graphics::MacWindowManager &windowManager, const Common::Rect &bounds) {
	Common::Rect outline(bounds);
	outline.grow(3);
	screen.fillRect(outline, windowManager._colorWhite);
	screen.frameRect(outline, windowManager._colorBlack);
	outline.grow(-2);
	screen.frameRect(outline, windowManager._colorBlack);
}

static void drawMacDialogButton(Graphics::ManagedSurface &screen,
		Graphics::MacWindowManager &windowManager, const Graphics::Font &font,
		const Common::Rect &bounds, const Common::String &text, bool enabled, bool pressed, bool defaultButton) {
	Graphics::MacPlotData plot(&screen, nullptr, &windowManager.getBuiltinPatterns(),
		1, 0, 0, Common::Point(1, 1), windowManager._colorWhite, false);
	Graphics::Primitives &primitives = windowManager.getDrawPrimitives();
	if (defaultButton) {
		Common::Rect outline(bounds);
		outline.grow(3);
		primitives.drawRoundRect1(outline, 6, windowManager._colorBlack, false, &plot);
		outline.grow(1);
		primitives.drawRoundRect1(outline, 6, windowManager._colorBlack, false, &plot);
	}
	primitives.drawRoundRect1(bounds, 4, windowManager._colorBlack, pressed, &plot);
	const uint32 color = !enabled ? windowManager._colorGray80 :
		pressed ? windowManager._colorWhite : windowManager._colorBlack;
	font.drawString(&screen, text, bounds.left,
		bounds.top + (bounds.height() - font.getFontHeight()) / 2,
		bounds.width(), color, Graphics::kTextAlignCenter);
}

class MacSaveDialog {
public:
	MacSaveDialog(Common::MacResManager &application, Graphics::ManagedSurface &screen,
		Graphics::MacWindowManager &windowManager, const MetaEngine &metaEngine,
		const Common::String &target, bool saving, int autosaveSlot,
		const Graphics::Surface &gameScreen, const byte *gamePalette, const byte *dialogPalette);
	bool loadMacDialog(uint16 resourceID);
	void collectMacSaves();
	void drawMacDialog();
	int handleMacEvent(const Common::Event &event);
	int getMacSelectedSlot() const;
	int findMacSaveName(const Common::String &name) const;
	int findMacFreeSlot() const;
	Common::String getMacSaveName() const;
	void setMacInitialName(const Common::U32String &name, int slot);
	void setMacPreviewText(const Common::String &regular, const Common::String &joker);
	void setMacDirty() { _dirty = true; }

private:
	Common::Rect getMacItemBounds(uint item) const;
	void drawMacButton(uint item);
	void drawMacList();
	void drawMacName();
	void updateMacPreview();
	void selectMacEntry(int selection);
	void moveMacCaret(uint position, bool extend);
	void deleteMacSelection();
	void insertMacText(const Common::U32String &text);
	void scrollMacList(int delta);
	void ensureMacSelectionVisible();
	uint getMacCaretAt(int x) const;
	int getMacVisibleRows() const;
	bool canMacAccept() const;

	Common::MacResManager &_application;
	Graphics::ManagedSurface &_screen;
	Graphics::MacWindowManager &_windowManager;
	const MetaEngine &_metaEngine;
	Common::String _target;
	const Graphics::Font *_font;
	const Graphics::Surface &_gameScreen;
	const byte *_gamePalette;
	Graphics::PaletteLookup _paletteLookup;
	Common::Rect _bounds;
	Common::Array<MacDialogItem> _items;
	Common::Array<MacSaveEntry> _entries;
	Graphics::ManagedSurface _preview;
	Common::String _previewText;
	Common::String _jokerText;
	Common::U32String _name;
	int _autosaveSlot;
	int _selection;
	int _top;
	int _pressed;
	int _nameScroll;
	uint _caret;
	uint _anchor;
	uint32 _lastBlink;
	uint32 _lastClick;
	int _lastClickedEntry;
	bool _saving;
	bool _jokerAvailable;
	bool _jokerPreview;
	bool _editFocus;
	bool _dragName;
	bool _caretVisible;
	bool _dirty;
	bool _previewDirty;
};

MacSaveDialog::MacSaveDialog(Common::MacResManager &application, Graphics::ManagedSurface &screen,
		Graphics::MacWindowManager &windowManager, const MetaEngine &metaEngine,
		const Common::String &target, bool saving, int autosaveSlot,
		const Graphics::Surface &gameScreen, const byte *gamePalette, const byte *dialogPalette) :
		_application(application), _screen(screen), _windowManager(windowManager),
		_metaEngine(metaEngine), _target(target),
		_font(windowManager._fontMan->getFont(Graphics::MacFont(Graphics::kMacFontSystem, 12))),
		_gameScreen(gameScreen), _gamePalette(gamePalette), _autosaveSlot(autosaveSlot), _selection(-1), _top(0),
		_pressed(0), _nameScroll(0), _caret(0), _anchor(0), _lastBlink(0),
		_lastClick(0), _lastClickedEntry(-1), _saving(saving), _jokerAvailable(false),
		_jokerPreview(false), _editFocus(saving), _dragName(false), _caretVisible(true),
		_dirty(true), _previewDirty(true) {
	_paletteLookup.setPalette(dialogPalette, 256);
}

bool MacSaveDialog::loadMacDialog(uint16 resourceID) {
	if (!_font || !readMacDialog(_application, resourceID, false, _bounds, _items) ||
			_items.size() != (_saving ? 14U : 12U) || _bounds.left < 4 || _bounds.top < 4 ||
			_bounds.right + 4 > _screen.w || _bounds.bottom + 4 > _screen.h)
		return false;
	const Common::Rect previewBounds = _items[_saving ? 12 : 9].bounds;
	if (_items[0].type != 4 || _items[1].type != 4 ||
			_items[0].bounds.isEmpty() || _items[1].bounds.isEmpty() ||
			_items[6].type != 0 || _items[6].bounds.width() < 32 ||
			_items[6].bounds.height() < MAX(36, _font->getFontHeight() + 4) ||
			previewBounds.width() <= 2 || previewBounds.height() <= 2 ||
			(_saving && (_items[9].type != 16 || _items[9].bounds.width() < 8 ||
				_items[9].bounds.height() < 3)))
		return false;
	_items[4].enabled = false;
	_items[5].enabled = false;
	return true;
}

void MacSaveDialog::collectMacSaves() {
	const SaveStateList saves = _metaEngine.listSaves(_target.c_str());
	for (uint i = 0; i < saves.size(); ++i) {
		const int slot = saves[i].getSaveSlot();
		if (slot < 0 || slot > _metaEngine.getMaximumSaveSlot())
			continue;
		if (slot == _autosaveSlot) {
			_jokerAvailable = true;
			continue;
		}
		MacSaveEntry entry;
		entry.slot = slot;
		entry.name = saves[i].getDescription();
		entry.writable = !saves[i].getWriteProtectedFlag() && !saves[i].getLocked();
		_entries.push_back(entry);
	}
	Common::sort(_entries.begin(), _entries.end(), compareMacSaveEntries);
	if (!_saving && !_entries.empty())
		_selection = 0;
	if (!_saving)
		_items[10].enabled = _jokerAvailable;
}

Common::Rect MacSaveDialog::getMacItemBounds(uint item) const {
	Common::Rect bounds = _items[item - 1].bounds;
	bounds.translate(_bounds.left, _bounds.top);
	return bounds;
}

int MacSaveDialog::getMacSelectedSlot() const {
	return _selection >= 0 && (uint)_selection < _entries.size() ? _entries[_selection].slot : -1;
}

int MacSaveDialog::findMacSaveName(const Common::String &name) const {
	if (_selection >= 0 && _entries[_selection].name.equalsIgnoreCase(name))
		return _entries[_selection].writable ? _entries[_selection].slot : -2;
	for (uint i = 0; i < _entries.size(); ++i) {
		if (_entries[i].name.equalsIgnoreCase(name))
			return _entries[i].writable ? _entries[i].slot : -2;
	}
	return -1;
}

int MacSaveDialog::findMacFreeSlot() const {
	for (int slot = 1; slot <= _metaEngine.getMaximumSaveSlot(); ++slot) {
		if (slot == _autosaveSlot)
			continue;
		bool used = false;
		for (uint i = 0; i < _entries.size(); ++i)
			used |= _entries[i].slot == slot;
		if (!used)
			return slot;
	}
	return -1;
}

Common::String MacSaveDialog::getMacSaveName() const {
	Common::String name = _name.encode();
	name.trim();
	return name;
}

void MacSaveDialog::setMacInitialName(const Common::U32String &name, int slot) {
	_name = name;
	_caret = _name.size();
	_anchor = 0;
	for (uint i = 0; i < _entries.size(); ++i) {
		if (_entries[i].slot == slot)
			_selection = i;
	}
	ensureMacSelectionVisible();
	_dirty = true;
}

void MacSaveDialog::setMacPreviewText(const Common::String &regular, const Common::String &joker) {
	_previewText = regular;
	_jokerText = joker;
}

bool MacSaveDialog::canMacAccept() const {
	if (!_saving)
		return getMacSelectedSlot() >= 0;
	const Common::String name = getMacSaveName();
	if (name.empty())
		return false;
	const int matching = findMacSaveName(name);
	return matching >= 0 || (matching == -1 && findMacFreeSlot() >= 0);
}

void MacSaveDialog::drawMacButton(uint item) {
	const MacDialogItem &button = _items[item - 1];
	const Common::Rect bounds = getMacItemBounds(item);
	const bool enabled = button.enabled && (item != 1 || canMacAccept());
	const bool pressed = enabled && _pressed == (int)item;
	drawMacDialogButton(_screen, _windowManager, *_font, bounds, button.text, enabled, pressed, item == 1);
}

int MacSaveDialog::getMacVisibleRows() const {
	return MAX(1, (_items[6].bounds.height() - 4) / (_font->getFontHeight() + 2));
}

void MacSaveDialog::ensureMacSelectionVisible() {
	if (_selection >= 0) {
		if (_selection < _top)
			_top = _selection;
		if (_selection >= _top + getMacVisibleRows())
			_top = _selection - getMacVisibleRows() + 1;
	}
	_top = CLIP(_top, 0, MAX(0, (int)_entries.size() - getMacVisibleRows()));
}

void MacSaveDialog::scrollMacList(int delta) {
	_top = CLIP(_top + delta, 0, MAX(0, (int)_entries.size() - getMacVisibleRows()));
	_dirty = true;
}

void MacSaveDialog::selectMacEntry(int selection) {
	if (_entries.empty())
		return;
	_selection = CLIP(selection, 0, (int)_entries.size() - 1);
	_jokerPreview = false;
	ensureMacSelectionVisible();
	if (_saving) {
		_name = Common::U32String(_entries[_selection].name);
		_caret = _name.size();
		_anchor = 0;
		_nameScroll = 0;
	}
	_dirty = true;
	_previewDirty = true;
}

void MacSaveDialog::drawMacList() {
	const Common::Rect bounds = getMacItemBounds(7);
	_screen.frameRect(bounds, _windowManager._colorBlack);
	const int rowHeight = _font->getFontHeight() + 2;
	for (int row = 0; row < getMacVisibleRows(); ++row) {
		const int index = _top + row;
		if ((uint)index >= _entries.size())
			break;
		const int top = bounds.top + 2 + row * rowHeight;
		const bool selected = index == _selection;
		if (selected)
			_screen.fillRect(Common::Rect(bounds.left + 1, top, bounds.right - 16, top + rowHeight), _windowManager._colorBlack);
		const Common::String name = Common::U32String(_entries[index].name).encode(Common::kMacRoman);
		_font->drawString(&_screen, name, bounds.left + 4, top,
			bounds.width() - 24, selected ? _windowManager._colorWhite : _windowManager._colorBlack);
	}
	const int barLeft = bounds.right - 16;
	_screen.vLine(barLeft, bounds.top, bounds.bottom - 1, _windowManager._colorBlack);
	_screen.hLine(barLeft, bounds.top + 15, bounds.right - 1, _windowManager._colorBlack);
	_screen.hLine(barLeft, bounds.bottom - 16, bounds.right - 1, _windowManager._colorBlack);
	for (int i = 0; i < 5; ++i) {
		_screen.hLine(barLeft + 7 - i, bounds.top + 5 + i, barLeft + 7 + i, _windowManager._colorBlack);
		_screen.hLine(barLeft + 3 + i, bounds.bottom - 10 + i, barLeft + 11 - i, _windowManager._colorBlack);
	}
	if ((int)_entries.size() > getMacVisibleRows()) {
		const int track = bounds.height() - 32;
		const int thumbHeight = MAX(12, track * getMacVisibleRows() / (int)_entries.size());
		const int thumbTop = bounds.top + 16 + (track - thumbHeight) * _top /
			((int)_entries.size() - getMacVisibleRows());
		_screen.fillRect(Common::Rect(barLeft + 1, thumbTop, bounds.right - 1, thumbTop + thumbHeight), _windowManager._colorGrayEE);
		_screen.frameRect(Common::Rect(barLeft, thumbTop, bounds.right, thumbTop + thumbHeight), _windowManager._colorBlack);
	}
}

void MacSaveDialog::moveMacCaret(uint position, bool extend) {
	_caret = MIN(position, _name.size());
	if (!extend)
		_anchor = _caret;
	_caretVisible = true;
	_lastBlink = g_system->getMillis();
	_dirty = true;
}

void MacSaveDialog::deleteMacSelection() {
	const uint first = MIN(_anchor, _caret);
	const uint last = MAX(_anchor, _caret);
	if (last > first)
		_name = _name.substr(0, first) + _name.substr(last);
	moveMacCaret(first, false);
}

void MacSaveDialog::insertMacText(const Common::U32String &text) {
	deleteMacSelection();
	for (uint i = 0; i < text.size() && _name.size() < 31; ++i) {
		if (text[i] < 32 || text[i] == 127)
			continue;
		_name.insertChar(text[i], _caret++);
	}
	_anchor = _caret;
	_dirty = true;
}

uint MacSaveDialog::getMacCaretAt(int x) const {
	const Common::Rect bounds = getMacItemBounds(10);
	const int textX = x - bounds.left - 3 + _nameScroll;
	int width = 0;
	for (uint i = 0; i < _name.size(); ++i) {
		const int nextWidth = _font->getStringWidth(Common::U32String(_name[i]).encode(Common::kMacRoman));
		if (textX < width + nextWidth / 2)
			return i;
		width += nextWidth;
	}
	return _name.size();
}

void MacSaveDialog::drawMacName() {
	Common::Rect bounds = getMacItemBounds(10);
	bounds.grow(1);
	_screen.frameRect(bounds, _windowManager._colorBlack);
	bounds.grow(-1);
	Graphics::ManagedSurface field(_screen, bounds);
	const int caretX = _font->getStringWidth(_name.substr(0, _caret).encode(Common::kMacRoman));
	_nameScroll = MIN(_nameScroll, caretX);
	_nameScroll = MAX(_nameScroll, caretX - field.w + 6);
	const int textX = 3 - _nameScroll;
	const int textY = (field.h - _font->getFontHeight()) / 2;
	_font->drawString(&field, _name.encode(Common::kMacRoman), textX, textY,
		field.w - textX, _windowManager._colorBlack);
	if (_editFocus && _anchor != _caret) {
		const uint first = MIN(_anchor, _caret);
		const uint last = MAX(_anchor, _caret);
		const Common::String selected = _name.substr(first, last - first).encode(Common::kMacRoman);
		const int left = textX + _font->getStringWidth(_name.substr(0, first).encode(Common::kMacRoman));
		const int right = left + _font->getStringWidth(selected);
		Common::Rect selection(CLIP(left, 0, (int)field.w), 1,
			CLIP(right, 0, (int)field.w), field.h - 1);
		if (!selection.isEmpty()) {
			field.fillRect(selection, _windowManager._colorBlack);
			_font->drawString(&field, selected, left, textY, field.w - left, _windowManager._colorWhite);
		}
	} else if (_editFocus && _caretVisible) {
		field.vLine(CLIP(textX + caretX, 0, (int)field.w - 1), 1, field.h - 2, _windowManager._colorBlack);
	}
}

void MacSaveDialog::updateMacPreview() {
	if (!_previewDirty)
		return;
	_previewDirty = false;
	const Common::Rect bounds = getMacItemBounds(_saving ? 13 : 10);
	_preview.create(bounds.width() - 2, bounds.height() - 2, Graphics::PixelFormat::createFormatCLUT8());
	_preview.clear(_windowManager._colorBlack);
	const int slot = _jokerPreview ? _autosaveSlot : getMacSelectedSlot();
	SaveStateDescriptor descriptor;
	const Graphics::Surface *source = nullptr;
	if (_saving) {
		source = &_gameScreen;
	} else if (slot >= 0) {
		descriptor = _metaEngine.querySaveMetaInfos(_target.c_str(), slot);
		source = descriptor.getThumbnail();
	}
	if (!source || source->w <= 0 || source->h <= 0 || !source->getPixels())
		return;
	for (int y = 0; y < _preview.h; ++y) {
		const int srcY = CLIP((82 + y * 320 / _preview.h) * source->h / 480, 0, source->h - 1);
		byte *dest = (byte *)_preview.getBasePtr(0, y);
		for (int x = 0; x < _preview.w; ++x) {
			const uint32 pixel = source->getPixel(x * source->w / _preview.w, srcY);
			byte r;
			byte g;
			byte b;
			if (source->format.bytesPerPixel == 1) {
				r = _gamePalette[pixel * 3];
				g = _gamePalette[pixel * 3 + 1];
				b = _gamePalette[pixel * 3 + 2];
			} else {
				source->format.colorToRGB(pixel, r, g, b);
			}
			dest[x] = _paletteLookup.findBestColor(r, g, b);
		}
	}
}

void MacSaveDialog::drawMacDialog() {
	if (_saving && _editFocus && g_system->getMillis() - _lastBlink >= 500) {
		_lastBlink = g_system->getMillis();
		_caretVisible = !_caretVisible;
		_dirty = true;
	}
	if (!_dirty)
		return;
	_dirty = false;
	drawMacDialogFrame(_screen, _windowManager, _bounds);
	for (uint i = 0; i < _items.size(); ++i) {
		const MacDialogItem &item = _items[i];
		const Common::Rect bounds = getMacItemBounds(i + 1);
		if (item.type == 4)
			drawMacButton(i + 1);
		else if (item.type == 8)
			_font->drawString(&_screen, item.text, bounds.left, bounds.top,
				bounds.width(), _windowManager._colorBlack);
		else if (item.type == 64)
			_screen.hLine(bounds.left, bounds.top, bounds.right - 1, _windowManager._colorBlack);
	}
	drawMacList();
	if (_saving)
		drawMacName();
	updateMacPreview();
	const Common::Rect imageBounds = getMacItemBounds(_saving ? 13 : 10);
	_screen.frameRect(imageBounds, _windowManager._colorBlack);
	_screen.blitFrom(_preview, Common::Point(imageBounds.left + 1, imageBounds.top + 1));
	const Common::Rect labelBounds = getMacItemBounds(_saving ? 14 : 12);
	_font->drawString(&_screen, _jokerPreview ? _jokerText : _previewText,
		labelBounds.left, labelBounds.top, labelBounds.width(),
		_windowManager._colorBlack, Graphics::kTextAlignCenter);
}

int MacSaveDialog::handleMacEvent(const Common::Event &event) {
	const Common::Rect list = getMacItemBounds(7);
	if (event.type == Common::EVENT_WHEELUP || event.type == Common::EVENT_WHEELDOWN) {
		if (list.contains(event.mouse))
			scrollMacList(event.type == Common::EVENT_WHEELUP ? -1 : 1);
	} else if (event.type == Common::EVENT_LBUTTONDOWN) {
		_pressed = 0;
		for (uint i = 0; i < _items.size(); ++i) {
			if (_items[i].type == 4 && _items[i].enabled &&
					(i != 0 || canMacAccept()) && getMacItemBounds(i + 1).contains(event.mouse))
				_pressed = i + 1;
		}
		if (_saving && getMacItemBounds(10).contains(event.mouse)) {
			_editFocus = true;
			_dragName = true;
			moveMacCaret(getMacCaretAt(event.mouse.x), false);
		} else if (list.contains(event.mouse)) {
			_editFocus = false;
			if (event.mouse.x >= list.right - 16) {
				if (event.mouse.y < list.top + 16)
					scrollMacList(-1);
				else if (event.mouse.y >= list.bottom - 16)
					scrollMacList(1);
				else
					scrollMacList(event.mouse.y < (list.top + list.bottom) / 2 ? -getMacVisibleRows() : getMacVisibleRows());
			} else {
				const int entry = _top + (event.mouse.y - list.top - 2) / (_font->getFontHeight() + 2);
				if (entry >= 0 && (uint)entry < _entries.size()) {
					selectMacEntry(entry);
					const uint32 now = g_system->getMillis();
					if (!_saving && entry == _lastClickedEntry && now - _lastClick < 400)
						return 1;
					_lastClick = now;
					_lastClickedEntry = entry;
				}
			}
		} else if (!_saving && _jokerAvailable && getMacItemBounds(10).contains(event.mouse)) {
			_jokerPreview = true;
			_previewDirty = true;
		}
		_dirty = true;
	} else if (event.type == Common::EVENT_MOUSEMOVE) {
		if (_dragName)
			moveMacCaret(getMacCaretAt(event.mouse.x), true);
		if (_pressed && !getMacItemBounds(_pressed).contains(event.mouse)) {
			_pressed = 0;
			_dirty = true;
		}
	} else if (event.type == Common::EVENT_LBUTTONUP) {
		_dragName = false;
		if (_jokerPreview) {
			_jokerPreview = false;
			_previewDirty = true;
		}
		const int result = _pressed;
		_pressed = 0;
		_dirty = true;
		if (result && getMacItemBounds(result).contains(event.mouse))
			return result;
	} else if (event.type == Common::EVENT_KEYDOWN) {
		const Common::KeyCode key = event.kbd.keycode;
		const bool command = (event.kbd.flags & (Common::KBD_CTRL | Common::KBD_META)) != 0;
		const bool shift = (event.kbd.flags & Common::KBD_SHIFT) != 0;
		if (key == Common::KEYCODE_ESCAPE || (command && key == Common::KEYCODE_PERIOD))
			return 2;
		if (key == Common::KEYCODE_RETURN || key == Common::KEYCODE_KP_ENTER)
			return canMacAccept() ? 1 : 0;
		if (key == Common::KEYCODE_TAB && _saving) {
			_editFocus = !_editFocus;
			_dirty = true;
			return 0;
		}
		if (_saving && _editFocus) {
			if (command) {
				if (key == Common::KEYCODE_a) {
					_anchor = 0;
					moveMacCaret(_name.size(), true);
				} else if (key == Common::KEYCODE_c || key == Common::KEYCODE_x) {
					const uint first = MIN(_anchor, _caret);
					const uint last = MAX(_anchor, _caret);
					if (last > first) {
						g_system->setTextInClipboard(_name.substr(first, last - first));
						if (key == Common::KEYCODE_x)
							deleteMacSelection();
					}
				} else if (key == Common::KEYCODE_v) {
					insertMacText(g_system->getTextFromClipboard());
				}
			} else if (key == Common::KEYCODE_LEFT) {
				moveMacCaret(!shift && _anchor != _caret ? MIN(_anchor, _caret) : (_caret ? _caret - 1 : 0), shift);
			} else if (key == Common::KEYCODE_RIGHT) {
				moveMacCaret(!shift && _anchor != _caret ? MAX(_anchor, _caret) : _caret + 1, shift);
			} else if (key == Common::KEYCODE_HOME) {
				moveMacCaret(0, shift);
			} else if (key == Common::KEYCODE_END) {
				moveMacCaret(_name.size(), shift);
			} else if (key == Common::KEYCODE_BACKSPACE || key == Common::KEYCODE_DELETE) {
				if (_anchor != _caret) {
					deleteMacSelection();
				} else if (key == Common::KEYCODE_BACKSPACE && _caret) {
					_name.deleteChar(_caret - 1);
					moveMacCaret(_caret - 1, false);
				} else if (key == Common::KEYCODE_DELETE && _caret < _name.size()) {
					_name.deleteChar(_caret);
					_dirty = true;
				}
			} else if (event.kbd.ascii >= 32 && event.kbd.ascii != 127) {
				insertMacText(Common::U32String(event.kbd.ascii));
			}
		} else if (key == Common::KEYCODE_UP) {
			selectMacEntry(_selection - 1);
		} else if (key == Common::KEYCODE_DOWN) {
			selectMacEntry(_selection + 1);
		} else if (key == Common::KEYCODE_PAGEUP) {
			selectMacEntry(_selection - getMacVisibleRows());
		} else if (key == Common::KEYCODE_PAGEDOWN) {
			selectMacEntry(_selection + getMacVisibleRows());
		} else if (key == Common::KEYCODE_HOME) {
			selectMacEntry(0);
		} else if (key == Common::KEYCODE_END) {
			selectMacEntry(_entries.size() - 1);
		}
	}
	return 0;
}

bool MacPresentation::runMacSaveLoad(bool saving) {
	if (saving ? !_vm.canSaveGameStateCurrently() : !_vm.canLoadGameStateCurrently())
		return false;
	if (!_macMenuActive)
		_vm._system->getPaletteManager()->grabPalette(_macGamePalette, 0, 256);
	byte palette[768];
	if (!loadMacImage(142, palette) || !initializeMacMenu())
		return false;
	const MetaEngine *metaEngine = _vm.getMetaEngine();
	const uint16 languageOffset = getMacLanguageResourceOffset(_vm._languageChar);
	const Graphics::Surface *gameScreen = _vm._menuBackgroundSaved ?
		_vm._menuBackgroundSurface : _vm._screen->getScreen();
	MacSaveDialog dialog(_application, _macScreen, *_macWindowManager, *metaEngine,
		ConfMan.getActiveDomainName(), saving, _vm.getAutosaveSlot(),
		*gameScreen, _macGamePalette, palette);
	if (!dialog.loadMacDialog((saving ? 201 : 200) + languageOffset))
		return false;
	dialog.collectMacSaves();
	dialog.setMacPreviewText(readMacDialogString(_application, 202 + languageOffset),
		readMacDialogString(_application, 200 + languageOffset));
	if (saving) {
		Common::U32String name;
		if (_macSaveSlot >= 0) {
			const SaveStateDescriptor descriptor = metaEngine->querySaveMetaInfos(ConfMan.getActiveDomainName().c_str(), _macSaveSlot);
			if (descriptor.getSaveSlot() == _macSaveSlot)
				name = Common::U32String(descriptor.getDescription());
		}
		if (name.empty()) {
			Common::String defaultName = readMacDialogString(_application, 201 + languageOffset);
			const uint marker = defaultName.find("%d");
			if (marker != Common::String::npos)
				defaultName.replace(marker, 2, Common::String::format("%d", MAX(1, dialog.findMacFreeSlot())));
			name = Common::U32String(defaultName, Common::kMacRoman);
		}
		dialog.setMacInitialName(name, _macSaveSlot);
	}
	const bool keepSoundsOnPause = _vm._keepSoundsOnPause;
	_vm._keepSoundsOnPause = true;
	PauseToken pause = _vm.pauseEngine();
	const bool cursorVisible = CursorMan.isVisible();
	_macWindowManager->pushCursor(Graphics::kMacCursorArrow);
	CursorMan.showMouse(true);
	_vm._system->getPaletteManager()->setPalette(palette, 0, 256);
	_macWindowManager->passPalette(palette, 256);
	_macMenu->closeMenu();
	_macMenu->draw(&_macScreen, true);
	Graphics::ManagedSurface savedCover;
	savedCover.copyFrom(_macScreen);
	bool done = false;
	bool successful = false;
	while (!done && !_vm.shouldQuit()) {
		Common::Event event;
		while (!done && _vm._system->getEventManager()->pollEvent(event)) {
			const int result = dialog.handleMacEvent(event);
			if (result == 2) {
				done = true;
			} else if (result == 1 || (!saving && result == 11)) {
				const Common::String name = dialog.getMacSaveName();
				int slot = saving ? dialog.findMacSaveName(name) :
					result == 11 ? _vm.getAutosaveSlot() : dialog.getMacSelectedSlot();
				if (saving && slot >= 0) {
					GUI::MessageDialog replace(Common::U32String::format(
						_("A saved game named '%s' already exists. Replace it?"), name.c_str()), _("Replace"), _("Cancel"));
					if (replace.runModal() != GUI::kMessageOK) {
						dialog.setMacDirty();
						continue;
					}
				}
				if (saving && slot == -1)
					slot = dialog.findMacFreeSlot();
				if (slot < 0)
					continue;
				_vm._system->getPaletteManager()->setPalette(_macGamePalette, 0, 256);
				const Graphics::Surface *gameScreen = _vm._screen->getScreen();
				_vm._system->copyRectToScreen(gameScreen->getPixels(), gameScreen->pitch, 0, 0, gameScreen->w, gameScreen->h);
				const Common::Error error = saving ? _vm.saveGameState(slot, name) : _vm.loadGameState(slot);
				if (error.getCode() == Common::kNoError) {
					successful = true;
					done = true;
				} else {
					GUI::MessageDialog message(Common::U32String(error.getDesc()));
					message.runModal();
					dialog.setMacDirty();
				}
				_vm._system->getPaletteManager()->setPalette(palette, 0, 256);
			}
		}
		if (!done) {
			dialog.drawMacDialog();
			presentMacScreen();
			_vm._system->delayMillis(10);
		}
	}
	_macScreen.copyFrom(savedCover);
	_macWindowManager->popCursor();
	CursorMan.showMouse(cursorVisible);
	if (_macMenuActive) {
		presentMacScreen();
	} else {
		_vm._system->getPaletteManager()->setPalette(successful && !saving ? _vm._effectPalette : _macGamePalette, 0, 256);
		_vm._screen->update();
	}
	pause.clear();
	if (_vm.isPaused())
		_vm._keepSoundsOnPause = keepSoundsOnPause;
	if (!_macMenuActive) {
		_vm._currMouseCursor = -1;
		_vm.resetMouseCursorValues();
		_vm.initInput();
		_vm.resetFrameValues();
	}
	return successful;
}

bool MacPresentation::confirmMacQuit() {
	if (!_vm.canSaveGameStateCurrently())
		return true;
	if (!_macMenuActive || !_macWindowManager)
		return false;
	const Graphics::Font *font = _macWindowManager->_fontMan->getFont(Graphics::MacFont(Graphics::kMacFontSystem, 12));
	Common::Rect bounds;
	Common::Array<MacDialogItem> items;
	const uint16 resourceID = 143 + getMacLanguageResourceOffset(_vm._languageChar);
	if (!font || !readMacDialog(_application, resourceID, true, bounds, items) ||
			items.size() != 5 || bounds.left < 4 || bounds.top < 4 ||
			bounds.right + 4 > _macScreen.w || bounds.bottom + 4 > _macScreen.h ||
			items[3].type != 8 || items[3].bounds.isEmpty())
		return false;
	for (uint i = 0; i < 3; ++i) {
		if (items[i].type != 4 || items[i].bounds.isEmpty())
			return false;
	}
	byte palette[768];
	if (!loadMacImage(142, palette))
		return false;
	_macMenu->closeMenu();
	_macMenu->draw(&_macScreen, true);
	Common::Rect savedBounds(bounds);
	savedBounds.grow(4);
	Graphics::ManagedSurface saved;
	saved.create(savedBounds.width(), savedBounds.height(), _macScreen.format);
	saved.copyRectToSurface(_macScreen.getBasePtr(savedBounds.left, savedBounds.top),
		_macScreen.pitch, 0, 0, savedBounds.width(), savedBounds.height());
	for (uint i = 0; i < items.size(); ++i)
		items[i].bounds.translate(bounds.left, bounds.top);
	Common::Array<Common::String> lines;
	font->wordWrapText(items[3].text, items[3].bounds.width(), lines);
	int result = 0;
	int pressed = 0;
	bool dirty = true;
	while (!result && !_vm.shouldQuit()) {
		if (dirty) {
			drawMacDialogFrame(_macScreen, *_macWindowManager, bounds);
			for (uint i = 0; i < 3; ++i)
				drawMacDialogButton(_macScreen, *_macWindowManager, *font, items[i].bounds,
					items[i].text, true, pressed == (int)i + 1, i == 0);
			int textY = items[3].bounds.top;
			for (uint i = 0; i < lines.size() && textY + font->getFontHeight() <= items[3].bounds.bottom; ++i) {
				font->drawString(&_macScreen, lines[i], items[3].bounds.left, textY,
					items[3].bounds.width(), _macWindowManager->_colorBlack);
				textY += font->getFontHeight();
			}
			presentMacScreen();
			dirty = false;
		}
		Common::Event event;
		while (!result && _vm._system->getEventManager()->pollEvent(event)) {
			if (event.type == Common::EVENT_LBUTTONDOWN) {
				for (uint i = 0; i < 3; ++i) {
					if (items[i].bounds.contains(event.mouse))
						pressed = i + 1;
				}
				dirty = true;
			} else if (event.type == Common::EVENT_MOUSEMOVE) {
				if (pressed && !items[pressed - 1].bounds.contains(event.mouse)) {
					pressed = 0;
					dirty = true;
				}
			} else if (event.type == Common::EVENT_LBUTTONUP) {
				if (pressed && items[pressed - 1].bounds.contains(event.mouse))
					result = pressed;
				pressed = 0;
				dirty = true;
			} else if (event.type == Common::EVENT_KEYDOWN) {
				if (event.kbd.keycode == Common::KEYCODE_RETURN || event.kbd.keycode == Common::KEYCODE_KP_ENTER)
					result = 1;
				else if (event.kbd.keycode == Common::KEYCODE_ESCAPE ||
						(event.kbd.keycode == Common::KEYCODE_PERIOD && (event.kbd.flags & (Common::KBD_CTRL | Common::KBD_META))))
					result = 2;
			}
		}
		if (!result)
			_vm._system->delayMillis(10);
	}
	_macScreen.copyRectToSurface(saved.getPixels(), saved.pitch, savedBounds.left, savedBounds.top, saved.w, saved.h);
	presentMacScreen();
	return result == 3 || (result == 1 && runMacSaveLoad(true));
}

} // End of namespace Prisoner
