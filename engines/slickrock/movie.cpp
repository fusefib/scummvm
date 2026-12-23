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

#include "slickrock/slickrock.h"

#include "common/events.h"
#include "common/file.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "graphics/blit.h"
#include "graphics/cursorman.h"
#include "graphics/paletteman.h"
#include "graphics/surface.h"
#include "video/avi_decoder.h"
#include "video/smk_decoder.h"

namespace SlickRock {

bool SlickRockEngine::windowActive() const {
	return _movie && !_spriteMovie && _movie->isPlaying();
}

void SlickRockEngine::showMovieRegion(bool show) {
	Cue region("$stage.mouseregion", show ? "show" : "hide");
	region.text += "\tResI\tSuspendUser";
	send(region);
}

void SlickRockEngine::closeMovie() {
	if (!_movie) {
		_movieId = 0;
		return;
	}
	// Stop can arrive before the first frame resumes the wave channels.
	if (_congo && !_spriteMovie && _movie->isPlaying() && _movie->getCurFrame() < 0) {
		Cue resume("$audio.wave", "resume");
		send(resume);
	}
	// Physical Close leaves the sprite declaration's return pending
	// until the next Play replaces it or the owning scene releases it.
	if (_spriteMovie && _movieEnd)
		_spriteReturns[_movieId] = _movieEnd;
	_movieEnd.reset();
	_movieId = 0;
	const bool notify = _congo && (!_spriteMovie || _movie->isPlaying());
	if (_spriteMovie)
		_stage.setMovieSprite(0, Common::Point());
	delete _movie;
	_movie = nullptr;
	_scaledFrame.clear();
	if (notify) {
		setValue("SegueIndex", _spriteMovie ? -1 : _branch.segueIndex());
		setValue("SmkPlay", 0);
		if (!_spriteMovie) {
			_branch.close();
			CursorMan.showMouse(!_stage.pointerHidden());
			showMovieRegion(false);
		}
	}
	if (!_spriteMovie)
		_stage.paint();
}

uint32 SlickRockEngine::movie(const Common::String &command, const Cue &cue, bool sprite) {
	// SMKVIDEO 5:10a2 holds the return cue across the PDA or panel.
	// With no current sprite it gates the next Open and Play instead.
	if (sprite) {
		if (command == "hold") {
			if (_movie && _spriteMovie) {
				_heldSprite = _movieEnd;
				_movieEnd.reset();
				closeMovie();
			} else {
				_holdSprites = true;
			}
			return 0;
		}
		if (command == "release" || command == "discard") {
			if (_heldSprite && command == "release")
				post(*_heldSprite);
			_heldSprite.reset();
			_holdSprites = false;
			return 0;
		}
		if (_holdSprites && command == "open")
			return 0;
		if (_holdSprites && command == "play") {
			_heldSprite = cue.ret;
			return cue.ret ? 1 : 0;
		}
	}
	if (_congo && command == "panel") {
		// GVARS releases a held sprite on return, but discards it on load.
		openMainMenuDialog();
		setValue("Gpanelbutton", _restore ? 2 : 1);
		Cue exitPanel("panel", "exit");
		send(exitPanel);
		if (_restore && _panelPause.isActive())
			_panelPause.clear();
		return 0;
	}
	if (_congo && command == "angle") {
		// SMKVIDEO 5:080e adds half a degree before truncation even
		// for negative bearings. Rect contains two points, not bounds.
		int x, y, tx, ty;
		int angle = 0;
		if (sscanf(cue.get("Rect").c_str(), "%d %d %d %d", &x, &y, &tx, &ty) == 4 && (x != tx || y != ty))
			angle = (int)(atan2((double)ty - y, (double)tx - x) * 57.2957795 + 0.5);
		setValue("Gangle", angle);
		return 0;
	}
	if (command != "open") {
		if (!_movie && _movieId && !sprite) {
			// The PDA's HelpMovies/stop return unlocks the pointer.
			_movieId = 0;
			if (command == "play" && cue.ret) {
				post(*cue.ret);
				return 1;
			}
			return 0;
		}
		if (!_movie || _spriteMovie != sprite)
			return 0xa4;
		if (command == "play") {
			// Next/Intro sends Play twice. Only replace the completion.
			if (!_movie->isPlaying()) {
				_firstFrame = _congo && !sprite ? MAX<int>(cue.number("ValL"), 1) - 1 : 0;
				if (sprite) {
					_stage.setMovieSprite(_movieId, _window.origin());
					_spriteWait = false;
				} else if (_congo) {
					// SMKVIDEO 4:24c0 centers the cursor in a branching
					// movie. The stage hand stays out of ordinary films.
					if (_branch.interactive())
						_system->warpMouse(_window.center().x, _window.center().y);
					else
						CursorMan.showMouse(false);
					// A return cue can place the goggles and start the
					// river movie before the next stage refresh.
					_stage.paint();
					Cue pause("$audio.wave", "pause");
					send(pause);
				}
				_movie->start();
			}
			if (sprite)
				_spriteReturns.erase(_movieId);
			_movieEnd = cue.ret;
			return cue.ret ? 1 : 0;
		}
		if (command == "close" || command == "stop") {
			if (command == "stop" && _movieEnd) {
				post(*_movieEnd);
				_movieEnd.reset();
			}
			closeMovie();
		}
		return 0;
	}

	closeMovie();
	const Common::String name = cue.get("ResI");
	uint16 id = 0;
	for (uint i = 0; i < _scenes.size(); ++i) {
		const uint16 child = _srf.child(_scenes[i].id, name);
		if (_srf.type(child) == (_congo ? ".smk" : "%avi")) {
			id = child;
			break;
		}
	}
	if (!id)
		return 0xa4;

	Common::String file = _srf.info(id, _congo ? "PathName" : "AVI Path");
	file.replace('\\', '/');
	if (file.empty() || file.contains("..") || file.contains(':') || file[0] == '/')
		return 0x12;

	Common::ScopedPtr<Video::VideoDecoder> decoder;
	if (_congo)
		decoder.reset(new Video::SmackerDecoder());
	else
		decoder.reset(new Video::AVIDecoder());
	decoder->setSoundType(Audio::Mixer::kSFXSoundType);
	const Common::Path path(file);
	// WORKAROUND: Both discs point help entry 64 to the absent clip
	// 63. MDEATH also opens a nonexistent movie. Allow the following
	// Play to finish normally without hiding other media errors.
	const bool optional = file.equalsIgnoreCase("pda/ghmov63.smk") || file.equalsIgnoreCase("mines/kmdeath1.smk");
	if (_congo && !sprite && optional && !Common::File::exists(path)) {
		warning("SlickRock: Missing Congo movie '%s'", file.c_str());
		_movieId = id;
		return 0;
	}
	if (!decoder->loadFile(path) || (_congo && !sprite && !_branch.open(path, cue.get("ValZ")))) {
		_failure = Common::Error(Common::kReadingFailed, file);
		return 0xa4;
	}

	int x = 0, y = 0, w = decoder->getWidth(), h = decoder->getHeight();
	if (sprite || !cue.has("Rect")) {
		sscanf(_srf.info(id, "origin").c_str(), "%d %d", &x, &y);
	} else {
		int r, b;
		if (sscanf(cue.get("Rect").c_str(), "%d %d %d %d", &x, &y, &r, &b) != 4 ||
			x < 0 || y < 0 || r <= x || b <= y)
			return 0x12;
		w = r - x;
		h = b - y;
		if (_congo)
			x = (x + 1) & ~3;
	}
	if (w <= 0 || h <= 0 || w > _system->getWidth() || h > _system->getHeight() ||
		(!sprite && (x < 0 || y < 0 || x > _system->getWidth() - w || y > _system->getHeight() - h)))
		return 0x12;
	_window = Common::Rect(x, y, x + w, y + h);

	if (!_congo && _system->getScreenFormat().isCLUT8()) {
		// Keep the PDA bezel (11..30) and actor colors (214..245).
		// Use a color cube in the remaining slots for Cinepak dithering.
		byte palette[768];
		memcpy(palette, _stage.palette(), sizeof(palette));
		byte *rgb = palette + 31 * 3;
		for (int r = 0; r < 6; ++r) {
			for (int g = 0; g < 6; ++g) {
				for (int b = 0; b < 5; ++b) {
					*rgb++ = r * 255 / 5;
					*rgb++ = g * 255 / 5;
					*rgb++ = b * 255 / 4;
				}
			}
		}
		if (!decoder->setDitheringPalette(palette) || w > decoder->getWidth() || h > decoder->getHeight()) {
			_failure = Common::Error(Common::kReadingFailed, file);
			return 0xa4;
		}
		// The first decoded frame installs this palette after the scripted
		// refresh has painted the surrounding PDA.
	}

	_spriteMovie = sprite;
	_movieId = id;
	_movie = decoder.release();
	if (_congo) {
		setValue("SmkPlay", sprite ? 1 : 2);
		if (!sprite)
			showMovieRegion(true);
	}
	return 0;
}

bool SlickRockEngine::drawMovie(const Graphics::Surface &frame) {
	if (!frame.getPixels() || frame.format != _system->getScreenFormat() || frame.w <= 0 || frame.h <= 0)
		return false;
	if (_spriteMovie) {
		_stage.updateMovieSprite(frame);
		return true;
	}

	if (frame.format.isCLUT8() && _movie->hasDirtyPalette()) {
		// Windows reserves black and white at the ends of Congo's
		// palette. The Smacker transparency key would turn the cleared
		// pixels outside the movie magenta.
		const int first = _congo ? 1 : 0;
		_system->getPaletteManager()->setPalette(_movie->getPalette() + 3 * first, first, 256 - 2 * first);
	}
	const int w = _window.width(), h = _window.height();
	const byte *pixels = (const byte *)frame.getPixels();
	int pitch = frame.pitch;
	// Hyperman's child window clips padded AVI frames. Congo stretches
	// the entire decoded source into the requested area.
	if (_congo && (frame.w != w || frame.h != h)) {
		_scaledFrame.resize(w * h);
		if (!Graphics::scaleBlit(_scaledFrame.begin(), pixels, w, pitch, w, h, frame.w, frame.h, frame.format))
			return false;
		pixels = _scaledFrame.begin();
		pitch = w;
	} else if (frame.w < w || frame.h < h) {
		return false;
	}
	_system->copyRectToScreen(pixels, pitch, _window.left, _window.top, w, h);
	_system->updateScreen();
	return true;
}

bool SlickRockEngine::updateMovie(bool sprite) {
	if (!_movie || _spriteMovie != sprite || !_movie->isPlaying())
		return false;
	if (sprite && _spriteWait) {
		_spriteWait = false;
		return false;
	}
	const bool due = _movie->needsUpdate();
	bool terminal = false;
	if (due) {
		const int next = _movie->getCurFrame() + 1;
		const Graphics::Surface *frame = nullptr;
		if (_congo && !_spriteMovie) {
			const int x = _eventMan->getMousePos().x - _window.left;
			const int target = _branch.next(next ? next : _firstFrame, x, _window.width());
			if (target < 0) {
				terminal = true;
			} else if (target == next) {
				frame = _movie->decodeNextFrame();
			} else if ((uint)target < _movie->getFrameCount()) {
				frame = static_cast<Video::SmackerDecoder *>(_movie)->forceSeekToFrame(target);
				if (!frame) {
					_failure = Common::kReadingFailed;
					return true;
				}
			} else {
				_failure = Common::kReadingFailed;
				return true;
			}
			if (!next && frame) {
				Cue resume("$audio.wave", "resume");
				send(resume);
			}
		} else {
			frame = _movie->decodeNextFrame();
			// A silent Smacker sprite starts its wait clock on the
			// service after the first picture (SMKVIDEO 4:3508).
			_spriteWait = sprite && !next && !_movie->getAudioTrackCount();
		}
		if (frame && !drawMovie(*frame)) {
			_failure = Common::kReadingFailed;
			return true;
		}
	}
	// Sprites complete on their final picture, even with queued audio.
	if (sprite)
		terminal = _movie->getCurFrame() + 1 >= (int)_movie->getFrameCount();
	if (!terminal && !_movie->endOfVideo())
		return due;
	if (_movieEnd) {
		post(*_movieEnd);
		_movieEnd.reset();
	}
	if (_spriteMovie) {
		// Sprite completion detaches animation. The caller transfers the
		// last pose to a stand-in before explicitly closing the decoder.
		_movie->stop();
		setValue("SegueIndex", -1);
		setValue("SmkPlay", 0);
	} else {
		closeMovie();
	}
	return true;
}

} // End of namespace SlickRock
