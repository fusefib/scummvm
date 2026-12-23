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

#include "slickrock/congo/mac/game.h"

#include "common/config-manager.h"
#include "common/macresman.h"
#include "common/ptr.h"
#include "common/system.h"
#include "graphics/font.h"
#include "graphics/fontman.h"

namespace SlickRock {
namespace CongoMac {

bool Game::firstRun() {
	if (ConfMan.hasKey("congo_license") && ConfMan.getBool("congo_license"))
		return true;

	Common::ScopedPtr<Common::SeekableReadStream> file(Common::MacResManager::openFileOrDataFork(Common::Path("License")));
	if (!file || file->size() <= 0 || file->size() > 65536)
		return false;
	Common::String text = file->readString(0, file->size());
	for (uint i = 0; i < text.size(); ++i)
		if (text[i] == '\r')
			text.setChar('\n', i);

	const Graphics::Font *font = FontMan.getFontByUsage(Graphics::FontManager::kGUIFont);
	const Graphics::Font *button = FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont);
	Common::Array<Common::String> lines;
	font->wordWrapText(text, 600, lines);
	const int height = font->getFontHeight();
	const int rows = 360 / height;
	int top = 0;
	enter(6001);
	palette(6200);
	_room.show(6202, true);
	while (!shouldQuit()) {
		if (_dirty) {
			_room.draw(_canvas);
			for (int i = 0; i < rows && i + top < (int)lines.size(); ++i)
				font->drawString(&_canvas, lines[i + top], 20, 32 + i * height, 600, 255);
			const int y = 432 - button->getFontHeight() / 2;
			button->drawString(&_canvas, "NO", 183, y, 75, 255, Graphics::kTextAlignCenter);
			button->drawString(&_canvas, "YES", 374, y, 75, 255, Graphics::kTextAlignCenter);
			_system->copyRectToScreen(_canvas.getPixels(), _canvas.pitch, 0, 0, 640, 480);
			_system->updateScreen();
			_dirty = false;
		}
		Common::Event event;
		if (!pollModal(event)) {
			_system->delayMillis(10);
			continue;
		}
		const bool key = event.type == Common::EVENT_KEYDOWN;
		if (event.type == Common::EVENT_LBUTTONDOWN) {
			Item *target = _room.hit(event.mouse);
			if (target && target->id == 6204)
				return false;
			if (target && target->id == 6205) {
				ConfMan.setBool("congo_license", true);
				ConfMan.flushToDisk();
				return true;
			}
		} else if (key && event.kbd.keycode == Common::KEYCODE_ESCAPE) {
			return false;
		} else if (event.type == Common::EVENT_WHEELDOWN || (key && event.kbd.keycode == Common::KEYCODE_PAGEDOWN)) {
			top = MIN<int>(top + rows - 1, MAX<int>(0, (int)lines.size() - rows));
			_dirty = true;
		} else if (event.type == Common::EVENT_WHEELUP || (key && event.kbd.keycode == Common::KEYCODE_PAGEUP)) {
			top = MAX(0, top - rows + 1);
			_dirty = true;
		}
	}
	return false;
}

void Game::menuHover(int id) {
	if (_sprite.isVideoLoaded())
		return;
	_hover = id;
	Item *button = _room.find(id, Item::kProp);
	if (!button || (button->flags & Item::kVisible))
		return;

	switch (id) {
	case 6010:
		startSprite("START.SMK", 113, 61, "SMKSPRIT", kShowButton);
		break;
	case 6011:
		startSprite("GOTO.SMK", 115, 307, "SMKSPRIT", kShowButton);
		break;
	case 6012:
		startSprite("QUIT.SMK", 108, 184, "SMKSPRIT", kShowButton);
		break;
	case 6014:
		startSprite("HOWTO.SMK", 418, 290, "SMKSPRIT", kShowButton);
		break;
	case 6015:
		startSprite("CREDITS.SMK", 488, 139, "SMKSPRIT", kShowButton);
		break;
	}
}

void Game::menuIdle() {
	static const struct {
		const char *file;
		int x, y;
	} clips[] = {
		{"SPLBIRD1.SMK", 150, 47},
		{"SPLBIRD2.SMK", 258, 15},
		{"SPLLIZRD.SMK", 567, 95}
	};
	if (!_sprite.isVideoLoaded()) {
		// cMenuScrn draws all three sprites before reshuffling.
		if (!_menuLeft) {
			_menuLeft = ARRAYSIZE(clips);
			for (int i = 0; i < _menuLeft; ++i)
				_menuClips[i] = i;
		}
		const int pick = _random.getRandomNumber(_menuLeft - 1);
		const int index = _menuClips[pick];
		_menuClips[pick] = _menuClips[--_menuLeft];
		startSprite(clips[index].file, clips[index].x, clips[index].y);
	}
	after(1000 * _random.getRandomNumberRng(15, 30), kMenuIdle);
}

void Game::menuClick(int id) {
	switch (id) {
	case 6010:
		post(kNewGame);
		break;
	case 6011:
		controlPanel();
		break;
	case 6012:
		quitGame();
		break;
	case 6014:
		post(kPromo);
		break;
	case 6015:
		post(kCredits);
		break;
	}
}

void Game::openingMessage(Message msg) {
	switch (msg) {
	case kIntro:
		enter(6001);
		_canvas.fillRect(Common::Rect(640, 480), 255);
		if (movie("BEGIN", "VCPLOGO.SMK", kAllowSkip, 0, 0) == 0 &&
				movie("BEGIN", "ILLUMINA.SMK", kAllowSkip, 20, 90) == 0)
			movie("BEGIN", "INTROMOV.SMK", kAllowSkip, 110, 50);
		_pending = 6004;
		break;
	case kMenu:
		_pending = 6004;
		break;
	case kMenuIdle:
		menuIdle();
		break;
	case kShowButton:
		_room.show(_hover, true);
		_dirty = true;
		break;
	case kNewGame:
		_sound.music("");
		enter(6005);
		draw();
		movie("BEGIN", "IMOV1.SMK", kAllowSkip, 265, 80);
		_room.show(6005, false);
		draw();
		movie("BEGIN", "PARAGLID.SMK", kAllowSkip, 0, 28, 640, 340);
		newGame();
		break;
	case kPromo:
		_sound.music("");
		enter(6008);
		draw();
		movie("BEGIN", "CNGOPRMO.SMK", kAllowSkip, 162, 116);
		_pending = 6004;
		break;
	case kCredits:
		enter(6009);
		after(15000, kNextCredit);
		break;
	case kNextCredit:
		_room.show(6004, false);
		_room.show(6005, true);
		_dirty = true;
		after(15000, kCreditMovie);
		break;
	case kCreditMovie:
		_room.show(6005, false);
		draw();
		movie("BEGIN", "CREDITS.SMK", kAllowSkip, 172, 0);
		_pending = 6004;
		break;
	default:
		break;
	}
}

} // End of namespace CongoMac
} // End of namespace SlickRock
