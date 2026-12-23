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
#include "common/system.h"

namespace SlickRock {
namespace CongoMac {

static void helpSound(Sound &sound, int id) {
	if (id >= 50 && id <= 57)
		sound.play(10536 + id - 50, Sound::kVoice);
	else if (id == 156)
		sound.play(10542, Sound::kVoice);
	else if (id == 59 || id == 159)
		sound.play(10546, Sound::kVoice);
	else if (id == 60 || id == 160)
		sound.play(10545, Sound::kVoice);
	else if (id == 62)
		sound.play(10548, Sound::kVoice);
}

void Game::controlPanel() {
	if (_state.has(5009) || _state.has(5020))
		return;
	PauseToken pause = pauseEngine();
	_held = 0;
	cursor(500);
	Screen panel, overlay;
	if (!panel.add(_res, 100))
		return;
	const int oldPalette = _palette;
	palette(6004);
	panel.show(118, false);
	// The green arrows belong to the Mac slot list.
	panel.show(1009, false);
	panel.show(1010, false);
	int dialog = 0;
	int pressed = 0;
	bool done = false;
	bool changed = true;
	while (!done && !shouldQuit()) {
		if (changed) {
			panel.show(115, true, pressed == 115 ? 1 : _transitions ? 0 : 2);
			for (int i = 0; i < 2; ++i) {
				Item *bar = panel.find(116 + i);
				if (bar)
					bar->pos.y = 181 - 81 * ConfMan.getInt(i ? "sfx_volume" : "music_volume") / 255;
			}
			panel.draw(_canvas);
			overlay.draw(_canvas);
			_system->copyRectToScreen(_canvas.getPixels(), _canvas.pitch, 0, 0, 640, 480);
			_system->updateScreen();
			changed = false;
		}
		Common::Event event;
		if (!pollModal(event)) {
			_system->delayMillis(10);
			continue;
		}
		if (event.type == Common::EVENT_KEYDOWN && event.kbd.keycode == Common::KEYCODE_ESCAPE) {
			if (!dialog)
				break;
			overlay.clear();
			dialog = pressed = 0;
			changed = true;
			continue;
		}
		if (event.type != Common::EVENT_LBUTTONDOWN && event.type != Common::EVENT_LBUTTONUP)
			continue;
		Screen &screen = dialog ? overlay : panel;
		Item *target = screen.hit(event.mouse);
		const int id = target ? target->id : 0;
		changed = true;
		if (event.type == Common::EVENT_LBUTTONDOWN) {
			pressed = id;
			if (target && target->type == Item::kButton)
				target->frame = 1;
			continue;
		}
		if (pressed)
			screen.show(pressed, true);
		if (!id || id != pressed) {
			pressed = 0;
			continue;
		}
		pressed = 0;
		if (dialog == 105 && id != 100) {
			helpSound(_sound, id);
			continue;
		}
		if (dialog) {
			if (id == 125 && dialog == 101)
				quitGame();
			if (id == 125 && dialog == 103) {
				_posts[0].clear();
				_posts[1].clear();
				_deadline = 0;
				post(kNewGame);
				done = true;
			}
			overlay.clear();
			dialog = 0;
			continue;
		}
		switch (id) {
		case 1003:
			if (canSaveGameStateCurrently())
				saveGameDialog();
			break;
		case 1004:
			done = loadGameDialog();
			break;
		case 1005:
		case 1006:
		case 1007:
			dialog = id == 1005 ? 103 : id == 1006 ? 101 : 105;
			overlay.add(_res, dialog);
			if (dialog == 105)
				_sound.play(10549, Sound::kVoice);
			break;
		case 1008:
			done = true;
			break;
		case 1011:
		case 1012:
		case 1013:
		case 1014: {
			const char *key = id & 1 ? "music_volume" : "sfx_volume";
			const int volume = CLIP(ConfMan.getInt(key) + (id < 1013 ? 10 : -10), 0, 255);
			ConfMan.setInt(key, volume);
			syncSoundSettings();
			break;
		}
		case 115:
			_transitions = !_transitions;
			ConfMan.setBool("slickrock_transitions", _transitions);
			break;
		}
	}
	ConfMan.flushToDisk();
	palette(oldPalette);
	_dirty = true;
}

} // End of namespace CongoMac
} // End of namespace SlickRock
