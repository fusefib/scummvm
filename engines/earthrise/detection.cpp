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

static const PlainGameDescriptor earthriseGames[] = {
	{"earthrise", "Earthrise"},
	{nullptr, nullptr}
};

namespace Earthrise {

static const ADGameDescription gameDescriptions[] = {
	{
		"earthrise",
		"",
		AD_ENTRY2s("SOLUS.EXE", "b63a89614fc842e1070b4f707d24f3a5", 149064,
				"VOLUME0.RMI", "9fbddb31d4b623f5b2a73fa2e386848e", 165),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO4(GUIO_MIDIPCSPK, GUIO_MIDIPCJR, GUIO_RENDEREGA, GUIO_RENDERCGA)
	},

	AD_TABLE_END_MARKER
};

} // End of namespace Earthrise

class EarthriseMetaEngineDetection : public AdvancedMetaEngineDetection<ADGameDescription> {
public:
	EarthriseMetaEngineDetection()
		: AdvancedMetaEngineDetection(Earthrise::gameDescriptions, earthriseGames) {
		_md5Bytes = 5000;
	}

	const char *getName() const override {
		return "earthrise";
	}

	const char *getEngineName() const override {
		return "Earthrise";
	}

	const char *getOriginalCopyright() const override {
		return "Earthrise (C) 1989/1990 Interstel / Matt Gruson";
	}
};

REGISTER_PLUGIN_STATIC(EARTHRISE_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, EarthriseMetaEngineDetection);
