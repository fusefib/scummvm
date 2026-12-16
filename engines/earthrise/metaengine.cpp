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

#include "base/plugins.h"

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymapper.h"
#include "backends/keymapper/standard-actions.h"
#include "common/translation.h"
#include "engines/advancedDetector.h"

#include "earthrise/earthrise.h"
#include "earthrise/input.h"

class EarthriseMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
public:
	const char *getName() const override {
		return "earthrise";
	}

	bool hasFeature(MetaEngineFeature feature) const override {
		return checkExtendedSaves(feature) || feature == kSupportsLoadingDuringStartup;
	}

	Common::Error createInstance(OSystem *system, Engine **engine,
								 const ADGameDescription *description) const override {
		*engine = new Earthrise::EarthriseEngine(system, description);
		return Common::kNoError;
	}

	Common::KeymapArray initKeymaps(const char *target) const override;
};

Common::KeymapArray EarthriseMetaEngine::initKeymaps(const char *) const {
	using namespace Common;
	using namespace Earthrise;

	struct Binding {
		InputAction action;
		const char *id;
		const char *description;
		const char *keys[3];
	};
	const Binding bindings[] = {
		{ kInputActionMoveUp, kStandardActionMoveUp, _s("Move up"), { "UP", "KP8", "JOY_UP" } },
		{ kInputActionMoveDown, kStandardActionMoveDown, _s("Move down"), { "DOWN", "KP2", "JOY_DOWN" } },
		{ kInputActionMoveLeft, kStandardActionMoveLeft, _s("Move left"), { "LEFT", "KP4", "JOY_LEFT" } },
		{ kInputActionMoveRight, kStandardActionMoveRight, _s("Move right"), { "RIGHT", "KP6", "JOY_RIGHT" } },
		{ kInputActionMoveUpRight, "MOVE_UP_RIGHT", _s("Move up-right"), { "PAGEUP", "KP9" } },
		{ kInputActionMoveDownRight, "MOVE_DOWN_RIGHT", _s("Move down-right"), { "PAGEDOWN", "KP3" } },
		{ kInputActionMoveDownLeft, "MOVE_DOWN_LEFT", _s("Move down-left"), { "END", "KP1" } },
		{ kInputActionMoveUpLeft, "MOVE_UP_LEFT", _s("Move up-left"), { "HOME", "KP7" } },
		{ kInputActionClearCommand, "CLEAR_COMMAND", _s("Clear command / dismiss"), { "ESCAPE", "JOY_B" } },
		{ kInputActionSubmitCommand, kStandardActionInteract, _s("Submit command / select"), { "RETURN", "KP_ENTER", "JOY_A" } },
		{ kInputActionEraseCharacter, "ERASE_CHARACTER", _s("Erase last character"), { "BACKSPACE", "JOY_X" } },
		{ kInputActionHelp, "HELP", _s("Show help"), { "F1" } },
		{ kInputActionInventory, "INVENTORY", _s("Show inventory"), { "F2", "JOY_Y" } },
		{ kInputActionRecallCommand, "RECALL_COMMAND", _s("Recall last command"), { "F3" } },
		{ kInputActionPause, kStandardActionPause, _s("Pause"), { "F4" } },
		{ kInputActionSaveGame, kStandardActionSave, _s("Save game"), { "F5" } },
		{ kInputActionRestoreGame, kStandardActionLoad, _s("Restore game"), { "F6" } },
		{ kInputActionDefineKeys, "DEFINE_KEYS", _s("Define command keys"), { "F7" } },
		{ kInputActionRestartGame, "RESTART_GAME", _s("Restart game"), { "F11" } },
		{ kInputActionQuitGame, "QUIT_GAME", _s("Quit game"), { "F12" } },
		{ kInputActionLookWatch, "LOOK_WATCH", _s("Look at watch"), { "F8" } },
		{ kInputActionWearHelmet, "WEAR_HELMET", _s("Wear helmet"), { "F9", "JOY_LEFT_SHOULDER" } },
		{ kInputActionRemoveHelmet, "REMOVE_HELMET", _s("Remove helmet"), { "F10", "JOY_RIGHT_SHOULDER" } },
		{ kInputActionMacroAltA, "MACRO_ALT_A", _s("Run Alt+A macro"), { "A+a" } },
		{ kInputActionMacroAltB, "MACRO_ALT_B", _s("Run Alt+B macro"), { "A+b" } },
		{ kInputActionMacroAltC, "MACRO_ALT_C", _s("Run Alt+C macro"), { "A+c" } },
		{ kInputActionMacroAltD, "MACRO_ALT_D", _s("Run Alt+D macro"), { "A+d" } },
		{ kInputActionMacroAltE, "MACRO_ALT_E", _s("Run Alt+E macro"), { "A+e" } },
		{ kInputActionMacroAltF, "MACRO_ALT_F", _s("Run Alt+F macro"), { "A+f" } },
		{ kInputActionMacroAltG, "MACRO_ALT_G", _s("Run Alt+G macro"), { "A+g" } },
		{ kInputActionMacroAltH, "MACRO_ALT_H", _s("Run Alt+H macro"), { "A+h" } },
		{ kInputActionMacroAltI, "MACRO_ALT_I", _s("Run Alt+I macro"), { "A+i" } },
		{ kInputActionMacroAltJ, "MACRO_ALT_J", _s("Run Alt+J macro"), { "A+j" } },
	};

	Keymap *keymap = new Keymap(Keymap::kKeymapTypeGame, "earthrise", _("Game keymappings"));
	for (uint i = 0; i < ARRAYSIZE(bindings); ++i) {
		const Binding &binding = bindings[i];
		Action *action = new Action(binding.id, _(binding.description));
		action->setCustomEngineActionEvent(binding.action);
		if (binding.action == kInputActionEraseCharacter)
			action->allowKbdRepeats();
		for (uint j = 0; j < ARRAYSIZE(binding.keys) && binding.keys[j]; ++j)
			action->addDefaultInputMapping(binding.keys[j]);
		keymap->addAction(action);
	}

	return Keymap::arrayOf(keymap);
}

#if PLUGIN_ENABLED_DYNAMIC(EARTHRISE)
REGISTER_PLUGIN_DYNAMIC(EARTHRISE, PLUGIN_TYPE_ENGINE, EarthriseMetaEngine);
#else
REGISTER_PLUGIN_STATIC(EARTHRISE, PLUGIN_TYPE_ENGINE, EarthriseMetaEngine);
#endif
