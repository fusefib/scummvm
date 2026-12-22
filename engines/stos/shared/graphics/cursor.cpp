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

#include "stos/shared/graphics/cursor.h"
#include "stos/shared/graphics/sprite_bank.h"

#include "common/ptr.h"
#include "graphics/cursorman.h"

namespace Stos {

void StosCursor::enter() {
	assert(!_entered);
	_visible = CursorMan.isVisible();
	CursorMan.pushCursorPalette(nullptr, 0, 0);
	CursorMan.pushCursor(nullptr, 0, 0, 0, 0, SpriteImage::kTransparent);
	_entered = true;
}

StosCursor::~StosCursor() {
	if (!_entered)
		return;
	CursorMan.popCursor();
	CursorMan.popCursorPalette();
	CursorMan.showMouse(_visible);
}

void StosCursor::show(bool visible) {
	CursorMan.showMouse(visible);
}

void StosCursor::replace(const SpriteImage &image, uint scaleX, uint scaleY) {
	Common::ScopedPtr<Graphics::ManagedSurface> cursor(image.pixels.scale(image.pixels.w * scaleX, image.pixels.h * scaleY));
	CursorMan.replaceCursor(cursor->rawSurface(), image.hotX * int(scaleX), image.hotY * int(scaleY), SpriteImage::kTransparent);
}

} // namespace Stos
