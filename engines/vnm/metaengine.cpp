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
#include "vnm/wiener/options.h"
#include "vnm/wiener/wiener.h"

class VNMMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
public:
	const char *getName() const override { return "vnm"; }
	bool hasFeature(MetaEngineFeature) const override { return false; }
	int getAutosaveSlot() const override { return -1; }
	Common::KeymapArray initKeymaps(const char *target) const override;

	Common::Error createInstance(OSystem *system, Engine **engine, const ADGameDescription *description) const override;
};

Common::KeymapArray VNMMetaEngine::initKeymaps(const char *) const {
	return VNM::Wiener::initKeymaps();
}

Common::Error VNMMetaEngine::createInstance(OSystem *system, Engine **engine, const ADGameDescription *) const {
	*engine = new VNM::Wiener::WienerEngine(system);
	return Common::kNoError;
}

#if PLUGIN_ENABLED_DYNAMIC(VNM)
REGISTER_PLUGIN_DYNAMIC(VNM, PLUGIN_TYPE_ENGINE, VNMMetaEngine);
#else
REGISTER_PLUGIN_STATIC(VNM, PLUGIN_TYPE_ENGINE, VNMMetaEngine);
#endif
