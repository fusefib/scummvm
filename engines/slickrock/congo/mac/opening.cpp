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

	const Graphics::Font *font = FontMan.getFontByUsage(Graphics::FontManager::kConsoleFont);
	Common::Array<Common::String> lines;
	font->wordWrapText(text, 610, lines);
	const int height = font->getFontHeight();
	const int rows = 350 / height;
	int top = 0;
	enter(6001);
	palette(6200);
	_room.show(6202, true);
	while (!shouldQuit()) {
		if (_dirty) {
			_room.draw(_canvas);
			for (int i = 0; i < rows && i + top < (int)lines.size(); ++i)
				font->drawString(&_canvas, lines[i + top], 15, 36 + i * height, 610, 254);
			font->drawString(&_canvas, "NO", 183, 427, 75, 254, Graphics::kTextAlignCenter);
			font->drawString(&_canvas, "YES", 374, 427, 75, 254, Graphics::kTextAlignCenter);
			_system->copyRectToScreen(_canvas.getPixels(), _canvas.pitch, 0, 0, 640, 480);
			_system->updateScreen();
			_dirty = false;
		}
		Common::Event event;
		if (!_eventMan->pollEvent(event)) {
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
	_hover = id;
	stopSprite();
	switch (id) {
	case 6010:
		startSprite("START.SMK", 113, 61);
		break;
	case 6011:
		startSprite("GOTO.SMK", 115, 307);
		break;
	case 6012:
		startSprite("QUIT.SMK", 108, 184);
		break;
	case 6014:
		startSprite("HOWTO.SMK", 418, 290);
		break;
	case 6015:
		startSprite("CREDITS.SMK", 488, 139);
		break;
	}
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

void Game::handle(Message msg) {
	switch (msg) {
	case kLava:
		lava();
		break;
	case kBats:
		_room.show(3, true);
		_room.show(4, true);
		_dirty = true;
		break;
	case kCloseGate:
		mineGate(false);
		break;
	case kShowChoice:
	case kRateChoice:
	case kNextChoice:
		showClue(msg);
		break;
	case kGreyArrives:
		if (_state.has(5083)) {
			_state.set(5084);
			movie("SMKSPRIT", "M32N2A00.SMK", 146, 210);
			_room.show(4, true);
			after(1700, kGreyLeaves);
		}
		break;
	case kGreyLeaves:
		_room.show(4, false);
		_state.set(5084, false);
		movie("SMKSPRIT", "M32N2BTT.SMK");
		break;
	case kBallStopped:
		ballStopped();
		break;
	case kGasDeath:
		movie("ZINJ", "Z06NDETH.SMK", 0, 28, 640, 340);
		checkpoint();
		break;
	case kAmyVisit:
		_sound.play(10488, Sound::kVoice);
		movie("SMKSPRIT", "Z08S2A00.SMK", 167, 234);
		movie("SMKSPRIT", "Z08S2B00.SMK", 167, 234);
		_sound.play(10489, Sound::kVoice);
		movie("SMKSPRIT", "Z08S2C00.SMK", 0, 234);
		_state.set(1, false);
		_state.set(5035, false);
		_state.set(2);
		loadZinj();
		break;
	case kDartFalls:
		_room.show(23, true);
		break;
	case kBridgeDown:
		movie("JUNGLE", "KJ17N200.SMK", 0, 28, 640, 340);
		_state.set(1513);
		_room.show(1, false);
		_room.show(2, true);
		_room.show(10, false);
		after(20000, kBridgeExpires);
		break;
	case kBridgeExpires:
		_state.set(1513, false);
		_state.give(kIdol);
		if (_view == 1600)
			loadJungle();
		_dirty = true;
		break;
	case kIntro:
		enter(6001);
		_canvas.fillRect(Common::Rect(640, 480), 255);
		if (movie("BEGIN", "VCPLOGO.SMK", 0, 0) == 0 &&
				movie("BEGIN", "ILLUMINA.SMK", 20, 90) == 0)
			movie("BEGIN", "INTROMOV.SMK", 110, 50);
		_pending = 6004;
		break;
	case kMenu:
		_pending = 6004;
		break;
	case kNewGame:
		_sound.music("");
		enter(6005);
		draw();
		movie("BEGIN", "IMOV1.SMK", 265, 80);
		_room.show(6005, false);
		draw();
		movie("BEGIN", "PARAGLID.SMK", 0, 28, 640, 340);
		newGame();
		break;
	case kPromo:
		_sound.music("");
		enter(6008);
		draw();
		movie("BEGIN", "CNGOPRMO.SMK", 162, 116);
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
		movie("BEGIN", "CREDITS.SMK", 172, 0);
		_pending = 6004;
		break;
	default:
		endMessage(msg);
		break;
	}
}

} // End of namespace CongoMac
} // End of namespace SlickRock
