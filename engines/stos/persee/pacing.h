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

#ifndef STOS_PERSEE_PACING_H
#define STOS_PERSEE_PACING_H

#include "common/scummsys.h"
#include "common/str.h"

namespace Stos {

namespace Persee {

namespace Pacing {

// Set this to true for the measured 8 MHz PAL ST timings. All durations
// use the game's 50 Hz clock. Both profiles allow skipping.
const bool kUseAtariTiming = false;
const uint kModernAppearTicks = 100;
const uint kModernScrollTicks = 100;

enum {
	// Measured APPEAR durations for each scene.
	kTitleAppear = 241,
	kBoatAppear = 249,
	kAthenaAppear = 245,
	kForestAppear = 248,
	kFirstPictureAppear = 248,

	// Hold the forest briefly where the original waited for disk access.
	kOpeningPictureHold = 20,
	kIntroHandoffHold = 25,
	kFirstTextRevealTicks = kUseAtariTiming ? 378 : kModernScrollTicks
};

inline uint appearDuration(uint measured) {
	return kUseAtariTiming ? measured : kModernAppearTicks;
}

// Use cumulative visits so rounding never leaves a pixel for an extra frame.
inline uint32 appearPixels(uint elapsed, uint duration) {
	return 64000U * elapsed / duration;
}

// The scroll starts off screen. The first 121 positions are clipped.
// The measured cost in thousandths of a tick is 52 per call plus 18
// per visible scanline, accumulated before rounding to the nearest VBL.
inline uint32 textCopyCost(uint y) {
	const uint32 rows = y > 120 ? y - 120 : 0;
	return 52 * (y + 1) + 9 * rows * (rows + 1);
}

inline uint textCopyTick(uint y) {
	const uint32 cost = textCopyCost(y);
	if (kUseAtariTiming)
		return (cost + 500) / 1000;

	// Scale the measured scroll curve to the shorter duration.
	const uint32 total = textCopyCost(320);
	return (cost * kModernScrollTicks + total / 2) / total;
}

// A new caption briefly holds the previous picture.
inline uint captionWait(const Common::String &picture, bool entered) {
	return entered && picture == "#" ? 20 : 0;
}

// Only a change of picture incurs a loading delay.
inline uint pictureLoadWait(const Common::String &selected, const Common::String &loaded) {
	return selected != "#" && selected != loaded ? 5 : 0;
}

} // namespace Pacing

} // namespace Persee

} // namespace Stos

#endif // STOS_PERSEE_PACING_H
