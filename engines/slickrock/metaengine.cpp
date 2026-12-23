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

#include "slickrock/slickrock.h"

#include "base/plugins.h"
#include "common/gui_options.h"
#include "common/translation.h"
#include "engines/advancedDetector.h"
#include "slickrock/congo/mac/game.h"

static const ADExtraGuiOptionsMap optionsList[] = {
	{GUIO_GAMEOPTIONS1, {_s("Walking"), _s("Show Hyperman and Emma walking between locations"), "slickrock_walking", true, 0, 0}},
	{GUIO_GAMEOPTIONS2, {_s("Play transitions"), _s("Show movies between locations"), "slickrock_transitions", true, 0, 0}},
	AD_EXTRA_GUI_OPTIONS_TERMINATOR,
};

class SlickRockMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
public:
	const char *getName() const override { return "slickrock"; }
	bool hasFeature(MetaEngineFeature feature) const override {
		return feature != kSupportsLoadingDuringStartup && MetaEngine::hasFeature(feature);
	}
	const ADExtraGuiOptionsMap *getAdvancedExtraGuiOptions() const override { return optionsList; }

	Common::Error createInstance(OSystem *syst, Engine **engine, const ADGameDescription *desc) const override {
		if (desc->platform == Common::kPlatformMacintosh)
			*engine = new SlickRock::CongoMac::Game(syst);
		else
			*engine = new SlickRock::SlickRockEngine(syst, !strcmp(desc->gameId, "congo"));
		return Common::kNoError;
	}
};

#if PLUGIN_ENABLED_DYNAMIC(SLICKROCK)
REGISTER_PLUGIN_DYNAMIC(SLICKROCK, PLUGIN_TYPE_ENGINE, SlickRockMetaEngine);
#else
REGISTER_PLUGIN_STATIC(SLICKROCK, PLUGIN_TYPE_ENGINE, SlickRockMetaEngine);
#endif
