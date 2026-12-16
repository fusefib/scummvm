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

#include "vnm/clubdead/clubdead.h"
#include "common/events.h"
#include "common/stream.h"
#include "common/system.h"
#include "graphics/blit.h"

namespace VNM {

namespace ClubDead {

bool ClubDeadEngine::readFrames(uint16 id, Common::Array<Frame> &frames) {
	Common::ScopedPtr<Common::SeekableReadStream> in(_art.readResource(id));
	if (!in || in->size() < 4)
		return false;
	in->readUint16BE(); // The surrounding still supplies the palette
	const uint count = in->readUint16BE();
	if (!count || in->size() != 4 + 8 * count)
		return false;
	frames.resize(count);
	for (uint i = 0; i < count; ++i) {
		frames[i].x = in->readSint16BE();
		frames[i].y = in->readSint16BE();
		frames[i].ticks = in->readUint16BE();
		frames[i].bitmap = in->readUint16BE();
		if (!frames[i].ticks)
			return false;
	}
	return !in->err() && !in->eos();
}

bool ClubDeadEngine::Frame::readImage(ResourceFile &art, Graphic &image) const {
	Common::ScopedPtr<Common::SeekableReadStream> in(art.readResource(bitmap));
	return in && !image.readRaster(*in, true);
}

bool ClubDeadEngine::Frame::draw(Graphics::Surface &dst, const Graphic &image) const {
	// The panel starts above the ceiling. Clip its mask and pixels together.
	const int left = MAX<int>(0, x);
	const int top = MAX<int>(0, y);
	const int w = MIN<int>(dst.w, x + image.width) - left;
	const int h = MIN<int>(dst.h, y + image.height) - top;
	if (w <= 0 || h <= 0)
		return true;
	const uint offset = (top - y) * image.width + left - x;
	return Graphics::maskBlit((byte *)dst.getBasePtr(left, top), image.pixels.data() + offset,
			image.coverage.data() + offset, dst.pitch, image.width, image.width, w, h, 1);
}

bool ClubDeadEngine::animate(uint16 id, bool reverse, uint16 cues, const Graphics::Surface &background) {
	Common::Array<Frame> frames;
	if (!readFrames(id, frames))
		return false;

	uint count = 0;
	uint16 sounds[2][2];
	if (cues) {
		Common::ScopedPtr<Common::SeekableReadStream> sound(_catalog.readResource(cues));
		if (!sound || sound->size() < 2)
			return false;
		count = sound->readUint16BE();
		if (count > ARRAYSIZE(sounds) || sound->size() != 2 + count * 4)
			return false;
		for (uint i = 0; i < count; ++i) {
			sounds[i][0] = sound->readUint16BE();
			sounds[i][1] = sound->readUint16BE();
		}
		if (sound->err() || sound->eos())
			return false;
	}

	Graphic image;
	const uint32 start = getTotalPlayTime();
	uint32 ticks = 0;
	for (uint i = 0; i < frames.size() && !shouldQuit(); ++i) {
		const uint index = reverse ? frames.size() - i - 1 : i;
		const Frame &frame = frames[index];
		if (!frame.readImage(_art, image))
			return false;
		Graphics::Surface &dst = _screen.canvas();
		dst.copyRectToSurface(background, 0, 0, Common::Rect(dst.w, dst.h));
		if (!frame.draw(dst, image))
			return false;
		for (uint j = 0; j < count; ++j) {
			if (sounds[j][0] == index && !playSound(sounds[j][1], nullptr))
				return false;
		}
		ticks += frame.ticks;
		do {
			if (cues && !playAmbience(_liftSounds))
				return false;
			_screen.present();
			Common::Event event;
			while (_eventMan->pollEvent(event)) {
				// Don't carry clicks across a moving door or panel.
			}
			_system->delayMillis(5);
		} while (!shouldQuit() && getTotalPlayTime() - start < ticks * 1000 / 60);
	}
	return true;
}

} // End of namespace ClubDead

} // End of namespace VNM
