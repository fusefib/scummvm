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

static const PlainGameDescriptor stosGames[] = {
	{"grandad1", "Grandad - Quest for the Holey Vest"},
	{"grandad2", "Grandad 2 - In Search of Sandwiches"},
	{"persee", "Persée et Andromède"},
	{nullptr, nullptr}
};

static const ADGameDescription gameDescriptions[] = {
	{
		"persee", nullptr,
		AD_ENTRY4s(
			"PERSEE.PRO", "758fcef6b4984211b0bba6e5c31fc755", 121202,
			"PRES.BAS", "fec13325e8da577d97eee2394dfa4195", 94758,
			"PE.PAC", "e89808419e1a84df7d20318334b1f5fc", 7228,
			"F.PRO", "080aae472c4da90acb29ff76068645e8", 2752
		),
		Common::FR_FRA, Common::kPlatformAtariST, ADGF_UNSTABLE,
		GUIO1(GUIO_NOSPEECH)
	},
	{
		"grandad1", nullptr,
		AD_ENTRY2s(
			"GRANDAD.PRG", "5457aa9a537dc448d9568c1ec02fe670", 219839,
			"TITLE.MBK", "fe5331790eda4f9e45f52bae1e6e2079", 12818
		),
		Common::EN_ANY, Common::kPlatformAtariST, ADGF_UNSTABLE,
		GUIO2(GUIO_NOSPEECH, GUIO_GAMEOPTIONS2)
	},
	{
		"grandad1", nullptr,
		AD_ENTRY2s(
			"GRANDAD.PRG", "0cf3d8ebb8b8c223c57eb33d5485a588", 121942,
			"TITLE.MBK", "fe5331790eda4f9e45f52bae1e6e2079", 12818
		),
		Common::EN_ANY, Common::kPlatformAtariST, ADGF_UNSTABLE,
		GUIO2(GUIO_NOSPEECH, GUIO_GAMEOPTIONS2)
	},
	{
		"grandad2", nullptr,
		AD_ENTRY2s(
			"GRANDAD2.PRG", "a49bb63e1553eb7e248df323afe774c3", 197093,
			"TITLE.MBK", "bbd1393ab4a42d630e1cc38c03830bf8", 14098
		),
		Common::EN_ANY, Common::kPlatformAtariST, ADGF_UNSTABLE,
		GUIO2(GUIO_NOSPEECH, GUIO_GAMEOPTIONS2)
	},
	{
		"grandad2", nullptr,
		AD_ENTRY2s(
			"GRANDAD2.PRG", "3f74d27d22ce466685b7d2f198573572", 202059,
			"TITLE.MBK", "bbd1393ab4a42d630e1cc38c03830bf8", 14098
		),
		Common::EN_ANY, Common::kPlatformAtariST, ADGF_UNSTABLE,
		GUIO2(GUIO_NOSPEECH, GUIO_GAMEOPTIONS2)
	},
	AD_TABLE_END_MARKER
};

static const char *const directoryGlobs[] = { "AUTO", "STOS", nullptr };

class StosMetaEngineDetection : public AdvancedMetaEngineDetection<ADGameDescription> {
public:
	StosMetaEngineDetection() : AdvancedMetaEngineDetection(gameDescriptions, stosGames) {
		_flags |= kADFlagMatchFullPaths;
		_directoryGlobs = directoryGlobs;
		_maxScanDepth = 2;
	}

	ADDetectedGames detectGame(const Common::FSNode &parent, const FileMap &allFiles, Common::Language language,
			Common::Platform platform, const Common::String &extra, uint32 skipADFlags, bool skipIncomplete) override {
		if (!allFiles.contains("TITLE.MBK") && !allFiles.contains("PERSEE.PRO"))
			return ADDetectedGames();

		// The detector also indexes basenames. Restore root priority when both copies exist.
		FileMap files;
		const char *const programs[] = {"AUTO/GRANDAD.PRG", "AUTO/GRANDAD2.PRG", "STOS/PRES.BAS"};
		for (uint i = 0; i < ARRAYSIZE(programs); ++i) {
			const Common::Path path(programs[i]);
			if (allFiles.contains(path))
				files[path.getLastComponent()] = allFiles[path];
		}
		Common::FSList root;
		parent.getChildren(root, Common::FSNode::kListFilesOnly);
		composeFileHashMap(files, root, 1);
		return AdvancedMetaEngineDetection::detectGame(parent, files, language, platform, extra, skipADFlags, skipIncomplete);
	}

	const char *getName() const override { return "stos"; }
	const char *getEngineName() const override { return "STOS BASIC games"; }
	const char *getOriginalCopyright() const override {
		return "Various STOS BASIC game authors";
	}
};

REGISTER_PLUGIN_STATIC(STOS_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, StosMetaEngineDetection);
