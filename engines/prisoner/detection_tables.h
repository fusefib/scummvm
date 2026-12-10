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

namespace Prisoner {

const PlainGameDescriptor prisonerGames[] = {
	{"prisoner", "Prisoner of Ice"},
	{nullptr, nullptr}
};

// Every entry is detected by its language file (?_KLANG.BIN), the engine takes the language
// letter from it.
const ADGameDescription gameDescriptions[] = {
	// Prisoner GOG version
	{
		"prisoner",
		0,
		AD_ENTRY1s("a_klang.bin", "f20001d885aee4e6320052a4368bf8cf", 561),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_TESTING,
		GUIO4(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM, GUIO_MIDIADLIB)
	},

	// Prisoner English version
	{
		"prisoner",
		0,
		AD_ENTRY1s("e_klang.bin", "898cc3ba5b382cf9eed2918bea56ac64", 561),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_TESTING,
		GUIO4(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM, GUIO_MIDIADLIB)
	},

	// Prisoner Multilingual Version - English
	{
		"prisoner",
		0,
		AD_ENTRY1s("e_klang.bin", "c8e85c96425a2c5bd535410ef39fd9fe", 561),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_TESTING,
		GUIO4(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM, GUIO_MIDIADLIB)
	},

	// Prisoner Multilingual Version - German
	{
		"prisoner",
		0,
		AD_ENTRY1s("d_klang.bin", "2c5e71abf3c7908f80db62fe850a459b", 561),
		Common::DE_DEU,
		Common::kPlatformDOS,
		ADGF_TESTING,
		GUIO4(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM, GUIO_MIDIADLIB)
	},

	// Prisoner Multilingual Version - French
	{
		"prisoner",
		0,
		AD_ENTRY1s("f_klang.bin", "08866dc389a00b2c3c611b782c68220c", 561),
		Common::FR_FRA,
		Common::kPlatformDOS,
		ADGF_TESTING,
		GUIO4(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM, GUIO_MIDIADLIB)
	},

	// Prisoner Multilingual Version - Dutch
	{
		"prisoner",
		0,
		AD_ENTRY1s("n_klang.bin", "dd8bcbe13bbf2cc2f5039dd4254b74b7", 561),
		Common::NL_NLD,
		Common::kPlatformDOS,
		ADGF_TESTING,
		GUIO4(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM, GUIO_MIDIADLIB)
	},

	// Prisoner Multilingual Version - Swedish
	{
		"prisoner",
		0,
		AD_ENTRY1s("w_klang.bin", "68ee7ecba3965975bb857d41026be4b7", 561),
		Common::SV_SWE,
		Common::kPlatformDOS,
		ADGF_TESTING,
		GUIO4(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM, GUIO_MIDIADLIB)
	},

	// Prisoner Macintosh CD - English
	{
		"prisoner",
		"Macintosh CD",
		AD_ENTRY2s("a_klang.bin", "a92e64ec54f2b8cec86b590d6a2a3c5d", 561,
			"ksvga.kro", "a28f988a822ecca247a59c46dcc99b73", 45719799),
		Common::EN_ANY,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO3(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM)
	},

	// Prisoner Macintosh CD - Spanish
	{
		"prisoner",
		"Macintosh CD",
		AD_ENTRY2s("s_klang.bin", "131ff3ab68f90457a636a24f28c8cd94", 561,
			"ksvga.kro", "a28f988a822ecca247a59c46dcc99b73", 45719799),
		Common::ES_ESP,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO3(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM)
	},

	// Prisoner Macintosh European CD - English
	{
		"prisoner",
		"Macintosh CD",
		AD_ENTRY2s("e_klang.bin", "5391109a7bca5bda1fde27b866c6401b", 561,
			"ksvga.kro", "a28f988a822ecca247a59c46dcc99b73", 45719760),
		Common::EN_ANY,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO3(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM)
	},

	// Prisoner Macintosh European CD - French
	{
		"prisoner",
		"Macintosh CD",
		AD_ENTRY2s("f_klang.bin", "f4cbef62eef6b31897a48101d56bf65d", 561,
			"ksvga.kro", "a28f988a822ecca247a59c46dcc99b73", 45719760),
		Common::FR_FRA,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO3(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM)
	},

	// Prisoner Macintosh European CD - German
	{
		"prisoner",
		"Macintosh CD",
		AD_ENTRY2s("d_klang.bin", "63256eddb748122e6f9c8a3fc319a3f1", 561,
			"ksvga.kro", "a28f988a822ecca247a59c46dcc99b73", 45719760),
		Common::DE_DEU,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO3(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM)
	},

	// Prisoner Macintosh European CD - Italian
	{
		"prisoner",
		"Macintosh CD",
		AD_ENTRY2s("i_klang.bin", "08e3494ed57db92c964ae73b07171522", 561,
			"ksvga.kro", "a28f988a822ecca247a59c46dcc99b73", 45719760),
		Common::IT_ITA,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO3(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM)
	},

	// Prisoner Macintosh European CD - Spanish
	{
		"prisoner",
		"Macintosh CD",
		AD_ENTRY2s("s_klang.bin", "131ff3ab68f90457a636a24f28c8cd94", 561,
			"ksvga.kro", "a28f988a822ecca247a59c46dcc99b73", 45719760),
		Common::ES_ESP,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO3(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM)
	},

	// Prisoner Macintosh European CD - Dutch
	{
		"prisoner",
		"Macintosh CD",
		AD_ENTRY2s("n_klang.bin", "368bc4626d59de7146e28bea20964f6f", 561,
			"ksvga.kro", "a28f988a822ecca247a59c46dcc99b73", 45719760),
		Common::NL_NLD,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO3(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM)
	},

	// Prisoner Macintosh European CD - Brazilian Portuguese
	{
		"prisoner",
		"Macintosh CD",
		AD_ENTRY2s("b_klang.bin", "15338fa77b221e62df0f78bc9c8156f7", 561,
			"ksvga.kro", "a28f988a822ecca247a59c46dcc99b73", 45719760),
		Common::PT_BRA,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO3(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM)
	},

	// Prisoner Macintosh Swedish CD - English
	{
		"prisoner",
		"Macintosh CD",
		AD_ENTRY2s("e_klang.bin", "687859f79c45e4b08b5fa890b1fb28c7", 561,
			"ksvga.kro", "a28f988a822ecca247a59c46dcc99b73", 45719789),
		Common::EN_ANY,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO3(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM)
	},

	// Prisoner Macintosh Swedish CD - Swedish
	{
		"prisoner",
		"Macintosh CD",
		AD_ENTRY2s("w_klang.bin", "bc783d40c556669dfd5c5b6a28539da6", 561,
			"ksvga.kro", "a28f988a822ecca247a59c46dcc99b73", 45719789),
		Common::SV_SWE,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO3(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_MIDI_MUSIC, GUIO_MIDIGM)
	},

	AD_TABLE_END_MARKER
};

} // End of namespace Prisoner
