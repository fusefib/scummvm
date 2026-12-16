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

#ifndef VNM_ORPHEO_MOVIE_H
#define VNM_ORPHEO_MOVIE_H

#include "vnm/graphics.h"
#include "common/path.h"
#include "common/ptr.h"
#include "common/stream.h"

namespace Audio {
class QueuingAudioStream;
}

namespace VNM {

class Sound;

namespace Orpheo {

class Movie {
public:
	Movie(Scene &scene, Sound &sound, Clock &clock);
	~Movie();
	bool open(const Common::Path &path, int16 x, int16 y, bool enlarged, bool mac);
	bool openAnimation(Common::SeekableReadStream *stream, int16 x, int16 y);
	void setControls(const Common::Rect &replay, const Common::Rect &exit, uint32 holdTicks);
	void click(const Common::Point &point);
	bool update();
	bool playing() const { return _file.get() != nullptr; }
	bool enlarged() const { return _enlarged; }
	bool isAnimation() const { return _animationMode != 0; }
	void close();

private:
	Scene &_scene;
	Sound &_sound;
	Clock &_clock;
	Common::ScopedPtr<Common::SeekableReadStream> _file;
	Audio::QueuingAudioStream *_audio;
	Graphic _frame;
	uint32 _group, _groupEnd, _next, _end;
	uint32 _fps, _rate, _started, _frames;
	int16 _x, _y;
	bool _enlarged, _mac;
	Common::Rect _replay, _exit;
	uint32 _holdTicks;
	bool _replaying;
	uint16 _animationMode;
	uint32 _frameTick, _frameSize;
	Graphics::Surface _backdrop;
	Common::Rect _lastSprite;

	bool updateAnimation();
	bool palette(Common::SeekableReadStream &chunk);
	bool decode(Common::SeekableReadStream &chunk, uint32 kind);
	bool queueSound(uint32 offset);
};

} // End of namespace Orpheo

} // End of namespace VNM

#endif // VNM_ORPHEO_MOVIE_H
