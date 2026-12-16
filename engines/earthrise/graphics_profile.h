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

#ifndef EARTHRISE_GRAPHICS_PROFILE_H
#define EARTHRISE_GRAPHICS_PROFILE_H

#include "common/scummsys.h"
#include "common/str.h"

namespace Earthrise {

// Native GRAPHMODE values, independent of resource archive ownership.
enum GraphicsProfile {
	kGraphicsCgaColor = 1,
	kGraphicsEga = 4
};

bool isCga(GraphicsProfile profile);

struct SayColors {
	byte foreground, background, border;
};

// Native drawing arguments, except for the explicitly canonical indicator
// pixels. Rooms choose when to draw; this table owns display-mode choices.
struct GraphicsColors {
	byte statusText, menuTitle;
	SayColors say, accentSay;
	byte helpDescription, inventoryText, watchBackground;
	byte canonicalIndicatorOn, canonicalIndicatorOff; // ROOM6 PUTPIXEL
	byte keycardBackground; // ROOM39
	byte creditsText; // ROOM101
	byte databaseText, databaseFooter; // ROOM48
};

const GraphicsColors &graphicsColors(GraphicsProfile profile);

// Native WRITEG cell address in canonical pixels, for reached columns 0..42
// and rows whose complete eight-pixel glyph fits the display. The caller
// checks bounds. Columns 40..42 spill by one EGA scanline or two CGA scanlines;
// this is not ordinary UI wrapping.
uint liveGlyphOffset(GraphicsProfile profile, uint column, uint cellRow);

// Scene and retained live arrays use canonical indices throughout. Native
// live glyph colors are two-bit values in CGA; their canonical spelling is
// 5..8. Resource pixels already carry that bias and must not pass here again.
byte canonicalLiveColor(GraphicsProfile profile, byte nativeColor);
byte canonicalBlack(GraphicsProfile profile);

// Sixteen RGB entries for direct CLUT8 presentation. CGA uses entries 5..8;
// there is no late frame conversion that could alter work/original pixels.
const byte *graphicsPalette(GraphicsProfile profile);

// Action loads may select a different source image from resident scene
// reconstruction. The caller and its cache keep the logical image identity.
enum ImageUsage {
	kImageScene,
	kImageAction
};

Common::String graphicsImageName(GraphicsProfile profile, const Common::String &volume,
		const Common::String &name, ImageUsage usage);

} // End of namespace Earthrise

#endif // EARTHRISE_GRAPHICS_PROFILE_H
