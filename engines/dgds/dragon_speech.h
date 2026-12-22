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

#ifndef DGDS_DRAGON_SPEECH_H
#define DGDS_DRAGON_SPEECH_H

#include "common/fs.h"
#include "audio/mixer.h"

namespace Dgds {

struct SpeechClip;

class DragonSpeech {
public:
	static DragonSpeech *create(Audio::Mixer *mixer);
	~DragonSpeech();

	bool play(uint16 scene, uint16 dialog, int action = -1);
	static const char *getCaption(uint16 scene, uint16 dialog, const Common::String &text);
	void onSequenceStart(uint16 scene, uint16 sequence);
	void update(uint16 scene);
	bool isPlaying(uint16 dialog) const;
	void stop(int dialog = -1);
	void pause(bool paused);

private:
	DragonSpeech(Audio::Mixer *mixer, const Common::FSNode &directory);
	bool isAudible(Audio::Mixer::SoundType type) const;
	void playCue(const SpeechClip &clip, Audio::Mixer::SoundType type);

	Audio::Mixer *_mixer;
	Common::FSDirectory _directory;
	Audio::SoundHandle _handle;
	int _dialog;
};

} // End of namespace Dgds

#endif // DGDS_DRAGON_SPEECH_H
