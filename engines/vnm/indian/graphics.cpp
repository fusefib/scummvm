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

#include "vnm/graphics.h"
#include "common/system.h"
#include "graphics/managed_surface.h"
#include "graphics/paletteman.h"
#include "gui/gui-manager.h"

namespace VNM {

bool Scene::drawIndianRegion(int16 x, int16 y, uint16 width, uint16 height, uint32 color, uint32 effect) {
	// Indian uses two extra color values for an immediate black or white palette.
	if (color >= 256) {
		if (color == 256 || color == 257) {
			const byte shade = color == 256 ? 0 : 255;
			memset(_paletteSource, shade, sizeof(_paletteSource));
			memset(_palette + 10 * 3, shade, 236 * 3);
			_system.getPaletteManager()->setPalette(_palette + 10 * 3, 10, 236);
		}
		return true;
	}

	return !paintArea(x, y, width, height, byte(color)) || present(effect);
}

void Scene::printIndianArtwork() const {
	// Both art activities print the whole visible canvas with its current
	// palette. The mouse pointer belongs to the host and stays off the page.
	Graphics::ManagedSurface page;
	page.copyFrom(_visible);
	page.setPalette(_palette, 0, 256);
	g_gui.printImage(page);
}

} // End of namespace VNM
