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
#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/gui_options.h"
#include "common/platform.h"
#include "common/ptr.h"
#include "common/rendermode.h"
#include "common/system.h"
#include "common/translation.h"
#include "graphics/thumbnail.h"
#include "vnm/clubdead/clubdead.h"
#include "vnm/detection.h"
#include "vnm/dracula/dracula.h"
#include "vnm/saves.h"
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
	bool hasFeature(MetaEngineFeature feature) const override;
	int getMaximumSaveSlot() const override;
	Common::String getSavegameFile(int slot, const char *target = nullptr) const override;
	SaveStateList listSaves(const char *target) const override;
	SaveStateDescriptor querySaveMetaInfos(const char *target, int slot) const override;
	bool removeSaveState(const char *target, int slot) const override;
	void registerDefaultSettings(const Common::String &target) const override;
	GUI::OptionsContainerWidget *buildEngineOptionsWidget(GUI::GuiObject *boss, const Common::String &name,
			const Common::String &target) const override;
	Common::KeymapArray initKeymaps(const char *target) const override;

	Common::Error createInstance(OSystem *system, Engine **engine, const ADGameDescription *description) const override;

private:
	SaveStateDescriptor readSaveInfo(const char *target, int slot, bool thumbnail) const;
};

static VNM::OrpheoEdition orpheoEdition(Common::Platform platform, const Common::String &extra) {
	if (platform == Common::kPlatformMacintosh)
		return VNM::kOrpheoMac;
	return extra == "1.1" ? VNM::kOrpheoDOS11 : VNM::kOrpheoDOS10;
}

static const VNM::SaveFormat *targetSaveFormat(const Common::String &target) {
	const Common::String game = ConfMan.get("gameid", target);
	if (game == "clubdead")
		return &VNM::clubDeadSaveFormat(Common::parsePlatform(ConfMan.get("platform", target)) == Common::kPlatformMacintosh);
	if (game == "indian")
		return &VNM::kIndianSaveFormat;
	if (game == "orpheo")
		return &VNM::kOrpheoSaveFormat;
	return nullptr;
}

bool VNMMetaEngine::hasFeature(MetaEngineFeature feature) const {
	return feature == kSupportsListSaves || feature == kSupportsDeleteSave ||
			feature == kSavesSupportMetaInfo || feature == kSavesSupportThumbnail || feature == kSimpleSavesNames;
}

int VNMMetaEngine::getMaximumSaveSlot() const {
	const VNM::SaveFormat *format = targetSaveFormat(ConfMan.getActiveDomainName());
	return format ? VNM::kLastNamedSlot : 0;
}

Common::String VNMMetaEngine::getSavegameFile(int slot, const char *target) const {
	if (slot == 0)
		return VNM::slotFilename(target ? target : getName(), 0, true);
	return MetaEngine::getSavegameFile(slot, target);
}

SaveStateDescriptor VNMMetaEngine::querySaveMetaInfos(const char *target, int slot) const {
	return readSaveInfo(target, slot, true);
}

SaveStateDescriptor VNMMetaEngine::readSaveInfo(const char *target, int slot, bool thumbnail) const {
	const VNM::SaveFormat *format = targetSaveFormat(target);
	if (!format || slot < 0 || slot > VNM::kLastNamedSlot)
		return SaveStateDescriptor();
	VNM::OrpheoEdition edition = VNM::kOrpheoDOS10;
	if (format->hasEdition) {
		const Common::Platform platform = Common::parsePlatform(ConfMan.get("platform", target));
		if (platform != Common::kPlatformDOS && platform != Common::kPlatformMacintosh)
			return SaveStateDescriptor();
		edition = orpheoEdition(platform, ConfMan.get("extra", target));
	}
	Common::String name;
	Common::ScopedPtr<Common::InSaveFile> in(VNM::openGameSlot(getSavegameFile(slot, target), *format, slot, 0, name, edition));
	if (!in)
		return SaveStateDescriptor();
	SaveStateDescriptor desc(this, slot, name);
	if (thumbnail) {
		Graphics::Surface *image = nullptr;
		if (!Graphics::loadThumbnail(*in, image))
			return SaveStateDescriptor();
		desc.setThumbnail(image);
	}
	desc.setAutosave(slot == 0);
	return desc;
}

SaveStateList VNMMetaEngine::listSaves(const char *target) const {
	SaveStateList result;
	if (!targetSaveFormat(target))
		return result;

	const Common::StringArray files = g_system->getSavefileManager()->listSavefiles(getSavegameFilePattern(target));
	for (uint i = 0; i < files.size(); ++i) {
		const int slot = atoi(files[i].c_str() + files[i].size() - 3);
		if (slot == 0 || slot > VNM::kLastNamedSlot)
			continue; // Indian's agreement uses .000.
		const SaveStateDescriptor desc = readSaveInfo(target, slot, false);
		if (desc.isValid())
			result.push_back(desc);
	}
	const SaveStateDescriptor autosave = readSaveInfo(target, 0, false);
	if (autosave.isValid())
		result.push_back(autosave);
	Common::sort(result.begin(), result.end(), SaveStateDescriptorSlotComparator());
	return result;
}

bool VNMMetaEngine::removeSaveState(const char *target, int slot) const {
	if (slot <= 0 || !readSaveInfo(target, slot, false).isValid())
		return false;
	return g_system->getSavefileManager()->removeSavefile(getSavegameFile(slot, target));
}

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
	if (!strcmp(description->gameId, "clubdead")) {
		*engine = new VNM::ClubDead::ClubDeadEngine(system, description->platform == Common::kPlatformMacintosh);
	} else if (!strcmp(description->gameId, "dracula")) {
		VNM::DisplayMode mode = VNM::kSVGA;
		if (description->platform == Common::kPlatformMacintosh)
			mode = VNM::kMac;
		else if (Common::parseRenderMode(ConfMan.get("render_mode")) == Common::kRenderVGA)
			mode = VNM::kVGA;
		*engine = new VNM::Dracula::DraculaEngine(system, mode);
	} else if (!strcmp(description->gameId, "wiener")) {
		*engine = new VNM::VNMEngine(system, VNM::kGameWiener, alphaDissolves);
	} else if (!strcmp(description->gameId, "indian")) {
		*engine = new VNM::VNMEngine(system, VNM::kGameIndian, alphaDissolves);
	} else if (!strcmp(description->gameId, "orpheo")) {
		*engine = new VNM::VNMEngine(system, VNM::kGameOrpheo, alphaDissolves,
				orpheoEdition(description->platform, description->extra));
	} else {
		return Common::kUnsupportedGameidError;
	}
	return Common::kNoError;
}

#if PLUGIN_ENABLED_DYNAMIC(VNM)
REGISTER_PLUGIN_DYNAMIC(VNM, PLUGIN_TYPE_ENGINE, VNMMetaEngine);
#else
REGISTER_PLUGIN_STATIC(VNM, PLUGIN_TYPE_ENGINE, VNMMetaEngine);
#endif
