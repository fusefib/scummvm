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

#include "dgds/dgds.h"
#include "dgds/dragon_speech.h"
#include "dgds/scene.h"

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
// share a recording. Keep both tables sorted by DOS scene and dialog number.
// The extra car ad, duplicate phone samples, crowd, mutation cries and shock
// sting have no separate DOS cue or would overlap the existing soundtrack.
static const SpeechClip kSpeechClips[] = {
#include "dgds/dragon_speech.inc"
};

struct SpeechCaption {
	uint16 scene;
	uint16 id;
	const char *dosText;
	const char *speechText;
};

// Match the complete DOS string, including the speaker. Only the body changes.
static const SpeechCaption kSpeechCaptions[] = {
	{ 41, 112, "BUM:\rWoe!  Woe and DOOOM!",
		"Misery!\rGrief and DOOM!" },
	{ 41, 113, "BUM:\rDoom! Doom and woe!\xff",
		"Doom!  We're all dead!" },
	{ 44, 27, "JENNI:\rDown in flames again!",
		"Crash & burn again!" },
	{ 79, 37, "JONNY QWONG:\rAARRRRGGGHHH!!! NO!  WAI...",
		"NO!  WAIT!  AARRRRGGGHHH!!!" },
};

// DOS merges these branches into the same bubbles. Keep the Sega takes paired.
static const SpeechClip kAlternateTakes[] = {
	{ 16, 43, "RE1210.SD4", 0, 0 },
	{ 48, 20, "RD0909.SD4", 0, 0 },
	{ 48, 21, "RE0909.SD4", 0, 0 },
	{ 59, 3, "RE2504.SD4", 0, 0 },
	{ 65, 101, "RD3803.SD4", 0, 0 },
	{ 65, 102, "RE3803.SD4", 0, 0 },
	{ 77, 9, "RD5401.SD4", 0, 0 },
	{ 104, 75, "RE6301D.SD4", 65536, 0 },
};

// Blade's lab report questions, in DOS choice order.
static const SpeechClip kLabReportReplies[] = {
	{ 48, 152, "RE3610.SD4", 0, 0 },
	{ 48, 152, "RF3610.SD4", 0, 0 },
	{ 48, 152, "RG3610.SD4", 0, 0 }
};

static const SpeechClip kToastClink = { 76, 4, "GURASU.SD4", 0, 0 };

// These displays use TTM sequence IDs. An empty name clears the current prompt.
static const SpeechClip kMachinePrompts[] = {
	// Blade's videophone
	{ 8, 40, "", 0, 0 },
	{ 8, 52, "", 0, 0 },
	{ 8, 59, "RD6401.SD4", 0, 0 },
	{ 8, 84, "RD6405.SD4", 0, 0 },
	// Chen's videophone
	{ 58, 9, "", 0, 0 },
	{ 58, 14, "", 0, 0 },
	{ 58, 59, "RD6401.SD4", 0, 0 },
	{ 58, 84, "RD6405.SD4", 0, 0 },
	{ 58, 107, "", 0, 0 },
	// Security panel
	{ 83, 30, "RE6405.SD4", 0, 0 },
	{ 83, 32, "RD6404.SD4", 0, 0 },
	{ 83, 33, "RD6406.SD4", 0, 0 },
	{ 83, 36, "", 0, 0 },
	{ 83, 38, "RD6407.SD4", 0, 0 },
	{ 83, 40, "RE6407.SD4", 0, 0 }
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

bool DragonSpeech::isAudible(Audio::Mixer::SoundType type) const {
	return _mixer->isReady() && !_mixer->isSoundTypeMuted(type) && _mixer->getVolumeForSoundType(type) > 0;
}

static bool useAlternateTake(uint16 scene, uint16 dialog) {
	DgdsEngine *engine = DgdsEngine::getInstance();
	const GDSScene *gds = engine->getGDSScene();
	switch (scene) {
	case 16: // Repeated refusal to surrender a weapon at the entrance
		return dialog == 43 && gds->getGlobal(101) > 2;
	case 48: // Flowers lead to a second argument instead of an immediate dismissal
		return (dialog == 20 || dialog == 21) && gds->getGlobal(342) == 1;
	case 59: // Arrest after the explosives warning
		return dialog == 3 && (gds->getGlobal(136) == 1 || gds->getGlobal(144) == 1);
	case 65:
		return (dialog == 101 || dialog == 102) && engine->getScene()->useAlternateJakeVoice();
	case 77: // Blade answers the receptionist only when coming from scene 32
		return dialog == 9 && gds->getGlobal(97) == 32;
	case 104: // Continue the narrator's take from dialog 76 when Karyn died
		return dialog == 75 && gds->getGlobal(314) == 1;
	default:
		return false;
	}
}

bool DragonSpeech::play(uint16 scene, uint16 dialog, int action) {
	const SpeechClip *clip;
	const SpeechClip *end;
	if (action < 0) {
		const SpeechClip key = { scene, dialog, "", 0, 0 };
		const bool alternate = useAlternateTake(scene, dialog);
		const SpeechClip *begin = alternate ? kAlternateTakes : kSpeechClips;
		end = begin + (alternate ? ARRAYSIZE(kAlternateTakes) : ARRAYSIZE(kSpeechClips));
		clip = Common::lowerBound(begin, end, key, beforeDialog);
	} else {
		if ((uint)action >= ARRAYSIZE(kLabReportReplies))
			return false;
		clip = &kLabReportReplies[action];
		end = clip + 1;
	}
	if (clip == end || clip->scene != scene || clip->id != dialog || !isAudible(Audio::Mixer::kSpeechSoundType))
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

const char *DragonSpeech::getCaption(uint16 scene, uint16 dialog, const Common::String &text) {
	for (uint i = 0; i < ARRAYSIZE(kSpeechCaptions); ++i) {
		const SpeechCaption &caption = kSpeechCaptions[i];
		if (caption.scene == scene && caption.id == dialog && text == caption.dosText)
			return caption.speechText;
	}
	return nullptr;
}

void DragonSpeech::playCue(const SpeechClip &clip, Audio::Mixer::SoundType type) {
	stop();
	Common::ScopedPtr<Audio::QueuingAudioStream> cue;
	if (!clip.filename[0] || !isAudible(type) || !queueClip(cue, _directory, clip))
		return;
	cue->finish();
	_mixer->playStream(type, &_handle, cue.release(), -1, Audio::Mixer::kMaxChannelVolume,
			0, DisposeAfterUse::YES, type == Audio::Mixer::kSpeechSoundType);
}

void DragonSpeech::onSequenceStart(uint16 scene, uint16 sequence) {
	for (uint i = 0; i < ARRAYSIZE(kMachinePrompts); ++i) {
		const SpeechClip &prompt = kMachinePrompts[i];
		if (prompt.scene == scene && prompt.id == sequence) {
			if (_dialog < 0 || !_mixer->isSoundHandleActive(_handle))
				playCue(prompt, Audio::Mixer::kSpeechSoundType);
			return;
		}
	}
}

void DragonSpeech::update(uint16 scene) {
	// The glasses clink after Karyn's reply, independently of the text timer.
	if (scene == kToastClink.scene && _dialog == kToastClink.id && !_mixer->isSoundHandleActive(_handle))
		playCue(kToastClink, Audio::Mixer::kSFXSoundType);
}

bool DragonSpeech::isPlaying(uint16 dialog) const {
	return _dialog == dialog && isAudible(Audio::Mixer::kSpeechSoundType) && _mixer->isSoundHandleActive(_handle);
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
