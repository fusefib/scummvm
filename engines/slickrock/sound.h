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

#ifndef SLICKROCK_SOUND_H
#define SLICKROCK_SOUND_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"

namespace Audio {
class Mixer;
}

namespace SlickRock {

struct Cue;
class SlickRockEngine;

class Sound {
public:
	explicit Sound(SlickRockEngine &engine);
	~Sound();

	void clear();
	void load(uint16 id, uint16 scene);
	void unload(uint16 scene);
	void pauseWaves(bool pause);
	uint32 handle(const Common::String &command, const Cue &cue);
	bool tick();

private:
	struct Wave;
	struct Sample;
	typedef Common::SharedPtr<Wave> WavePtr;

	SlickRockEngine &_engine;
	Audio::Mixer &_mixer;
	Common::Array<WavePtr> _waves;
	Common::Array<Sample> _samples;

	bool prepare(Wave &wave);
	bool startPending();
	void stop(uint index);
	void retire(uint index);
	uint32 play(const WavePtr &wave, const Cue &cue, bool track);
};

} // End of namespace SlickRock

#endif // SLICKROCK_SOUND_H
