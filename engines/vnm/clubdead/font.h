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

#ifndef VNM_CLUBDEAD_FONT_H
#define VNM_CLUBDEAD_FONT_H

#include "common/ptr.h"
#include "common/stream.h"
#include "graphics/fonts/macfont.h"

namespace VNM {

class ResourceFile;

namespace ClubDead {

class PanelFont {
public:
	bool open(ResourceFile &catalog, bool mac, uint16 dosId, uint16 macId);
	bool draw(Graphics::Surface &dst, const char *text, uint length, int left, int top,
			byte ink, int centerWidth = 0, int *stops = nullptr) const;
	bool drawGuideLine(Graphics::Surface &dst, const Common::String &text, int top, byte ink) const;

private:
	Graphics::MacFONTFont _face;
	const Graphics::Font *_macFont;
	Common::ScopedPtr<Common::SeekableReadStream> _dosFont;
};

} // End of namespace ClubDead

} // End of namespace VNM

#endif // VNM_CLUBDEAD_FONT_H
