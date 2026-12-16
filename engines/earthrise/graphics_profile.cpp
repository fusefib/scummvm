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

#include "earthrise/graphics_profile.h"
#include "earthrise/game_data.h"

#include "common/util.h"

namespace Earthrise {

namespace {

// OUTPUT:02CD/0301 (SAYIT), UTILITYS:00D8/05EF (menu/query),
// KEYPROCS:0FDA/1A35/173C (HELP/INVENTORY/WATCH), TOPSUBS:0FD5 and
// COMSUBS:3370 (status/bootstrap); room-specific branches are VOL1C:0496,
// VOL3A:0D7A and VOL3D:01F8/026A/03DA. Values are native color arguments.
const GraphicsColors kEgaColors = {
	4, 15, {14, 1, 11}, {14, 4, 11}, 1, 15, 14, 1, 11, 14, 14, 15, 11
};
const GraphicsColors kCgaColors = {
	2, 0, {3, 2, 0}, {0, 3, 14}, 2, 0, 0, 6, 5, 1, 2, 2, 0
};

const byte kEgaPalette[16 * 3] = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0xAA, 0x00, 0xAA, 0x00, 0x00, 0xAA, 0xAA,
	0xAA, 0x00, 0x00, 0xAA, 0x00, 0xAA, 0xAA, 0x55, 0x00, 0xAA, 0xAA, 0xAA,
	0x55, 0x55, 0x55, 0x55, 0x55, 0xFF, 0x55, 0xFF, 0x55, 0x55, 0xFF, 0xFF,
	0xFF, 0x55, 0x55, 0xFF, 0x55, 0xFF, 0xFF, 0xFF, 0x55, 0xFF, 0xFF, 0xFF
};

// GRAPHICS:0493..04E4 selects BIOS 4 without changing its palette.
// These are RGBI colors, not a composite-video or monitor simulation.
const byte kCgaColorPalette[16 * 3] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 85, 255, 255, 255, 85, 255,
	255, 255, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

} // End of anonymous namespace

bool isCga(GraphicsProfile profile) {
	return profile == kGraphicsCgaColor;
}

const GraphicsColors &graphicsColors(GraphicsProfile profile) {
	return isCga(profile) ? kCgaColors : kEgaColors;
}

uint liveGlyphOffset(GraphicsProfile profile, uint column, uint cellRow) {
	// GRAPHICS:117A uses linear EGA rows. At 0E3F/0EB2, CGA byte columns
	// cross the end of a bank row into the next same-parity scanline.
	return (cellRow * 8 + (column / 40) * (isCga(profile) ? 2 : 1)) * 320 +
			(column % 40) * 8;
}

byte canonicalLiveColor(GraphicsProfile profile, byte nativeColor) {
	// GRAPHICS:0ECC masks live glyph colors with 3. The native screen-to-
	// canonical conversion at 105D adds 5; keep that representation here.
	return isCga(profile) ? (nativeColor & 3) + 5 : nativeColor & 15;
}

byte canonicalBlack(GraphicsProfile profile) {
	return isCga(profile) ? 5 : 0;
}

const byte *graphicsPalette(GraphicsProfile profile) {
	if (profile == kGraphicsCgaColor)
		return kCgaColorPalette;
	return kEgaPalette;
}

namespace {

struct GraphicsImageMapping {
	uint16 room;
	char name[8];
	bool actionOnly;
};

// Native overlay order. Resource archives remain in the room data catalog.
// ROOM1/3 resident LOADROOM deliberately uses the unsuffixed seated image;
// their action LOADIMAGE calls select the CGA counterpart instead.
const GraphicsImageMapping kGraphicsImages[] = {
	// VOL0A:150C; resident COMSUBS:10D2..1139 has no CGA selection.
	{3, "R3INH", true},
	{3, "R3INNOH", true},
	// VOL0B:0189.
	{7, "R7FILL", false},
	// VOL0D:14A8; resident reconstruction keeps R1DOWN/H.
	{1, "R1DOWN", true},
	{1, "R1DOWNH", true},
	// VOL1A:083D..090E selects only S1..15. The pulse helper at 0581
	// reuses the same held bank, including unsuffixed S16..18.
	{12, "R12S1", false},
	{12, "R12S2", false},
	{12, "R12S3", false},
	{12, "R12S4", false},
	{12, "R12S5", false},
	{12, "R12S6", false},
	{12, "R12S7", false},
	{12, "R12S8", false},
	{12, "R12S9", false},
	{12, "R12S10", false},
	{12, "R12S11", false},
	{12, "R12S12", false},
	{12, "R12S13", false},
	{12, "R12S14", false},
	{12, "R12S15", false},
	// VOL1A:0C31 selects KM1..12.
	{12, "R12KM1", false},
	{12, "R12KM2", false},
	{12, "R12KM3", false},
	{12, "R12KM4", false},
	{12, "R12KM5", false},
	{12, "R12KM6", false},
	{12, "R12KM7", false},
	{12, "R12KM8", false},
	{12, "R12KM9", false},
	{12, "R12KM10", false},
	{12, "R12KM11", false},
	{12, "R12KM12", false},
	// TOPSUBS:12C9; the standing image R48S1 stays unsuffixed.
	{48, "R48S2", false},
	{48, "R48S3", false},
	// VOL6A:1625.
	{112, "R112O2", false}
};

} // End of anonymous namespace

Common::String graphicsImageName(GraphicsProfile profile, const Common::String &volume,
		const Common::String &name, ImageUsage usage) {
	if (isCga(profile)) {
		for (uint index = 0; index < ARRAYSIZE(kGraphicsImages); ++index) {
			const GraphicsImageMapping &mapping = kGraphicsImages[index];
			if ((!mapping.actionOnly || usage == kImageAction) &&
					name.equalsIgnoreCase(mapping.name) &&
					volume.equalsIgnoreCase(roomResourceArchive(mapping.room)))
				return Common::String(mapping.name) + 'C';
		}
	}
	return name;
}

} // End of namespace Earthrise
