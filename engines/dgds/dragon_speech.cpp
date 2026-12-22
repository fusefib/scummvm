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

#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/util.h"

#include "audio/audiostream.h"

#include "dgds/dragon_speech.h"

namespace Dgds {

struct SpeechClip {
	uint16 scene;
	uint16 id;
	char filename[13];
	uint32 start;
	uint32 length; // Zero plays to the end of the sample.
};

// Most DOS bubbles use a whole SD4. Sample ranges split longer takes at pauses,
// consecutive entries join parts in playback order, and repeated scenes can
// share a recording. Keep the table sorted by DOS scene and dialog number.
// The extra car ad, duplicate phone samples, crowd, mutation cries and shock
// sting have no separate DOS cue or would overlap the existing soundtrack.
static const SpeechClip kSpeechClips[] = {
#include "dgds/dragon_speech.inc"
};

static bool beforeDialog(const SpeechClip &a, const SpeechClip &b) {
	return a.scene < b.scene || (a.scene == b.scene && a.id < b.id);
}

DragonSpeech *DragonSpeech::create(Audio::Mixer *mixer) {
	const Common::String &target = ConfMan.getActiveDomainName();
	if (target.empty() || !ConfMan.getBool("dragon_sega_speech", target) || !ConfMan.hasKey("extrapath", target))
		return nullptr;

	const Common::Path path = ConfMan.getPath("extrapath", target);
	if (path.empty())
		return nullptr;

	const Common::FSNode directory(path);
	if (!directory.isDirectory())
		return nullptr;

	return new DragonSpeech(mixer, directory);
}

DragonSpeech::DragonSpeech(Audio::Mixer *mixer, const Common::FSNode &directory)
	: _mixer(mixer), _directory(directory), _dialog(-1) {
}

DragonSpeech::~DragonSpeech() {
	stop();
}

static bool queueClip(Common::ScopedPtr<Audio::QueuingAudioStream> &speech, const Common::FSDirectory &directory, const SpeechClip &clip) {
	Common::ScopedPtr<Common::SeekableReadStream> file(directory.createReadStreamForMember(clip.filename));
	if (!file)
		return false;

	// The first longword counts samples after the five-longword SD4 header.
	const uint32 headerSize = 20;
	const uint32 maxSamples = 0x28400; // Largest sample count on the US disc.
	const uint32 samples = file->readUint32BE();
	const int64 trailerSize = file->size() - headerSize - samples;
	if (samples > maxSamples || (trailerSize != 12 && trailerSize != 2))
		return false;

	if (clip.start >= samples || clip.length > samples - clip.start)
		return false;

	// The high bit of the SD4 pitch word selects interpolation.
	if (!file->seek(headerSize - 2))
		return false;
	const uint16 step = file->readUint16BE() & 0x7fff;
	if (step != 0x03f0 && step != 0x0400 && step != 0x0800)
		return false;
	const int rate = (32552 * step + 1024) / 2048;
	if (!speech)
		speech.reset(Audio::makeQueuingAudioStream(rate, false));
	else if (speech->getRate() != rate)
		return false;

	if (!file->seek(headerSize + samples) || file->readByte() < 0xfe || !file->seek(headerSize + clip.start))
		return false;

	const uint32 length = clip.length ? clip.length : samples - clip.start;
	byte *data = (byte *)malloc(length);
	if (!data)
		return false;

	if (file->read(data, length) != length || file->err()) {
		free(data);
		return false;
	}

	// Convert sign-magnitude PCM to signed 8-bit PCM.
	for (uint32 i = 0; i < length; ++i) {
		if (data[i] & 0x80)
			data[i] = -(data[i] & 0x7f);
	}
	speech->queueBuffer(data, length, DisposeAfterUse::YES, 0);
	return true;
}

bool DragonSpeech::isAudible() const {
	return _mixer->isReady() && !_mixer->isSoundTypeMuted(Audio::Mixer::kSpeechSoundType) &&
			_mixer->getVolumeForSoundType(Audio::Mixer::kSpeechSoundType) > 0;
}

bool DragonSpeech::play(uint16 scene, uint16 dialog) {
	const SpeechClip key = { scene, dialog, "", 0, 0 };
	const SpeechClip *end = kSpeechClips + ARRAYSIZE(kSpeechClips);
	const SpeechClip *clip = Common::lowerBound(kSpeechClips, end, key, beforeDialog);
	if (clip == end || clip->scene != scene || clip->id != dialog || !isAudible())
		return false;

	Common::ScopedPtr<Audio::QueuingAudioStream> speech;
	do {
		if (!queueClip(speech, _directory, *clip))
			return false;
		++clip;
	} while (clip != end && clip->scene == scene && clip->id == dialog);

	speech->finish();
	stop();
	// DOS digital effects call stopAll(). Only the dialog should stop its voice.
	_mixer->playStream(Audio::Mixer::kSpeechSoundType, &_handle, speech.release(), -1,
			Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::YES, true);
	if (!_mixer->isSoundHandleActive(_handle))
		return false;
	_dialog = dialog;
	return true;
}

bool DragonSpeech::isPlaying(uint16 dialog) const {
	return _dialog == dialog && isAudible() && _mixer->isSoundHandleActive(_handle);
}

void DragonSpeech::stop(int dialog) {
	if (dialog == -1 || dialog == _dialog) {
		_mixer->stopHandle(_handle);
		_dialog = -1;
	}
}

void DragonSpeech::pause(bool paused) {
	_mixer->pauseHandle(_handle, paused);
}

} // End of namespace Dgds
