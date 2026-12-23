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

#include "slickrock/congo/mac/sound.h"

#include "audio/audiostream.h"
#include "audio/decoders/mac_snd.h"
#include "audio/midiparser_qt.h"
#include "common/macresman.h"
#include "common/mutex.h"
#include "common/ptr.h"
#include "slickrock/congo/mac/resources.h"

namespace SlickRock {
namespace CongoMac {

Sound::~Sound() {
	if (_driver)
		_driver->setTimerCallback(nullptr, nullptr);
	for (int i = 0; i < kChannels; ++i)
		_mixer->stopHandle(_handles[i]);
}

void Sound::silence(Channel channel) {
	_mixer->stopHandle(_handles[channel]);
}

void Sound::ambient(int id) {
	if (_ambient == id && (!id || playing(kAmbient)))
		return;
	_ambient = id;
	if (id)
		play(id, kAmbient, true);
	else
		silence(kAmbient);
}

void Sound::play(int id, Channel channel, bool loop) {
	silence(channel);
	Common::ScopedPtr<Common::SeekableReadStream> data(_res.get(MKTAG('s', 'n', 'd', ' '), id));
	if (!data)
		return;
	Audio::SeekableAudioStream *pcm = Audio::makeMacSndStream(data.get(), DisposeAfterUse::YES);
	if (!pcm)
		return;
	data.release();
	Audio::AudioStream *stream = pcm;
	if (loop)
		stream = Audio::makeLoopingAudioStream(pcm, 0);
	_mixer->playStream(channel == kVoice ? Audio::Mixer::kSpeechSoundType : Audio::Mixer::kSFXSoundType,
					   &_handles[channel], stream);
}

void Sound::sprite(const Common::String &file) {
	if (file.size() < 4)
		return;
	const Common::String name = file.substr(0, file.size() - 3) + "WAV";
	const int id = _res.spriteSound(name);
	if (id)
		play(id, kSprite);
}

void Sound::music(const Common::String &name) {
	if (_track == name)
		return;
	stop();
	_track.clear();
	if (name.empty())
		return;
	if (!_driver) {
		createDriver();
		if (_driver->open() != 0)
			return;
		if (_nativeMT32)
			_driver->sendMT32Reset();
		else
			_driver->sendGMReset();
		_driver->setTimerCallback(this, timerCallback);
	}
	if (!_driver->isOpen())
		return;

	// Each MacBinary file has a self-contained movie in the data fork
	// and a second copy of the movie metadata in the resource fork.
	Common::SeekableReadStream *data = Common::MacResManager::openFileOrDataFork(Common::Path(name));
	Common::ScopedPtr<MidiParser_QT> parser(new MidiParser_QT());
	if (!data || !parser->loadFromContainerStream(data))
		return;
	parser->setMidiDriver(this);
	parser->setTimerRate(_driver->getBaseTempo());
	parser->property(MidiParser::mpAutoLoop, 1);
	syncVolume();

	Common::StackLock lock(_mutex);
	_track = name;
	_parser = parser.release();
	_isPlaying = true;
}

void Sound::setPaused(bool paused) {
	Common::StackLock lock(_mutex);
	if (_parser) {
		if (paused)
			_parser->pausePlaying();
		else
			_parser->resumePlaying();
	}
}

} // End of namespace CongoMac
} // End of namespace SlickRock
