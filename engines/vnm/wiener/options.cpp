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

#include "vnm/wiener/options.h"
#include "vnm/wiener/wiener.h"

#include "backends/keymapper/action.h"
#include "backends/keymapper/standard-actions.h"
#include "common/translation.h"

namespace VNM {

namespace Wiener {

Common::KeymapArray initKeymaps() {
	Common::Keymap *game = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "wiener-game", _("Game controls"));
	game->setPartialMatchAllowed(false);
	Common::Action *action = new Common::Action(Common::kStandardActionLeftClick, _("Left click"));
	action->setLeftClickEvent();
	action->addDefaultInputMapping("MOUSE_LEFT");
	action->addDefaultInputMapping("JOY_A");
	game->addAction(action);

	const Common::KeyActionEntry keys[] = {
		{"CONFIRM", Common::KeyState(Common::KEYCODE_RETURN, Common::ASCII_RETURN), "RETURN", _s("Confirm")},
		{"ESCAPE", Common::KeyState(Common::KEYCODE_ESCAPE, Common::ASCII_ESCAPE), "ESCAPE", _s("Cancel / Skip")},
		{"BUZZ1", Common::KeyState(Common::KEYCODE_q, 'q'), nullptr, _s("Player 1 buzzer (Q)")},
		{"BUZZ2", Common::KeyState(Common::KEYCODE_b, 'b'), nullptr, _s("Player 2 buzzer (B)")},
		{"BUZZ3", Common::KeyState(Common::KEYCODE_p, 'p'), nullptr, _s("Player 3 buzzer (P)")},
		{"ANSWER1", Common::KeyState(Common::KEYCODE_1, '1'), "1", _s("Answer 1")},
		{"ANSWER2", Common::KeyState(Common::KEYCODE_2, '2'), "2", _s("Answer 2")},
		{"ANSWER3", Common::KeyState(Common::KEYCODE_3, '3'), "3", _s("Answer 3")},
		{"ANSWER4", Common::KeyState(Common::KEYCODE_4, '4'), "4", _s("Answer 4")},
		{"ANSWER5", Common::KeyState(Common::KEYCODE_5, '5'), "5", _s("Answer 5")}
	};
	for (uint i = 0; i < ARRAYSIZE(keys); ++i) {
		action = new Common::Action(keys[i].id, _(keys[i].description));
		action->setKeyEvent(keys[i].ks);
		// Leave the letter keys raw: their original case also feeds script input flags.
		if (keys[i].defaultHwId)
			action->addDefaultInputMapping(keys[i].defaultHwId);
		game->addAction(action);
	}

	Common::Keymap *menu = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "wiener-menu", _("Game menu"));
	menu->setPartialMatchAllowed(false);
	action = new Common::Action(Common::kStandardActionOpenMainMenu, _("Game menu"));
	action->setCustomEngineActionEvent(kActionGameMenu);
	action->addDefaultInputMapping("SPACE");
	action->addDefaultInputMapping("F5");
	action->addDefaultInputMapping("JOY_LEFT_SHOULDER");
	menu->addAction(action);

	action = new Common::Action(Common::kStandardActionPause, _("Pause"));
	action->setCustomEngineActionEvent(kActionPause);
	action->addDefaultInputMapping("C+p");
	menu->addAction(action);

	Common::KeymapArray maps;
	maps.push_back(game);
	maps.push_back(menu);
	return maps;
}

} // End of namespace Wiener

} // End of namespace VNM
