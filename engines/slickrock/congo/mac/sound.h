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

#ifndef SLICKROCK_CONGO_MAC_SOUND_H
#define SLICKROCK_CONGO_MAC_SOUND_H

#include "audio/midiplayer.h"
#include "audio/mixer.h"
#include "common/str.h"

namespace SlickRock {
namespace CongoMac {

class Resources;

class Sound : private Audio::MidiPlayer {
public:
	Sound(Resources &res, Audio::Mixer *mixer) : _res(res), _mixer(mixer), _ambient(0) {}
	~Sound() override;
	enum Channel { kEffect, kVoice, kSprite, kAmbient, kTarget, kChannels };
	void play(int id, Channel channel = kEffect, bool loop = false);
	void silence(Channel channel);
	bool playing(Channel channel) const { return _mixer->isSoundHandleActive(_handles[channel]); }
	void sprite(const Common::String &file);
	void ambient(int id);
	void music(const Common::String &name);
	void setPaused(bool paused);
	void sync() { syncVolume(); }

private:
	Resources &_res;
	Audio::Mixer *_mixer;
	Audio::SoundHandle _handles[kChannels];
	int _ambient;
	Common::String _track;
};

} // End of namespace CongoMac
} // End of namespace SlickRock

#endif // SLICKROCK_CONGO_MAC_SOUND_H
