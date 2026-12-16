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

#ifndef VNM_WIENER_OPTIONS_H
#define VNM_WIENER_OPTIONS_H

#include "backends/keymapper/keymap.h"

struct ExtraGuiOption;

namespace GUI {
class GuiObject;
class OptionsContainerWidget;
}

namespace VNM {

namespace Wiener {

enum WienerAction {
	kActionGameMenu = 1,
	kActionPause,
	kActionSkip
};

void registerDefaultSettings();
int readQuizTimeoutPercent(const Common::String &target);
GUI::OptionsContainerWidget *buildEngineOptionsWidget(GUI::GuiObject *boss, const Common::String &name,
		const Common::String &target, const ExtraGuiOption *alphaDissolves);
Common::KeymapArray initKeymaps(const char *target);

} // End of namespace Wiener

} // End of namespace VNM

#endif // VNM_WIENER_OPTIONS_H
