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

#include "earthrise/opening.h"

#include "earthrise/figures.h"
#include "earthrise/random.h"
#include "earthrise/resources.h"

#include "audio/audiostream.h"
#include "audio/mixer.h"
#include "common/ptr.h"
#include "common/str.h"
#include "common/system.h"
#include "common/util.h"
#include "graphics/blit.h"

namespace Earthrise {

namespace {

// Frame indices follow the load order on each page.
static const uint kLogoFrames = 5;
static const uint kPresentsIcon = 9 * kLogoFrames;
static const uint kShutterFrames = 9;
static const uint kFigureCount = 3;
static const uint kLetterFrames = 20;
static const char kLetterBanks[] = "ACGILMNORSTUV";

struct SolIntroTitleSpec {
	char bank;
	int16 startX;
	int16 startY;
	int16 targetX;
	int16 targetY;
};

static const SolIntroTitleSpec kSolIntroTitleSpecs[] = {
	{'R', 1, 175, 73, 40},
	{'C', 142, 1, 54, 105},
	{'T', 142, 175, 48, 40},
	{'L', 1, 1, 84, 105},
	{'S', 1, 175, 93, 40},
	{'A', 142, 1, 30, 40},
	{'S', 142, 175, 111, 105},
	{'V', 1, 1, 20, 105},
	{'N', 1, 175, 113, 40},
	{'I', 142, 1, 92, 105},
	{'G', 142, 175, 63, 40},
	{'O', 1, 1, 64, 105},
	{'M', 1, 175, 18, 40},
	{'N', 142, 1, 39, 105},
	{'O', 142, 175, 103, 40},
	{'N', 1, 1, 101, 105},
	{'A', 1, 175, 28, 105},
	{'T', 142, 1, 39, 40},
	{'L', 142, 175, 74, 105},
	{'U', 1, 1, 83, 40}
};

static const int64 kSolIntroRealOne = 1LL << 48;

int64 quantizeReal48(int64 value) {
	if (value == 0)
		return 0;
	const bool negative = value < 0;
	uint64 magnitude = negative ? (uint64)-value : (uint64)value;
	uint bits = 0;
	for (uint64 probe = magnitude; probe != 0; probe >>= 1)
		++bits;
	if (bits > 40) {
		const uint drop = bits - 40;
		const uint64 quotient = magnitude >> drop;
		const uint64 mask = (1ULL << drop) - 1;
		const uint64 remainder = magnitude & mask;
		const uint64 half = 1ULL << (drop - 1);
		uint64 rounded = quotient;
		if (remainder > half || (remainder == half && (quotient & 1)))
			++rounded;
		magnitude = rounded << drop;
	}
	return negative ? -(int64)magnitude : (int64)magnitude;
}

int16 truncateReal48(int64 value) {
	return value >= 0 ? (int16)(value >> 48) :
		(int16)-(int16)(((uint64)-value) >> 48);
}

struct FlyingLetter {
	uint index;
	int64 x;
	int64 y;
	int64 velocityX;
	int64 velocityY;
	uint remaining;
	uint halfFrame;

