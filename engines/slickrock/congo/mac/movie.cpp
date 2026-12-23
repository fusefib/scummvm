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

#include "slickrock/congo/mac/game.h"

#include "common/ptr.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "graphics/blit.h"
#include "graphics/cursorman.h"
#include "graphics/maccursor.h"
#include "graphics/paletteman.h"
#include "slickrock/congo/branch.h"

namespace SlickRock {
namespace CongoMac {

void Game::stopSprite() {
	if (_sprite.isVideoLoaded()) {
		if (_view == 2250)
			_room.show(22551, false);
		_spriteFrame = nullptr;
		_sprite.close();
		_sound.silence(Sound::kSprite);
		_dirty = true;
	}
}

void Game::startSprite(const Common::String &file, int x, int y, const char *folder, Message end) {
	stopSprite();
	if (!_sprite.loadFile(Common::Path(folder).join(file))) {
		if (end != kNone)
			post(end);
		return;
	}
	_spriteEnd = end;
	_spritePos = Common::Point(x, y);
	if (!_sprite.getAudioTrackCount())
		_sound.sprite(file);
	_sprite.start();
}

void Game::tickSprite() {
	if (!_sprite.isVideoLoaded())
		return;
	if (_sprite.endOfVideo()) {
		stopSprite();
		if (_spriteEnd != kNone)
			post(_spriteEnd);
	} else if (_sprite.needsUpdate()) {
		_spriteFrame = _sprite.decodeNextFrame();
		_dirty = true;
	}
}

// PlaySmackMovie is synchronous. Smacker's frame numbers, including
// the JMP destinations, start at one. Convert only at the decoder.
int Game::movie(const char *folder, const Common::String &file, MovieMode mode, int x, int y, int w, int h,
				int start, const char *table) {
	Video::SmackerDecoder video;
	BranchTable jumps;
	if (!video.loadFile(Common::Path(folder).join(file)) ||
			(table && !jumps.read(Common::Path("BRANCH").join(table)))) {
		warning("Unable to play Congo movie %s/%s", folder, file.c_str());
		return -1;
	}
	if (!w)
		w = video.getWidth();
	if (!h)
		h = video.getHeight();
	const bool sprite = mode == kOverlay || !strcmp(folder, "SMKSPRIT");
	const bool direct = !sprite && w == video.getWidth() && h == video.getHeight();
	if (!sprite && !direct) {
		// Mac Smacker scales the origin along with the image. EZOOM
		// starts at 12 * 2 and ends at row 367, just above the inventory.
		if (!video.getWidth() || !video.getHeight())
			return -1;
		x = x * w / video.getWidth();
		y = y * h / video.getHeight();
	}
	// Both Mac death routines play the 480-line skull at the usual
	// stage origin (0, 28). Clip the bottom without scaling the film.
	if (direct && y + h > 480)
		h = 480 - y;
	if (x < 0 || y < 0 || w < 1 || h < 1 || x + w > 640 || y + h > 480)
		return -1;
	if (direct && h < video.getHeight())
		_system->fillScreen(255);

	const bool wasBusy = _busy;
	if (!wasBusy)
		stopSprite();
	_busy = true;
	Graphics::Surface background;
	if (sprite) {
		if (!wasBusy && playing() && !_pending)
			draw();
		Common::Rect rect(w, h);
		rect.translate(x, y);
		background.copyFrom(_canvas.getSubArea(rect));
		if (!video.getAudioTrackCount())
			_sound.sprite(file);
	}
	CursorMan.showMouse(false);
	int result = -1;
	int pointer = -1;
	int frame = start;
	video.start();
	while (!shouldQuit() && !video.endOfVideo()) {
		Common::Event event;
		const bool received = pollModal(event, 0);
		if (received && event.type == Common::EVENT_KEYDOWN &&
				event.kbd.keycode == Common::KEYCODE_ESCAPE && mode == kAllowSkip)
			break;
		if (!video.needsUpdate()) {
			if (!received)
				_system->delayMillis(5);
			continue;
		}
		if (frame < 1 || frame > (int)video.getFrameCount())
			break;
		const Graphics::Surface *pic = frame == video.getCurFrame() + 2 ?
			video.decodeNextFrame() : video.forceSeekToFrame(frame - 1);
		if (!pic || pic->format.bytesPerPixel != 1)
			break;
		if (!sprite && video.hasDirtyPalette()) {
			applyPalette(video.getPalette());
			// A seek can leave the masked corners of the lens at index 0.
			if (table)
				_system->getPaletteManager()->setPalette(_colors + 255 * 3, 0, 1);
		}
		byte *dest = (byte *)_canvas.getBasePtr(x, y);
		if (direct) {
			_canvas.copyRectToSurface(pic->getPixels(), pic->pitch, x, y, w, h);
		} else if (sprite && w == pic->w && h == pic->h) {
			_canvas.copyRectToSurface(background, x, y, Common::Rect(w, h));
			_canvas.copyRectToSurfaceWithKey(*pic, x, y, Common::Rect(w, h), 0);
		} else {
			Graphics::scaleBlit(dest, (const byte *)pic->getPixels(), _canvas.pitch, pic->pitch,
								w, h, pic->w, pic->h, pic->format);
		}
		_system->copyRectToScreen(dest, _canvas.pitch, x, y, w, h);
		_system->updateScreen();

		const int row = jumps.find(frame);
		int next = frame + 1;
		if (row >= 0) {
			const BranchTable::Point &point = jumps.points[row];
			const int side = point.start < 0 || frame < point.start ? 0 :
				(_eventMan->getMousePos().x <= x + w / 2 ? 1 : 2);
			if (side != pointer) {
				Common::ScopedPtr<Common::SeekableReadStream> data(_res.get(MKTAG('C', 'U', 'R', 'S'), side ? side + 2 : 5));
				Graphics::MacCursor hand;
				if (data && hand.readFromStream(*data)) {
					CursorMan.replaceCursor(&hand);
					CursorMan.showMouse(true);
					_cursor = -1;
				}
				pointer = side;
			}
			if (point.end == frame) {
				next = jumps.target(point, side);
				if (!next) {
					result = point.index;
					break;
				}
			}
		}
		frame = next;
	}
	if (!table && video.endOfVideo())
		result = 0;
	if (sprite) {
		_canvas.copyRectToSurface(background, x, y, Common::Rect(w, h));
		background.free();
		_sound.silence(Sound::kSprite);
	}
	_busy = wasBusy;
	palette(_palette);
	cursor(500);
	_dirty = true;
	return result;
}

} // End of namespace CongoMac
} // End of namespace SlickRock
