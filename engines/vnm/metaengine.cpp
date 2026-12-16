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
#include "common/config-manager.h"
#include "common/gui_options.h"
#include "common/translation.h"
#include "vnm/detection.h"
#include "vnm/vnm.h"
#include "vnm/wiener/options.h"

static const ExtraGuiOption kAlphaDissolvesOption = {
	_s("Alpha-blended dissolves"),
	_s("Crossfade screen images in place of stepped dissolves"),
	"vnm_improved_transitions",
	true,
	0,
	0
};

static const ADExtraGuiOptionsMap optionsList[] = {
	{
		GAMEOPTION_ORIGINAL_MAC_MENUS,
		{
			_s("Use original Macintosh menus"),
			_s("Show the Macintosh menu bar and enable its Command shortcuts"),
			"original_mac_menus",
			false,
			0,
			0
		}
	},
	{GAMEOPTION_ALPHA_DISSOLVES, kAlphaDissolvesOption},
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

class VNMMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
public:
	const char *getName() const override { return "vnm"; }
	const ADExtraGuiOptionsMap *getAdvancedExtraGuiOptions() const override { return optionsList; }
	bool hasFeature(MetaEngineFeature) const override { return false; }
	int getAutosaveSlot() const override { return -1; }
	void registerDefaultSettings(const Common::String &target) const override;
	GUI::OptionsContainerWidget *buildEngineOptionsWidget(GUI::GuiObject *boss, const Common::String &name,
			const Common::String &target) const override;
	Common::KeymapArray initKeymaps(const char *target) const override;

	Common::Error createInstance(OSystem *system, Engine **engine, const ADGameDescription *description) const override;
};

void VNMMetaEngine::registerDefaultSettings(const Common::String &target) const {
	MetaEngine::registerDefaultSettings(target);
	if (ConfMan.get("gameid", target) == "wiener")
		VNM::Wiener::registerDefaultSettings();
}

GUI::OptionsContainerWidget *VNMMetaEngine::buildEngineOptionsWidget(GUI::GuiObject *boss,
		const Common::String &name, const Common::String &target) const {
	if (ConfMan.get("gameid", target) == "wiener") {
		const bool hasAlphaOption = Common::checkGameGUIOption(GAMEOPTION_ALPHA_DISSOLVES, ConfMan.get("guioptions", target));
		return VNM::Wiener::buildEngineOptionsWidget(boss, name, target,
				hasAlphaOption ? &kAlphaDissolvesOption : nullptr);
	}
	return MetaEngine::buildEngineOptionsWidget(boss, name, target);
}

Common::KeymapArray VNMMetaEngine::initKeymaps(const char *target) const {
	if (ConfMan.get("gameid", target) == "wiener")
		return VNM::Wiener::initKeymaps(target);
	return MetaEngine::initKeymaps(target);
}

Common::Error VNMMetaEngine::createInstance(OSystem *system, Engine **engine, const ADGameDescription *description) const {
	const bool alphaDissolves = Common::String(description->guiOptions).contains(GAMEOPTION_ALPHA_DISSOLVES) &&
			ConfMan.getBool(kAlphaDissolvesOption.configOption);
	if (!strcmp(description->gameId, "wiener"))
		*engine = new VNM::VNMEngine(system, VNM::kGameWiener, alphaDissolves);
	else if (!strcmp(description->gameId, "indian"))
		*engine = new VNM::VNMEngine(system, VNM::kGameIndian, alphaDissolves);
	else if (!strcmp(description->gameId, "orpheo"))
		*engine = new VNM::VNMEngine(system, VNM::kGameOrpheo, alphaDissolves, description->platform);
	else
		return Common::kUnsupportedGameidError;
	return Common::kNoError;
}

#if PLUGIN_ENABLED_DYNAMIC(VNM)
REGISTER_PLUGIN_DYNAMIC(VNM, PLUGIN_TYPE_ENGINE, VNMMetaEngine);
#else
REGISTER_PLUGIN_STATIC(VNM, PLUGIN_TYPE_ENGINE, VNMMetaEngine);
#endif