	void start(uint letter) {
		index = letter;
		const SolIntroTitleSpec &spec = kSolIntroTitleSpecs[index];
		x = spec.startX * kSolIntroRealOne;
		y = spec.startY * kSolIntroRealOne;
		const int dx = spec.targetX - spec.startX;
		const int dy = spec.targetY - spec.startY;
		remaining = MAX(ABS(dx), ABS(dy));
		// Pascal rounds each velocity before adding it once per step.
		velocityX = quantizeReal48(dx * kSolIntroRealOne / remaining);
		velocityY = quantizeReal48(dy * kSolIntroRealOne / remaining);
		halfFrame = 2 * ((remaining / 2) % kLetterFrames + 1);
	}
};

void drawIcon(Common::Array<byte> &frame, const IconData &icon,
		int xPacked, int y) {
	const int imageLeft = xPacked * 2;
	const int left = MAX(0, imageLeft);
	const int right = MIN((int)kScreenWidth, imageLeft + (int)icon.width);
	const int top = MAX(0, y);
	const int bottom = MIN((int)kScreenHeight, y + (int)icon.height);
	if (left >= right || top >= bottom)
		return;
	const uint sourceOffset = (uint)(top - y) * icon.width + (uint)(left - imageLeft);
	const uint destinationOffset = (uint)top * kScreenWidth + (uint)left;
	Graphics::keyBlit(frame.data() + destinationOffset, icon.pixels.data() + sourceOffset,
			kScreenWidth, icon.width, right - left, bottom - top, 1, kFigureTransparent);
}

bool copyRectangle(const Common::Array<byte> &source,
		Common::Array<byte> &destination, int xPacked, int y,
		uint16 widthPacked, uint16 height) {
	if (source.size() != (uint)kScreenWidth * kScreenHeight ||
		destination.size() != source.size())
		return false;
	const int left = MAX(0, xPacked * 2);
	const int right = MIN((int)kScreenWidth, xPacked * 2 + (int)widthPacked * 2);
	const int top = MAX(0, y);
	const int bottom = MIN((int)kScreenHeight, y + (int)height);
	if (left >= right || top >= bottom)
		return true;
	const uint offset = (uint)top * kScreenWidth + (uint)left;
	Graphics::copyBlit(destination.data() + offset, source.data() + offset,
			kScreenWidth, kScreenWidth, right - left, bottom - top, 1);
	return true;
}

bool loadIntroIcon(const ResourceManager &resources, const Common::String &name,
		Common::Array<IconData> &icons) {
	IconData icon;
	if (!resources.loadIcon("VOLUMED", name, icon))
		return false;
	icons.push_back(Common::move(icon));
	return true;
}

bool loadPageIcons(const ResourceManager &resources, byte page,
		Common::Array<IconData> &icons) {
	if (page == 1) {
		icons.reserve(kPresentsIcon + 1);
		for (uint row = 1; row <= 9; ++row) {
			for (uint frame = 1; frame <= kLogoFrames; ++frame) {
				if (!loadIntroIcon(resources,
					Common::String::format("A%u%u", row, frame), icons))
					return false;
			}
		}
		return loadIntroIcon(resources, "R1P1", icons);
	}
	if (page == 2) {
		icons.reserve(kShutterFrames + 3);
		for (uint frame = 1; frame <= kShutterFrames; ++frame)
			if (!loadIntroIcon(resources,
				Common::String::format("R2S%u", frame), icons))
				return false;
		for (uint frame = 1; frame <= 3; ++frame)
			if (!loadIntroIcon(resources,
				Common::String::format("R2P%u", frame), icons))
				return false;
		return true;
	}
	if (page == 3) {
		icons.reserve(kFigureCount + (ARRAYSIZE(kLetterBanks) - 1) * kLetterFrames);
		for (uint frame = 1; frame <= kFigureCount; ++frame)
			if (!loadIntroIcon(resources,
				Common::String::format("DFIG%u", frame), icons))
				return false;
		for (uint bank = 0; kLetterBanks[bank]; ++bank) {
			for (uint frame = 1; frame <= kLetterFrames; ++frame) {
				if (!loadIntroIcon(resources,
					Common::String::format("D%c%u", kLetterBanks[bank], frame), icons))
					return false;
			}
		}
		return true;
	}
	return false;
}

void showFrame(OSystem &system, const Common::Array<byte> &frame) {
	system.copyRectToScreen(frame.data(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
	system.updateScreen();
}

class IntroPlayer {
public:
	IntroPlayer(OSystem &system, Common::Array<byte> &live)
		: _system(system), _live(live), _pendingKey(false), _result(kOpeningFailed) {}

	OpeningResult play(byte page, uint32 seed, const ResourceManager &resources,
			Audio::Mixer *mixer, Audio::SoundHandle &handle, const SoundCueLibrary &cues,
			SoundOutputMode mode, bool &skipped);

private:
	OSystem &_system;
	Common::Array<byte> &_live;
	RoomData _origin;
	Common::Array<IconData> _icons;
	Common::Array<byte> _scratch;
	bool _pendingKey;
	OpeningResult _result;

	bool poll(bool discard = false);
	bool drain() { return poll() && poll(true); }
	bool checkSkip();
	bool waitUntil(uint32 deadline);
	bool hold(uint32 ms) { return waitUntil(_system.getMillis() + ms); }
	bool holdStillFrame(uint32 ms);
	bool present();
	bool commit(uint icon, int xPacked, int y);
	bool drawWithPriority(uint icon, int xPacked, int y, byte depth,
			uint widthPacked, uint height, int inset = 0);
	bool reveal(uint32 seed);
	bool playLogo();
	bool playShutter(uint32 seed);
	bool playTitle(uint32 seed);
	bool raiseFigure(uint icon, int xPacked, int y, int endY, uint widthPacked, uint height);
	bool flyLetters();
	bool advanceLetter(FlyingLetter &letter, uint firstIcon);
	bool finishTitle(const uint firstIcon[]);
};

OpeningResult IntroPlayer::play(byte page, uint32 seed, const ResourceManager &resources,
		Audio::Mixer *mixer, Audio::SoundHandle &handle, const SoundCueLibrary &cues,
		SoundOutputMode mode, bool &skipped) {
	// SOL drains the keyboard before loading the shutter, after loading
	// the logo, and inside the title sequence after its reveal.
	if (page == 2 && !poll(true))
		return kOpeningQuit;
	if (!resources.loadRoom("VOLUMED", Common::String::format("ROOM%u", page), _origin) ||
			_origin.pixels.size() != _live.size() || !loadPageIcons(resources, page, _icons))
		return kOpeningFailed;
	_scratch.resize(_live.size());

	if (page == 1) {
		if (!poll(true))
			return kOpeningQuit;
		Common::ScopedPtr<Audio::AudioStream> stream;
		{
			SoundSequencer winter;
			if (!winter.start(cues, kSoundCueWinter, mode))
				return kOpeningFailed;
			stream.reset(makeSoundStream(winter.timeline(), 22050));
		}
		if (!stream || !reveal(seed))
			return _result;
		if (mixer) {
			mixer->stopHandle(handle);
			mixer->playStream(Audio::Mixer::kSFXSoundType, &handle, stream.release());
		}
	}

	if (page == 3) {
		if (!playTitle(seed))
			return _result;
	} else if (!(page == 1 ? playLogo() : playShutter(seed))) {
		skipped = true;
		return _result;
	}

	// DOS pauses between pages. On the final title let WINTER finish,
	// bounding the wait in case the audio device stopped servicing it.
	const uint32 deadline = _system.getMillis() + (page == 3 ? 1000 : 1400);
	while (!_pendingKey && (int32)(deadline - _system.getMillis()) > 0) {
		if (page == 3 && (skipped || !mixer || !mixer->isSoundHandleActive(handle)))
			break;
		if (!hold(10))
			return _result;
	}
	skipped |= _pendingKey;
	return drain() ? kOpeningCompleted : _result;
}

bool IntroPlayer::poll(bool discard) {
	if (discard)
		_pendingKey = false;
	Common::Event event;
	while (_system.getEventManager()->pollEvent(event)) {
		if (event.type == Common::EVENT_QUIT || event.type == Common::EVENT_RETURN_TO_LAUNCHER) {
			_result = kOpeningQuit;
			return false;
		}
		if (!discard && (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START))
			_pendingKey = true;
	}
	return true;
}

bool IntroPlayer::checkSkip() {
	if (_pendingKey)
		_result = kOpeningCompleted; // Skipping the page continues with the next reveal.
	return !_pendingKey;
}

bool IntroPlayer::waitUntil(uint32 deadline) {
	while (poll()) {
		const int32 remaining = (int32)(deadline - _system.getMillis());
		if (remaining <= 0)
			return poll();
		_system.delayMillis(MIN<int32>(10, remaining));
	}
	return false;
}

bool IntroPlayer::holdStillFrame(uint32 ms) {
	// A delay with no drawing still services events on entry and again
	// when the hold begins. Skip checks are specific to each page.
	return poll() && poll() && hold(ms);
}

bool IntroPlayer::present() {
	// Budget the DOS drawing time separately from the explicit delays.
	const uint32 deadline = _system.getMillis() + 10;
	showFrame(_system, _live);
	return waitUntil(deadline);
}

bool IntroPlayer::commit(uint icon, int xPacked, int y) {
	if (!poll())
		return false;
	drawIcon(_origin.pixels, _icons[icon], xPacked, y);
	return poll();
}

bool IntroPlayer::drawWithPriority(uint icon, int xPacked, int y, byte depth,
		uint widthPacked, uint height, int inset) {
	// Only the update rectangle is copied back. A sprite can extend beyond it.
	const int left = xPacked - inset;
	const int top = y - inset;
	return copyRectangle(_origin.pixels, _scratch, left, top, widthPacked, height) &&
			compositeFigure3D(_origin, _icons[icon], xPacked, y, depth, _scratch) &&
			copyRectangle(_scratch, _live, left, top, widthPacked, height) && present();
}

bool IntroPlayer::reveal(uint32 seed) {
	// SOL shuffles the 20 by 20 grid in column order. Spread the 400
	// tiles across 25 frames, each with a 16 ms presentation budget.
	uint16 tiles[20 * 20];
	for (uint i = 0; i < ARRAYSIZE(tiles); ++i)
		tiles[i] = i;
	for (uint i = 0; i < 800; ++i) {
		const uint left = turboRandom(seed, ARRAYSIZE(tiles));
		const uint right = turboRandom(seed, ARRAYSIZE(tiles));
		SWAP(tiles[left], tiles[right]);
	}
	uint32 deadline = 0;
	for (uint i = 0; i < ARRAYSIZE(tiles); i += 16) {
		if (!poll())
			return false;
		if (i == 0)
			deadline = _system.getMillis();
		for (uint j = i; j < i + 16; ++j) {
			const int xPacked = tiles[j] / 20 * 8;
			const int y = tiles[j] % 20 * 10;
			if (!copyRectangle(_origin.pixels, _live, xPacked, y, 8, 10) || !poll())
				return false;
		}
		showFrame(_system, _live);
		deadline += 16;
		if (!waitUntil(deadline))
			return false;
	}
	return true;
}

bool IntroPlayer::playLogo() {
	static const int16 kLogoRowPositions[9][2] = {
		{21, 125}, {32, 134}, {50, 129}, {60, 135}, {78, 136},
		{91, 137}, {106, 129}, {117, 136}, {134, 126}
	};

	// Each row finishes all five frames before the next skip check.
	for (uint row = 0; row < ARRAYSIZE(kLogoRowPositions); ++row) {
		const int xPacked = kLogoRowPositions[row][0];
		const int y = kLogoRowPositions[row][1];
		for (uint frame = 0; frame < kLogoFrames; ++frame) {
			if (!poll() || (frame == 0 && !checkSkip()))
				return false;
			drawIcon(_live, _icons[row * kLogoFrames + frame], xPacked, y);
			if (!present() || !hold(50))
				return false;
		}
		if (!commit((row + 1) * kLogoFrames - 1, xPacked, y))
			return false;
	}

	// The separate skip check before PRESENTS has no frame or delay.
	if (!poll() || !checkSkip() || !poll())
		return false;
	for (int xPacked = 1; xPacked <= 98; ++xPacked) {
		if (!poll() || !drawWithPriority(kPresentsIcon, xPacked, 146, 7, 46, 12, 1) ||
				!checkSkip() || !hold(10))
			return false;
	}
	for (int y = 147; y <= 170; ++y) {
		if (!poll() || !drawWithPriority(kPresentsIcon, 98, y, 7, 46, 12, 1) ||
				!checkSkip() || !hold(10))
			return false;
	}
	return true;
}

bool IntroPlayer::playShutter(uint32 seed) {
	if (!commit(0, 114, 89) || !reveal(seed) || !holdStillFrame(300) || !checkSkip())
		return false;
	for (uint frame = 0; frame < kShutterFrames; ++frame) {
		if (!poll())
			return false;
		drawIcon(_live, _icons[frame], 114, 89);
		if (!present() || !hold(100) || !checkSkip())
			return false;
	}
	if (!commit(kShutterFrames - 1, 114, 89))
		return false;

	// The R2P images follow the shutter frames. R2P3 takes over at the
	// top of the rise and shares each closing frame on the way down.
	const uint kFallingObject = kShutterFrames + 2;
	for (int y = 95; y >= 71; --y) {
		const uint icon = y > 80 ? kShutterFrames + y % 2 : kFallingObject;
		if (!poll() || !drawWithPriority(icon, 124, y, 9, 9, 11) ||
				!hold(ABS(85 - y) * 8 + 20) || !checkSkip())
			return false;
	}
	for (int y = 71; y <= 151; ++y) {
		if (!poll())
			return false;
		const int shutter = 109 - y;
		if (shutter >= 0 && shutter < (int)kShutterFrames)
			drawIcon(_live, _icons[shutter], 114, 89);
		if (!drawWithPriority(kFallingObject, 124, y, 6, 9, 11) ||
				!hold((151 - y) * 2 + 5) || !checkSkip())
			return false;
	}
	return drain();
}

bool IntroPlayer::raiseFigure(uint icon, int xPacked, int y, int endY, uint widthPacked, uint height) {
	for (; y >= endY; --y) {
		if (!poll() || !drawWithPriority(icon, xPacked, y, 8, widthPacked, height))
			return false;
	}
	return commit(icon, xPacked, endY);
}

bool IntroPlayer::advanceLetter(FlyingLetter &letter, uint firstIcon) {
	const SolIntroTitleSpec &spec = kSolIntroTitleSpecs[letter.index];
	letter.x = quantizeReal48(letter.x + letter.velocityX);
	letter.y = quantizeReal48(letter.y + letter.velocityY);
	// The rotation moves backwards by exactly half a frame per update.
	if (--letter.halfFrame == 1)
		letter.halfFrame = 2 * kLetterFrames + 1;
	const bool landed = --letter.remaining == 0;
	const int xPacked = landed ? spec.targetX : truncateReal48(letter.x);
	const int y = landed ? spec.targetY : truncateReal48(letter.y);
	const uint frame = landed ? 1 : letter.halfFrame / 2;
	const IconData &icon = _icons[firstIcon + frame - 1];

	if (!copyRectangle(_origin.pixels, _scratch, xPacked - 1, y - 1, 20, 26))
		return false;
	drawIcon(_scratch, icon, xPacked, y);
	if (landed)
		drawIcon(_origin.pixels, icon, xPacked, y);
	return copyRectangle(_scratch, _live, xPacked - 1, y - 1, 20, 26) && poll();
}

bool IntroPlayer::finishTitle(const uint firstIcon[]) {
	// Skipping the flight still assembles the title and raises DFIG3.
	if (!poll())
		return false;
	memcpy(_live.data(), _origin.pixels.data(), _live.size());
	if (!poll())
		return false;
	for (uint i = 0; i < ARRAYSIZE(kSolIntroTitleSpecs); ++i) {
		const SolIntroTitleSpec &spec = kSolIntroTitleSpecs[i];
		drawIcon(_live, _icons[firstIcon[i]], spec.targetX, spec.targetY);
		if (!poll())
			return false;
	}
	showFrame(_system, _live);
	return true;
}

bool IntroPlayer::flyLetters() {
	const uint kLetterCount = ARRAYSIZE(kSolIntroTitleSpecs);
	uint firstIcon[kLetterCount];
	for (uint i = 0; i < kLetterCount; ++i) {
		const char *bank = strchr(kLetterBanks, kSolIntroTitleSpecs[i].bank);
		if (!bank)
			return false;
		firstIcon[i] = kFigureCount + (bank - kLetterBanks) * kLetterFrames;
	}

	// Host pacing budgets 9 ms per letter update. Finish both moving
	// letters before presenting or honoring a skip. Limit catch-up to
	// two presentation intervals after a slow frame.
	const uint kUpdateMs = 9;
	const uint kFrameMs = 2 * kUpdateMs;
	FlyingLetter active[2] = {};
	uint next = 0;
	uint landed = 0;
	uint32 deadline = 0;
	while (landed < kLetterCount) {
		if (!poll())
			return false;
		if (next == 0)
			deadline = _system.getMillis();
		const uint32 start = _system.getMillis();
		for (;;) {
			uint elapsed = 0;
			do {
				for (uint slot = 0; slot < ARRAYSIZE(active); ++slot) {
					FlyingLetter &letter = active[slot];
					if (!letter.remaining) {
						if (next == kLetterCount)
							continue;
						letter.start(next++);
					}
					if (!advanceLetter(letter, firstIcon[letter.index]))
						return false;
					if (!letter.remaining)
						++landed;
					elapsed += kUpdateMs;
				}
			} while (!_pendingKey && elapsed < kFrameMs && landed < kLetterCount);
			deadline += elapsed;
			const uint32 now = _system.getMillis();
			if (_pendingKey || landed == kLetterCount || (int32)(deadline - now) > 0 ||
					now - start >= 2 * kFrameMs)
				break;
		}
		showFrame(_system, _live);
		const uint32 now = _system.getMillis();
		if (now - start >= 2 * kFrameMs)
			deadline = now + kFrameMs;
		if (!poll())
			return false;
		if (_pendingKey)
			return finishTitle(firstIcon);
		if (!waitUntil(deadline))
			return false;
	}
	return true;
}

bool IntroPlayer::playTitle(uint32 seed) {
	if (!reveal(seed) || !drain())
		return false;
	if (!raiseFigure(0, 1, 25, 13, 152, 11) || !raiseFigure(1, 26, 91, 79, 96, 11))
		return false;
	if (!flyLetters() || !raiseFigure(2, 35, 153, 142, 76, 10))
		return false;
	return holdStillFrame(2500);
}

} // End of anonymous namespace

OpeningResult runSolIntro(OSystem &system, ResourceManager &resources,
		Audio::Mixer *mixer, Audio::SoundHandle &handle, const SoundCueLibrary &cues,
		SoundOutputMode mode, uint32 seed, Common::Array<byte> &finalFrame) {
	finalFrame.clear();
	// Each page reveals itself over the last displayed frame.
	Common::Array<byte> live(kScreenWidth * kScreenHeight, canonicalBlack(resources.graphicsProfile()));
	showFrame(system, live);
	OpeningResult result = kOpeningCompleted;
	bool skipped = false;
	for (byte page = 1; page <= 3 && result == kOpeningCompleted; ++page) {
		IntroPlayer player(system, live);
		result = player.play(page, seed, resources, mixer, handle, cues, mode, skipped);
	}
	if (mixer)
		mixer->stopHandle(handle);
	if (result == kOpeningCompleted)
		finalFrame.swap(live);
	return result;
}

} // End of namespace Earthrise
