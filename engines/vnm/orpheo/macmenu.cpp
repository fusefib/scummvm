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
#include "vnm/orpheo/resource.h"
#include "common/macresman.h"
#include "common/ptr.h"
#include "common/system.h"
#include "graphics/blit.h"
#include "graphics/macgui/macmenu.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/paletteman.h"
#include "image/pict.h"

namespace VNM {

namespace Orpheo {

enum { kAbout = -1 };

struct MacMenuState {
	Graphics::ManagedSurface screen;
	Graphics::MacWindowManager wm;
	Common::Event openingEvent;
	Common::Queue<Common::Event> input;
	uint32 started;
	int selection;
	bool updating, tracking, about, saveAllowed;

	MacMenuState() : wm(Graphics::kWMModeNoDesktop | Graphics::kWMModeAutohideMenu |
			Graphics::kWMNoScummVMWallpaper | Graphics::kWMModeNoCursorOverride),
			started(0), selection(0), updating(false), tracking(false), about(false), saveAllowed(true) {
		screen.create(640, 480, Graphics::PixelFormat::createFormatCLUT8());
		wm.setScreen(&screen);
		Graphics::MacMenu *menu = wm.addMenu();
		// addStaticMenus supplies the leading Apple menu.
		static const Graphics::MacMenuData kEmptyMenuList[] = {{0, nullptr, 0, 0, false}};
		menu->addStaticMenus(kEmptyMenuList);
		menu->addMenuItem(menu->addSubMenu(nullptr, 0), "About Are You Afraid?", kAbout);
		menu->setCommandsCallback(select, this);
	}

	bool showAbout(const Graphics::Surface &room) {
		Common::MacResManager application;
		if (!openMacApplication(application))
			return false;
		Common::ScopedPtr<Common::SeekableReadStream> resource(application.getResource(MKTAG('P', 'I', 'C', 'T'), 2000));
		Image::PICTDecoder pict;
		if (!resource || !pict.loadStream(*resource))
			return false;
		const Graphics::Surface *picture = pict.getSurface();
		if (!picture || picture->format.bytesPerPixel != 1 || picture->w > screen.w || picture->h > screen.h)
			return false;

		// DLOG 2000 centers a plain window on the main screen. Its only
		// item is this PICT, which QuickDraw maps into the current palette.
		screen.blitFrom(room);
		Common::Rect frame(picture->w, picture->h);
		frame.moveTo((screen.w - picture->w) / 2, (screen.h - picture->h) / 2);
		uint32 map[256] = {};
		const Graphics::Palette &colors = pict.getPalette();
		for (uint i = 0; i < colors.size(); ++i) {
			byte red, green, blue;
			colors.get(i, red, green, blue);
			map[i] = wm.findBestColor(red, green, blue);
		}
		Graphics::crossBlitMap((byte *)screen.getBasePtr(frame.left, frame.top), (const byte *)picture->getPixels(),
				screen.pitch, picture->pitch, picture->w, picture->h, 1, map);
		frame.grow(1);
		screen.frameRect(frame, wm.findBestColor(0, 0, 0));
		g_system->copyRectToScreen(screen.getPixels(), screen.pitch, 0, 0, screen.w, screen.h);
		return true;
	}

