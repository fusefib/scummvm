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

#ifndef STOS_PRESENTER_H
#define STOS_PRESENTER_H

#include "graphics/managed_surface.h"

class OSystem;

namespace Stos {

class StosPresenter {
public:
	explicit StosPresenter(OSystem *system, bool fixedCanvas = true);
	uint scaleX(uint nativeWidth) const { return nativeWidth == 320 ? scaleY() : 1; }
	uint scaleY() const { return _canvas.empty() ? 1 : 2; }
	Common::Point nativeToHost(Common::Point point, uint nativeWidth) const;
	Common::Point hostToNative(Common::Point point, uint nativeWidth) const;

	// The game keeps this surface alive until flush(), including during modal input.
	void submit(const Graphics::Surface &frame) { _frame = &frame; }
	void setPalette(const uint16 *words);
	void flush();

private:
	OSystem *_system;
	Graphics::ManagedSurface _canvas;
	const Graphics::Surface *_frame;
	uint16 _palette[16];
	bool _paletteDirty;
};

} // namespace Stos

#endif
