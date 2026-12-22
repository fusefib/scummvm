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

#ifndef STOS_SHARED_GRAPHICS_SPRITE_BANK_H
#define STOS_SHARED_GRAPHICS_SPRITE_BANK_H

#include "common/array.h"
#include "common/scummsys.h"
#include "graphics/managed_surface.h"

namespace Stos {

struct SpriteImage {
	static const byte kTransparent = 255;
	Graphics::ManagedSurface pixels;
	int8 hotX, hotY;
};

class StosSpriteBank {
public:
	bool loadBank(const byte *data, uint32 size, uint resolution = 0);
	const SpriteImage *image(int oneBasedImage) const;
	void blit(Graphics::ManagedSurface &dst, int oneBasedImage, int x, int y) const;

private:
	Common::Array<SpriteImage> _images;
};

} // namespace Stos

#endif // STOS_SHARED_GRAPHICS_SPRITE_BANK_H
