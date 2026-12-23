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

#ifndef SLICKROCK_MIDI_H
#define SLICKROCK_MIDI_H

#include "audio/midiplayer.h"
#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"

namespace SlickRock {

class SlickRockEngine;
struct Cue;

class Midi : private Audio::MidiPlayer {
public:
	explicit Midi(SlickRockEngine &engine);
	~Midi() override;

	void load(uint16 id, uint16 scene);
	void unload(uint16 scene);
	uint32 handle(const Common::String &command, const Cue &cue);
	bool tick();
	void setPaused(bool paused);
	void syncVolume();

private:
	struct Track;
	typedef Common::SharedPtr<Track> TrackPtr;
	SlickRockEngine &_engine;
	Common::Array<TrackPtr> _tracks;
	TrackPtr _current, _pending;
	bool _paused, _fading;
	uint32 _fadeStart;
	int _volume;

	bool start(const TrackPtr &track);
	void fade();
	void endOfTrack() override;
};

} // End of namespace SlickRock

#endif // SLICKROCK_MIDI_H
