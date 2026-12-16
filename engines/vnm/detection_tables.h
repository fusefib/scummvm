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

#ifndef VNM_DETECTION_TABLES_H
#define VNM_DETECTION_TABLES_H

#include "vnm/detection.h"

namespace VNM {

static const PlainGameDescriptor vnmGames[] = {
	{"clubdead", "Club Dead"},
	{"dracula", "Dracula Unleashed"},
	{"indian", "The Indian in the Cupboard"},
	{"orpheo", "Are You Afraid of the Dark? The Tale of Orpheo's Curse"},
	{"wiener", "Beavis and Butt-Head: Wiener Takes All"},
	{nullptr, nullptr}
};

static const ADGameDescription gameDescriptions[] = {
	{
		"clubdead",
		nullptr,
		AD_ENTRY2s("RESOURCE.DTA", "372db00fcd54dc4c1db1f40a995129a7", 32866,
			"_DEFAULT.SAV", "8bf791513196ebe2d43110af455ea555", 48225),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GUIO_NOLAUNCHLOAD)
	},
	{
		"clubdead",
		nullptr,
		AD_ENTRY2s("RESOURCE.DTA", "4872340071f337b28e4d2952b397ace2", 31702,
			"_DEFAULT.SAV", "73e81b0f0d0bdf14ca8bb227bf88f0cf", 49561),
		Common::EN_ANY,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GUIO_NOLAUNCHLOAD)
	},
	{
		"dracula",
		"1.0",
		AD_ENTRY2s("RESOURCE.DTA", "054a93e1b3cfb00d194b20cd5650e92f", 24082,
			"SCENES.DTA", "ebc296321c5b65ab4eb4f9ff3bf48e07", 3001),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO3(GUIO_NOMIDI, GUIO_NOLAUNCHLOAD, GUIO_RENDERVGA)
	},
	// Both 2.0 catalogues can be present on the same disc.
	{
		"dracula",
		"2.0",
		AD_ENTRY2s("RESOURCE.DTA", "c4fa5054f11c2f8d9f3e2499e823854a", 24084,
			"SCENES.DTA", "56194edfa0175d7d19a1a76beee44110", 4477),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO3(GUIO_NOMIDI, GUIO_NOLAUNCHLOAD, GUIO_RENDERVGA)
	},
	{
		"dracula",
		"2.0",
		AD_ENTRY2s("RESOURCE.MAC", "3763ee31bc70752a9a85c6cb5c7698d1", 24084,
			"SCENES.MAC", "dc80ab12bba14d81a4c3cce4890a7c67", 4313),
		Common::EN_ANY,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GUIO_NOLAUNCHLOAD)
	},
	{
		"indian",
		nullptr,
		AD_ENTRY2s("INDIAN.DTA", "19aee28b1effc8cde567d8569b06d9d0", 546901738,
			"INDIAN.GNC", "f8ca58aa1d3efe4069e021ad1fa4f0f5", 588638),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOLAUNCHLOAD, GAMEOPTION_ALPHA_DISSOLVES)
	},
	{
		"orpheo",
		"1.0",
		AD_ENTRY1s("AFRAID.DTA", "ff54d4a4f31cc6814b216d9405d97f77", 328362419),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOLAUNCHLOAD, GAMEOPTION_ALPHA_DISSOLVES)
	},
	{
		"orpheo",
		"1.1",
		AD_ENTRY1s("AFRAID.DTA", "8ef8292bfbb88240e7384681b3e7bd18", 329087397),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOLAUNCHLOAD, GAMEOPTION_ALPHA_DISSOLVES)
	},
	{
		"orpheo",
		nullptr,
		AD_ENTRY1s("AFRAID.DTA", "d:4fce2a74623eda27ba8f6d1909a6d9bb", 329074457),
		Common::EN_ANY,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO3(GUIO_NOLAUNCHLOAD, GAMEOPTION_ORIGINAL_MAC_MENUS, GAMEOPTION_ALPHA_DISSOLVES)
	},
	{
		"wiener",
		nullptr,
		AD_ENTRY2s("WIENER.DTA", "a4b93133354a1c6fcaefecb5b6230b40", 275589549,
			"WIENER.GNC", "34378d7f0c3d1b20a63441610f8ce355", 457804),
		Common::EN_ANY,
		Common::kPlatformUnknown, // The Windows and Macintosh releases share these files.
		ADGF_UNSTABLE,
		// Quiz sessions have no savegame for the launcher to resume.
		GUIO3(GUIO_NOMIDI, GUIO_NOLAUNCHLOAD, GAMEOPTION_ALPHA_DISSOLVES)
	},
	AD_TABLE_END_MARKER
};

} // End of namespace VNM

#endif // VNM_DETECTION_TABLES_H
