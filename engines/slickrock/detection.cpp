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
#include "common/gui_options.h"
#include "engines/advancedDetector.h"

namespace SlickRock {

static const PlainGameDescriptor games[] = {
	{"hyperman", "The Adventures of Hyperman"},
	{"congo", "Congo: The Movie - Descent into Zinj"},
	{nullptr, nullptr},
};

static const ADGameDescription descriptions[] = {
	{
		"hyperman",
		nullptr,
		AD_ENTRY1s("HM0509A.SRF", "3a7e8f83d965fd58092c120bdf94e5b1", 71224404),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GUIO_GAMEOPTIONS1),
	},
	{
		"congo",
		nullptr,
		AD_ENTRY1s("CONGO.SRF", "a0f4c5e2c18a625bb395fe8d1bb49e6c", 130096663),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO1(GUIO_GAMEOPTIONS2),
	},
	{
		"congo",
		nullptr,
		AD_ENTRY1s("CONGO.SRF", "cb57defd9efc339a95a720e5401042e8", 130037989),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO1(GUIO_GAMEOPTIONS2),
	},
	{
		"congo",
		nullptr,
		AD_ENTRY2s("OpeningReses", "f77c87349c5ac06ccc44feb5029b6001", 5543114,
				   "JungleReses", "ccad673fa6402fd272cd06dd2ec679fa", 8769804),
		Common::EN_ANY,
		Common::kPlatformMacintosh,
		ADGF_MACRESFORK | ADGF_UNSTABLE,
		GUIO1(GUIO_GAMEOPTIONS2),
	},
	AD_TABLE_END_MARKER,
};

} // End of namespace SlickRock

class SlickRockMetaEngineDetection : public AdvancedMetaEngineDetection<ADGameDescription> {
public:
	SlickRockMetaEngineDetection() : AdvancedMetaEngineDetection(SlickRock::descriptions, SlickRock::games) {
		_md5Bytes = 5000;
		_guiOptions = GUIO1(GUIO_NOLAUNCHLOAD);
	}

	const char *getName() const override { return "slickrock"; }
	const char *getEngineName() const override { return "SlickRock"; }
	const char *getOriginalCopyright() const override { return "SlickRock (C) 1995 Sapien Technologies"; }
};

REGISTER_PLUGIN_STATIC(SLICKROCK_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, SlickRockMetaEngineDetection);