	static void select(int action, Common::String &, void *data) {
		((MacMenuState *)data)->selection = action;
	}
};

} // End of namespace Orpheo

bool Script::declareOrpheoMenu(uint32 pc) {
	Item item;
	uint32 enabled;
	uint32 id;
	uint16 count;
	byte length;
	if (!_program.readItem(pc, item) || !evaluateItem(item, enabled) ||
			!_program.readItem(pc, item) || !evaluateItem(item, id) ||
			!_program.readUint16(pc, count) || !_program.readByte(pc, length))
		return fail(kInvalidData, "Truncated Mac menu header");
	Common::String title;
	while (length--) {
		byte ch;
		if (!_program.readByte(pc, ch))
			return fail(kInvalidData, "Truncated Mac menu title");
		title += char(ch);
	}
	pc += pc & 1;

	if (!_orpheoMenu)
		_orpheoMenu.reset(new Orpheo::MacMenuState());
	Graphics::MacMenu *menu = _orpheoMenu->wm.getMenu();
	int index = 1;
	while (index < menu->numberOfMenus() && menu->getMenuItem(index)->action != int(id))
		++index;
	if (index == menu->numberOfMenus()) {
		menu->addMenuItem(nullptr, title);
		menu->addSubMenu(nullptr, index);
	} else {
		menu->clearSubMenu(index);
	}
	Graphics::MacMenuItem *parent = menu->getMenuItem(index);
	parent->action = id;
	parent->enabled = enabled != 0;
	uint32 handler;
	while (_program.readUint32(pc, handler)) {
		if (handler == 0xffffffff)
			return true;
		if (!handler) {
			menu->addMenuItem(parent->submenu, Common::String(), 0, 0, 0, false);
			continue;
		}
		Common::String label;
		if (!_program.contains(handler, 2) || !_program.readItem(pc, item) || !evaluateItem(item, enabled) ||
				!_program.readString(pc, label))
			break;
		pc += label.size() + 1;
		pc += pc & 1;
		char shortcut = 0;
		if (label.size() >= 2 && label[label.size() - 2] == '/') {
			shortcut = label.lastChar();
			label.erase(label.size() - 2);
		}
		label.trim();
		if (shortcut == 'S' && !_orpheoMenu->saveAllowed)
			enabled = 0;
		menu->addMenuItem(parent->submenu, label, handler, 0, shortcut, enabled != 0);
	}
	return fail(kInvalidData, "Truncated Mac menu items");
}

bool Script::trackingOrpheoMenu() const {
	return _orpheoMenu->tracking || _orpheoMenu->about;
}

void Script::showOrpheoMenu() {
	Orpheo::MacMenuState &state = *_orpheoMenu;
	state.updating = false;
	Common::Event &event = state.openingEvent;
	Graphics::MacMenu *menu = state.wm.getMenu();
	if (event.type == Common::EVENT_LBUTTONDOWN) {
		byte palette[768];
		g_system->getPaletteManager()->grabPalette(palette, 0, 256);
		state.wm.passPalette(palette, 256);
		menu->calcDimensions();
		menu->setVisible(true);
		state.tracking = true;
	}
	menu->processEvent(event);
	if (state.tracking) {
		state.screen.blitFrom(_scene.visibleSurface());
		menu->draw(&state.screen, true);
	} else {
		closeOrpheoMenu();
	}
	while (!state.input.empty() && !state.updating)
		handleEvent(state.input.pop());
}

void Script::closeOrpheoMenu() {
	Orpheo::MacMenuState &state = *_orpheoMenu;
	if (state.selection == Orpheo::kAbout) {
		state.selection = 0;
		if (state.showAbout(_scene.visibleSurface())) {
			state.input.clear(); // PopDialog flushes input before waiting for dismissal.
			state.tracking = false;
			state.about = true;
			return;
		}
	}
	if (state.tracking || state.about) {
		const Graphics::Surface &room = _scene.visibleSurface();
		g_system->copyRectToScreen(room.getPixels(), room.pitch, 0, 0, room.w, room.h);
		state.tracking = false;
		state.about = false;
	}
	_clock.exclude(state.started);
	if (state.selection) {
		// CheckForEvent gives MenuSelect and MenuKey callbacks the same
		// input priority, immediately after the game's key handlers.
		Event selected = {};
		selected.handler = state.selection;
		selected.priority = 127;
		addEvent(selected);
		state.selection = 0;
	}
	_refreshHotspots = true;
}

bool Script::handleOrpheoMenuEvent(const Common::Event &input) {
	Orpheo::MacMenuState &state = *_orpheoMenu;
	Graphics::MacMenu *menu = state.wm.getMenu();
	if (state.about) {
		if (input.type == Common::EVENT_KEYDOWN || input.type == Common::EVENT_LBUTTONDOWN)
			closeOrpheoMenu();
		return true;
	}
	if (state.updating) {
		state.input.push(input);
		return true;
	}
	if (state.tracking) {
		Common::Event event(input);
		if (event.type == Common::EVENT_MOUSEMOVE || event.type == Common::EVENT_LBUTTONUP)
			menu->processEvent(event);
		if (event.type == Common::EVENT_LBUTTONUP) {
			closeOrpheoMenu();
		} else if (menu->isDirty()) {
			state.screen.blitFrom(_scene.visibleSurface());
			menu->draw(&state.screen);
		}
		return true;
	}

	// The original hides the system menu bar. A press in its 20-pixel
	// strip or a Command-key down runs the GNC's update procedure before
	// MenuSelect or MenuKey tests enabled items. Motion alone reaches GNC.
	if (!(input.type == Common::EVENT_LBUTTONDOWN && input.mouse.y < 20) &&
			!(input.type == Common::EVENT_KEYDOWN && (input.kbd.flags & Common::KBD_META)))
		return false;
	// A second menu press can arrive during an update. Keep it ahead of
	// any drag and release already waiting for that menu.
	state.openingEvent = input;
	state.started = _clock.ticks();
	// The retail Mac menu permits Save during view entry, but named packets
	// resume at its start and corrupt handoffs such as the red-door transfer.
	uint32 pc = _pc;
	uint16 opcode;
	state.saveAllowed = _program.readUint16(pc, opcode) && opcode == kOpWait;
	if (_orpheoMenuUpdate) {
		if (pushReturn(_pc, kMacMenuUpdate) && jump(_orpheoMenuUpdate)) {
			++_eventLockDepth;
			_delayUntil = 0;
			state.updating = true;
		}
	} else {
		showOrpheoMenu();
	}
	return true;
}

} // End of namespace VNM
