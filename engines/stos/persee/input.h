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

#ifndef STOS_PERSEE_INPUT_H
#define STOS_PERSEE_INPUT_H

#include "common/keyboard.h"

namespace Common {
class Keymap;
}

namespace Stos {

namespace Persee {

enum InputAction {
	kActionExits = 0x505300,
	kActionLook,
	kActionScore,
	kActionAthena,
	kActionRepeat,
	kActionSave,
	kActionLoad,
	kActionPicture,
	kActionMap,
	kActionEnd
};

void addShortcuts(Common::Keymap &map);

// Text editing repeats, but submitting a command needs a fresh press.
inline bool isCommandKey(Common::KeyCode key) {
	return key == Common::KEYCODE_RETURN || key == Common::KEYCODE_KP_ENTER ||
	       key == Common::KEYCODE_HELP || key == Common::KEYCODE_UNDO ||
	       (key >= Common::KEYCODE_F1 && key <= Common::KEYCODE_F10);
}

} // namespace Persee

} // namespace Stos

#endif // STOS_PERSEE_INPUT_H
