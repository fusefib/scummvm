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

#ifndef STOS_GRAPHICS_PACKED_PICTURE_H
#define STOS_GRAPHICS_PACKED_PICTURE_H

#include "graphics/managed_surface.h"

namespace Stos {

// COMPALIB pictures carry the original Atari palette alongside the pixels.
class StosPackedPicture {
public:
	StosPackedPicture();

	bool decode(const byte *data, uint32 size, bool medium = false);
	bool valid() const { return !_surface.empty(); }
	const Graphics::Surface &surface() const { return _surface.rawSurface(); }
	const uint16 *paletteWords() const { return _paletteWords; }

private:
	Graphics::ManagedSurface _surface;
	uint16 _paletteWords[16];
};

} // namespace Stos

#endif // STOS_GRAPHICS_PACKED_PICTURE_H
