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

#ifndef VNM_DRACULA_MOVIE_H
#define VNM_DRACULA_MOVIE_H

#include "vnm/graphics.h"
#include "vnm/umv.h"
#include "audio/mixer.h"
#include "common/file.h"

namespace Audio {
class QueuingAudioStream;
}

namespace VNM {

namespace Dracula {

class Screen;

class Movie {
public:
	explicit Movie(Audio::Mixer &mixer);
	~Movie();
	bool open(const Common::String &name, const uint16 *placement, bool border, uint32 now);
	bool restart(uint32 now);
	void stop();
	void close();
	void pause(bool paused, uint32 now);
	bool update(Screen &screen, uint32 now);
	bool paused() const { return _paused; }
	bool ended() const { return _ended; }
	uint frame() const { return _displayed ? _displayed - 1 : 0; }
	uint lastFrame() const { return _lastFrame; }

private:
	Audio::Mixer &_mixer;
	Audio::SoundHandle _handle;
	Audio::QueuingAudioStream *_audio;
	Common::File _file;
	UMVReader _reader;
	Graphic _frame;
	int16 _x, _y;
	bool _doubled, _border;
	uint32 _start, _pauseTime;
	uint _displayed;
	uint _lastFrame;
	bool _paused, _ended, _pending;

	bool readNext();
};

} // End of namespace Dracula

} // End of namespace VNM

#endif // VNM_DRACULA_MOVIE_H
