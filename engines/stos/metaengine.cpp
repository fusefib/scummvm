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
#include "engines/advancedDetector.h"
#include "engines/metaengine.h"

#include "stos/stos.h"
#include "stos/persee/input.h"

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "common/translation.h"

class StosMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
public:
	const char *getName() const override { return "stos"; }

	Common::KeymapArray initKeymaps(const char *target) const override {
		// Space and period belong to the command editor.
		Common::Keymap *map = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "persee", _("Persée et Andromède"));
		map->setPartialMatchAllowed(false);
		Common::Action *action = new Common::Action("LEFTCLICK", _("Left click"));
		action->setLeftClickEvent();
		action->addDefaultInputMapping("MOUSE_LEFT");
		action->addDefaultInputMapping("JOY_A");
		map->addAction(action);
		action = new Common::Action("RIGHTCLICK", _("Right click"));
		action->setRightClickEvent();
		action->addDefaultInputMapping("MOUSE_RIGHT");
		action->addDefaultInputMapping("JOY_B");
		map->addAction(action);
		action = new Common::Action("MENU", _("Game menu"));
		action->setEvent(Common::EVENT_MAINMENU);
		action->addDefaultInputMapping("F5");
		map->addAction(action);
		struct Mapping { const char *id; const char *label; const char *key; uint code; };
		static const Mapping mappings[] = {
			{"EXITS", _s("List exits"), "F1", Stos::Persee::kActionExits},
			{"LOOK", _s("Look"), "F2", Stos::Persee::kActionLook},
			{"SCORE", _s("Score"), "F3", Stos::Persee::kActionScore},
			{"ATHENA", _s("Ask Athena"), "F4", Stos::Persee::kActionAthena},
			{"REPEAT", _s("Repeat last command"), "F8", Stos::Persee::kActionRepeat},
			{"SAVE", _s("Save game"), "F6", Stos::Persee::kActionSave},
			{"LOAD", _s("Load game"), "F7", Stos::Persee::kActionLoad},
			{"PICTURE", _s("Picture view"), "TAB", Stos::Persee::kActionPicture},
			{"MAP", _s("Map"), "F9", Stos::Persee::kActionMap}
		};
		for (uint i = 0; i < ARRAYSIZE(mappings); ++i) {
			action = new Common::Action(mappings[i].id, _(mappings[i].label));
			action->setCustomEngineActionEvent(mappings[i].code);
			action->addDefaultInputMapping(mappings[i].key);
			// Questions distinguish Help and Undo from function keys.
			map->addAction(action);
		}
		return Common::Keymap::arrayOf(map);
	}

	bool hasFeature(MetaEngineFeature f) const override {
		return checkExtendedSaves(f) || f == kSupportsLoadingDuringStartup;
	}

	Common::Error createInstance(OSystem *syst, Engine **engine,
	                             const ADGameDescription *desc) const override {
		*engine = new Stos::StosEngine(syst);
		return Common::kNoError;
	}
};

#if PLUGIN_ENABLED_DYNAMIC(STOS)
REGISTER_PLUGIN_DYNAMIC(STOS, PLUGIN_TYPE_ENGINE, StosMetaEngine);
#else
REGISTER_PLUGIN_STATIC(STOS, PLUGIN_TYPE_ENGINE, StosMetaEngine);
#endif
