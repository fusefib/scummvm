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

#include "stos/presenter.h"

#include "common/system.h"
#include "common/util.h"
#include "graphics/paletteman.h"

namespace Stos {

StosPresenter::StosPresenter(OSystem *system, bool fixedCanvas)
	: _system(system), _frame(nullptr), _paletteDirty(true) {
	memset(_palette, 0, sizeof(_palette));
	if (fixedCanvas)
		_canvas.create(640, 400, Graphics::PixelFormat::createFormatCLUT8());
}

Common::Point StosPresenter::nativeToHost(Common::Point point, uint width) const {
	return Common::Point(point.x * scaleX(width), point.y * scaleY());
}

Common::Point StosPresenter::hostToNative(Common::Point point, uint width) const {
	return Common::Point(CLIP<int>(point.x / int(scaleX(width)), 0, width - 1),
	                     CLIP<int>(point.y / int(scaleY()), 0, 199));
}

void StosPresenter::setPalette(const uint16 *words) {
	memcpy(_palette, words, sizeof(_palette));
	_paletteDirty = true;
}

static byte colorComponent(uint16 value) {
	return (value & 7) * 255 / 7;
}

static void expandFrame(const Graphics::Surface &frame, Graphics::ManagedSurface &canvas) {
	for (int y = 0; y < 200; ++y) {
		const byte *src = static_cast<const byte *>(frame.getBasePtr(0, y));
		byte *dst = static_cast<byte *>(canvas.getBasePtr(0, 2 * y));
		if (frame.w == 640) {
			memcpy(dst, src, 640);
		} else {
			for (int x = 0; x < 320; ++x)
				dst[2 * x] = dst[2 * x + 1] = src[x];
		}
		memcpy(canvas.getBasePtr(0, 2 * y + 1), dst, 640);
	}
}

void StosPresenter::flush() {
	const Graphics::Surface *frame = _frame;
	_frame = nullptr;
	if (!_system)
		return;
	if (_paletteDirty && _system->getPaletteManager()) {
		byte rgb[16 * 3];
		for (uint i = 0; i < ARRAYSIZE(_palette); ++i) {
			rgb[i * 3] = colorComponent(_palette[i] >> 8);
			rgb[i * 3 + 1] = colorComponent(_palette[i] >> 4);
			rgb[i * 3 + 2] = colorComponent(_palette[i]);
		}
		_system->getPaletteManager()->setPalette(rgb, 0, 16);
		_paletteDirty = false;
	}
	if (frame && frame->getPixels() && frame->format.bytesPerPixel == 1 &&
	    (frame->w == 320 || (frame->w == 640 && !_canvas.empty())) && frame->h == 200) {
		if (!_canvas.empty()) {
			expandFrame(*frame, _canvas);
			frame = &_canvas.rawSurface();
		}
		_system->copyRectToScreen(frame->getPixels(), frame->pitch, 0, 0, frame->w, frame->h);
	}
	// The backend may still need to update overlays on idle frames.
	_system->updateScreen();
}

} // namespace Stos
