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
#include "stos/grandad1/game.h"
#include "stos/grandad2/game.h"
#include "stos/persee/game.h"
#include "stos/persee/input.h"
#include "stos/persee/options.h"

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "common/config-manager.h"
#include "common/system.h"
#include "common/translation.h"

static const ADExtraGuiOptionsMap optionsList[] = {
	{GUIO_GAMEOPTIONS2, {
		_s("Show active hotspot"),
		_s("Show the interaction target at Grandad's position above the score"),
		"grandad_active_target", false, 0, 0
	}},
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

class StosMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
public:
	const char *getName() const override { return "stos"; }
	const ADExtraGuiOptionsMap *getAdvancedExtraGuiOptions() const override { return optionsList; }

	GUI::OptionsContainerWidget *buildEngineOptionsWidget(GUI::GuiObject *boss,
	                                                    const Common::String &name,
	                                                    const Common::String &target) const override {
		if (getGameId(target.c_str()) == "persee")
			return Stos::Persee::createOptions(boss, name, target);
		return MetaEngine::buildEngineOptionsWidget(boss, name, target);
	}

	Common::KeymapArray initKeymaps(const char *target) const override {
		const Common::String gameId = getGameId(target);
		if (gameId != "persee") {
			Common::KeymapArray maps = MetaEngine::initKeymaps(target);
			if (gameId == "grandad1" || gameId == "grandad2")
				maps[0]->addAction(createHotspotAction());
			return maps;
		}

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
		Stos::Persee::addShortcuts(*map);
		return Common::Keymap::arrayOf(map);
	}

	bool hasFeature(MetaEngineFeature f) const override {
		return checkExtendedSaves(f) || f == kSupportsLoadingDuringStartup;
	}

	Common::Error createInstance(OSystem *syst, Engine **engine,
	                             const ADGameDescription *desc) const override {
		const int slot = ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1;
		const bool fromSave = slot >= 0;
		const bool persee = !strcmp(desc->gameId, "persee");
		Stos::StosGame *game;
		if (persee)
			game = new Stos::Persee::PerseeGame(fromSave, syst->getMixer());
		else if (!strcmp(desc->gameId, "grandad1"))
			game = new Stos::Grandad1::Grandad1Game(fromSave, syst->getMixer());
		else if (!strcmp(desc->gameId, "grandad2"))
			game = new Stos::Grandad2::Grandad2Game(fromSave, syst->getMixer());
		else
			return Common::kUnsupportedGameidError;

		*engine = new Stos::StosEngine(syst, game, slot, persee);
		return Common::kNoError;
	}
};

#if PLUGIN_ENABLED_DYNAMIC(STOS)
REGISTER_PLUGIN_DYNAMIC(STOS, PLUGIN_TYPE_ENGINE, StosMetaEngine);
#else
REGISTER_PLUGIN_STATIC(STOS, PLUGIN_TYPE_ENGINE, StosMetaEngine);
#endif
