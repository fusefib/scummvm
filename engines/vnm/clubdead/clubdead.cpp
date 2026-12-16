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

#include "vnm/clubdead/clubdead.h"
#include "vnm/clubdead/scn.h"
#include "audio/audiostream.h"
#include "audio/decoders/aiff.h"
#include "audio/decoders/raw.h"
#include "common/archive.h"
#include "common/events.h"
#include "common/file.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "graphics/paletteman.h"

namespace VNM {

namespace ClubDead {

ClubDeadEngine::ClubDeadEngine(OSystem *system, bool mac)
	: Engine(system), _mac(mac), _volume(mac ? 75 : 50),
	_screen(*system, _catalog, _art, mac ? kMac : kSVGA), _rng("clubdead"),
	_atCheckpoint(false), _restored(false), _lastSlot(0), _journalPage(0),
	_waitStart(0), _waitStep(-1) {
}

bool ClubDeadEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsReturnToLauncher || feature == kSupportsLoadingDuringRuntime ||
			feature == kSupportsSavingDuringRuntime;
}

static bool advance(const Common::Event &event) {
	return event.type == Common::EVENT_LBUTTONDOWN ||
			(event.type == Common::EVENT_KEYDOWN && !event.kbdRepeat);
}

bool ClubDeadEngine::disclaimer() {
	Common::File image, palette;
	Graphic notice = {};
	if (!image.open("DISCLAIM.CLF") || !palette.open("DISCLAIM.SCL") ||
			notice.readRaster(image, false) || notice.readPalette(palette))
		return false;
	notice.hasPalette = true;
	if (!_screen.movieFrame(notice, 0, 0, false, false))
		return false;

	while (!shouldQuit()) {
		_screen.present();
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			if (advance(event))
				return true;
		}
		_system->delayMillis(10);
	}
	return true;
}

bool ClubDeadEngine::newGame() {
	Common::File scenario;
	for (uint i = 0; i < kOptionCount; ++i)
		_options[i] = true;
	// Don't let Save silently overwrite the previous game's slot after New.
	_lastSlot = 0;
	_promptSave = true;
	_journalPage = 0;
	_waitStep = -1;
	return scenario.open("_DEFAULT.SAV") && _scenario.read(scenario, _mac);
}

bool ClubDeadEngine::readRoom() {
	uint16 root[6];
	return newGame() && _catalog.open(SearchMan.createReadStreamForMember("RESOURCE.DTA")) &&
			_art.open(SearchMan.createReadStreamForMember(readPath(_catalog, 0))) &&
			_scenes.open(SearchMan.createReadStreamForMember(readPath(_catalog, 4))) &&
			readWords(_catalog, 6, root, ARRAYSIZE(root)) &&
			readWords(_catalog, root[2], _nav, ARRAYSIZE(_nav)) &&
			readWords(_catalog, root[3], _tools, ARRAYSIZE(_tools)) &&
			readWords(_catalog, root[5], _clock, ARRAYSIZE(_clock)) &&
			readWords(_catalog, _nav[3], _room, ARRAYSIZE(_room)) &&
			readWords(_catalog, _room[4], _player, ARRAYSIZE(_player)) &&
			_sounds.open(SearchMan.createReadStreamForMember(readPath(_catalog, _room[2])));
}

byte ClubDeadEngine::channelVolume() const {
	// Scale our own channels instead of changing the system volume.
	return _volume * Audio::Mixer::kMaxChannelVolume / 100;
}

bool ClubDeadEngine::playSound(uint16 id, Audio::SoundHandle *handle, Audio::Mixer::SoundType type) {
	Common::SeekableReadStream *data = _sounds.readResource(id);
	if (!data)
		return false;
	Audio::AudioStream *sound = Audio::makeAIFFStream(data, DisposeAfterUse::YES);
	if (!sound)
		return false;
	_mixer->playStream(type, handle, sound, -1, channelVolume());
	return true;
}

bool ClubDeadEngine::playEffect(uint16 id) {
	return !_options[kGameEffects] || playSound(id, nullptr);
}

bool ClubDeadEngine::readRoomSounds() {
	return readWords(_catalog, _room[5], _ambientSounds, ARRAYSIZE(_ambientSounds)) &&
			_ambientSounds[0] == ARRAYSIZE(_ambientSounds) - 1;
}

bool ClubDeadEngine::playAmbience() {
	return !_options[_scenario.inLift ? kLiftMusic : kGameMusic] || _mixer->isSoundHandleActive(_ambience) ||
			playSound(_ambientSounds[_rng.getRandomNumberRng(1, _ambientSounds[0])], &_ambience);
}

bool ClubDeadEngine::updateRoom() {
	return playAmbience() && updateClock();
}

bool ClubDeadEngine::drawTools(uint tool, bool locked) {
	const Action actions[] = {kDisk, kJournal, kMail, kGuide, kMainHelp, kBag, kChips};
	for (uint i = 0; i < ARRAYSIZE(actions); ++i) {
		const bool dim = locked || (actions[i] == kJournal && !_scenario.hintsEnabled) || (tool && tool == actions[i]);
		const uint16 button = _tools[10 + i];
		if (!_screen.button(button, actions[i], 0, dim))
			return false;
		if (actions[i] == kMail && !dim && _scenario.messages.empty()) {
			// Keep the normal button underneath the dim picture. Mail
			// can arrive while the room or another tool is still open.
			_screen.enableButton(kMail, false);
			if (!_screen.button(button, kNone, 0, true))
				return false;
		}
	}
	// The digits show through the transparent face of the clock.
	_clockBack.copyFrom(_screen.canvas().getSubArea(Common::Rect(104, 84)));
	return _screen.button(_clock[3], locked ? kNone : kWait) && drawClock();
}

static uint elapsedMinutes(uint hhmm) {
	return (hhmm / 100) * 60 + hhmm % 100;
}

static bool selectRoom(Common::SeekableReadStream &in, uint32 elapsed, uint16 &still, uint16 &routes) {
	const uint count = in.readUint16BE();
	for (uint i = 0; i < count; ++i) {
		// The Pods have timed sets of artwork and exits. Both endpoints
		// include the specified minute, measured from the start of play.
		bool match = count == 1;
		const uint windows = match ? 0 : in.readUint16BE();
		for (uint j = 0; j < windows; ++j) {
			const uint start = elapsedMinutes(in.readUint16BE());
			const uint end = in.readUint16BE();
			// WORKAROUND: Both Pods rooms run out of pictures after
			// 6,039 minutes. Keep their final 0000-9999 entry open.
			if (elapsed >= start && (end == 9999 || elapsed <= elapsedMinutes(end)))
				match = true;
		}
		still = in.readUint16BE();
		routes = in.readUint16BE();
		if (in.err() || in.eos())
			return false;
		if (match)
			return true;
	}
	return false;
}

bool ClubDeadEngine::roomResources(const Scenario &state, uint16 &still, uint16 &exits) {
	uint16 locations[42], descriptor;
	if (!readWords(_catalog, _room[3], locations, ARRAYSIZE(locations)) ||
			locations[0] != 41 || state.location >= locations[0] ||
			!readWords(_catalog, locations[1 + state.location], &descriptor, 1) || !descriptor)
		return false;

	Common::ScopedPtr<Common::SeekableReadStream> selector(_catalog.readResource(descriptor));
	return selector && selectRoom(*selector, state.elapsedAtEntry, still, exits);
}

bool ClubDeadEngine::drawRoom(uint tool) {
	uint16 still, exits;
	if (!roomResources(_scenario, still, exits))
		return false;
	_screen.clear();
	if (!_screen.still(still))
		return false;
	Common::ScopedPtr<Common::SeekableReadStream> routes(_catalog.readResource(exits));
	if (!routes || routes->size() < 2)
		return false;
	const uint count = routes->readUint16BE();
	if (routes->size() != 2 + count * 4)
		return false;
	for (uint i = 0; i < count; ++i) {
		const uint16 control = routes->readUint16BE();
		const uint16 destination = routes->readUint16BE();
		if (destination >= ARRAYSIZE(_scenario.available))
			return false;
		// Floor access controls the lift panel. Even after the last
		// deadline Sam can still leave the room and enter the lift.
		if (!_screen.button(control, kRoute + destination))
			return false;
	}
	return !routes->err() && !routes->eos() && drawTools(tool, _scenario.dead || _scenario.clip == kMedlabFilm);
}

bool ClubDeadEngine::playButtons(uint mode) {
	// Stop blanks the picture and latches the Pause button on both discs.
	return _screen.button(_player[11], kPlay, 0, mode == kPlay) &&
			_screen.button(_player[12], kPause, 0, mode == kStop) &&
			_screen.button(_player[14], kRewind, 0, mode == kRewind) &&
			_screen.button(_player[15], kForward, 0, mode == kForward);
}

bool ClubDeadEngine::transport() {
	return _screen.still(_player[7], true) && _screen.still(_player[8], true) &&
			_screen.button(_player[9], kClose) && _screen.button(_player[10], kRestart) &&
			playButtons(kPlay) && _screen.button(_player[13], kStop) &&
			_screen.slider(0, _player[16], true);
}

static SCNReader::Result readFrame(SCNReader &reader, Common::File &file, Graphic &frame,
		Audio::QueuingAudioStream &sound, bool mac) {
	uint32 offset;
	const SCNReader::Result result = reader.nextFrame(file, frame, offset);
	if (result != SCNReader::kFrame)
		return result;

	const uint size = reader.rate() / reader.fps();
	if (!file.seek(offset))
		return SCNReader::kError;
	byte *samples = (byte *)malloc(size);
	if (!samples || file.read(samples, size) != size) {
		free(samples);
		return SCNReader::kError;
	}
	sound.queueBuffer(samples, size, DisposeAfterUse::YES, mac ? Audio::FLAG_UNSIGNED : 0);
	return SCNReader::kFrame;
}

bool ClubDeadEngine::filmInput(Film type, uint mode, bool &skipPressed, uint last, uint &target, uint &action) {
	action = kNone;
	Common::Event event;
	while (!action && _eventMan->pollEvent(event)) {
		if (type == kCredits) {
			// Ignore the release of Escape used to dismiss E1.
			if (advance(event))
				skipPressed = true;
			if (skipPressed && (event.type == Common::EVENT_KEYUP || event.type == Common::EVENT_LBUTTONUP))
				action = kClose;
		} else if (type == kTitle) {
			if (advance(event))
				action = kClose;
		} else if (last && _screen.dragSlider(event, last, target)) {
			action = event.type == Common::EVENT_LBUTTONUP ? kPlay : kSeek;
		} else if (mode == kStop && type == kConversation && !_scenario.dead) {
			// Stop releases the Mac menu keys. Pause and EOF keep them
			// with the player, even though the picture has stopped moving.
			if (!toolInput(event, action))
				return false;
		} else {
			action = roomInput(event);
		}
	}
	return true;
}

bool ClubDeadEngine::playFilm(Screen &screen, const Common::Path &name, Film type, uint &action,
		Common::Point pos) {
	Common::File file;
	SCNReader reader;
	Graphic frame;
	if (name.empty() || !file.open(name) || !reader.open(file, frame, _mac))
		return false;

	const bool controls = type == kConversation || type == kEnding;
	if (type == kTitle) {
		Graphics::Surface &canvas = screen.canvas();
		canvas.fillRect(Common::Rect(canvas.w, canvas.h), 158);
		pos.x = _mac ? (canvas.w - frame.width) / 2 : 0;
		pos.y = _mac ? (canvas.h - frame.height) / 2 : 0;
	} else if (controls) {
		pos = Common::Point(_player[2], _player[3]);
	}

	// The Mac player borrows the palette until the movie closes. Sparse
	// room palettes leave some colors untouched, including 158 on floor 17.
	byte savedPalette[256 * 3];
	if (_mac)
		_system->getPaletteManager()->grabPalette(savedPalette, 0, 256);

	if (controls && !transport())
		return false;

	Audio::SoundHandle handle;
	Common::ScopedPtr<Audio::QueuingAudioStream> sound;
	SCNReader::Result next = SCNReader::kEnd;
	uint mode = kPlay;
	uint32 position = 0;
	uint32 start = 0;
	uint32 count = 0;
	uint32 pauseTime = 0;
	uint snapshot = 0;
	bool skipPressed = false;
	bool valid = true;
	while (!shouldQuit()) {
		uint target = 0;
		const uint last = controls && reader.snapshotCount() ? reader.last() : 0;
		if (!filmInput(type, mode, skipPressed, last, target, action)) {
			valid = false;
			break;
		}
		if (action == kClose || action >= kBag || (type == kMessage && action))
			break;

		const uint previous = mode;
		const uint32 now = getTotalPlayTime();
		if (action == kRestart || (mode == kStop && action == kPlay)) {
			position = 0;
			reader.rewind();
			mode = kPlay;
		} else if (action == kStop && mode != kStop) {
			mode = kStop;
			screen.canvas().fillRect(Common::Rect(pos.x, pos.y, pos.x + frame.width, pos.y + frame.height), 158);
		} else if ((action == kForward || action == kRewind) && action != mode && reader.snapshotCount()) {
			mode = action;
			if (previous == kStop)
				position = 0;
			snapshot = position / reader.spacing();
			if (mode == kForward && position % reader.spacing())
				++snapshot;
			snapshot = MIN(snapshot, reader.snapshotCount() - 1);
			start = now;
			count = 0;
		} else if (action == kSeek) {
			mode = kSeek;
			// The thumb follows the mouse. Only the preview snaps to the
			// nearest seek picture, with a tie going to the earlier one.
			const uint step = reader.spacing();
			snapshot = target == reader.last() ? reader.snapshotCount() - 1 :
					MIN((target + (step - 1) / 2) / step, reader.snapshotCount() - 1);
		} else if (mode == kSeek && position + 1 == reader.last() && action == kPlay) {
			mode = kHold;
		} else if (mode != kHold && (action == kPause || action == kPlay)) {
			mode = action == kPlay || previous == kPause ? kPlay : kPause;
			if (sound && previous != mode) {
				_mixer->pauseHandle(handle, mode == kPause);
				if (mode == kPause)
					pauseTime = now;
				else
					start += now - pauseTime;
			}
		}

		if (action == kRestart || (mode != previous && mode != kPause && mode != kPlay)) {
			_mixer->stopHandle(handle);
			sound.reset();
		}
		if (mode == kPlay && !sound) {
			sound.reset(Audio::makeQueuingAudioStream(reader.rate(), false));
			next = readFrame(reader, file, frame, *sound, _mac);
			if (next != SCNReader::kFrame)
				return false;
			_mixer->playStream(Audio::Mixer::kSpeechSoundType, &handle, sound.get(), -1,
					channelVolume(), 0, DisposeAfterUse::NO);
			start = now;
			count = 0;
		}

		// Both scan directions run the silent preview track at 3 fps.
		const bool scan = mode == kForward || mode == kRewind;
		if (action == kSeek || (scan && !isPaused() && (now - start) * 3 >= count * 1000)) {
			if (mode == kSeek && !snapshot) {
				// A direct seek to zero uses the first main picture.
				uint32 offset;
				reader.rewind();
				if (reader.nextFrame(file, frame, offset) != SCNReader::kFrame)
					return false;
				reader.rewind();
				position = 0;
			} else if (!reader.snapshot(file, frame, snapshot, position)) {
				return false;
			}
			valid = screen.movieFrame(frame, pos.x, pos.y, false, false);
			if (scan) {
				screen.progress(position, reader.last());
				++count;
				if (mode == kForward) {
					if (++snapshot == reader.snapshotCount())
						mode = kHold;
				} else if (snapshot) {
					--snapshot;
				} else {
					mode = kPause;
				}
			}
		} else if (mode == kPlay && !isPaused() && (now - start) * reader.fps() >= count * 1000) {
			if (next == SCNReader::kEnd) {
				if (!_mixer->isSoundHandleActive(handle) || sound->endOfData()) {
					if (!controls)
						break;
					mode = kHold;
				}
			} else {
				// If the mixer ran dry, the silence during the stall doesn't
				// count towards playback. Audio through this frame was queued.
				const uint32 queued = (count + 1) * 1000 / reader.fps();
				if (now - start > queued && sound->endOfData())
					start = now - queued;

				// Queue the next interval while the current picture is visible.
				valid = screen.movieFrame(frame, pos.x, pos.y, false, false);
				if (count)
					++position;
				if (controls)
					screen.progress(position, reader.last());
				++count;
				next = readFrame(reader, file, frame, *sound, _mac);
				if (next == SCNReader::kEnd)
					sound->finish();
			}
		}
		if (previous != mode && !playButtons(mode))
			valid = false;
		if (!valid || next == SCNReader::kError)
			break;
		if ((type == kMessage && !updateRoom()) || (controls && !updateClock())) {
			valid = false;
			break;
		}
		screen.present();
		_system->delayMillis(5);
	}
	_mixer->stopHandle(handle);

	if (_mac)
		_system->getPaletteManager()->setPalette(savedPalette, 0, 256);
	return valid && next != SCNReader::kError;
}

bool ClubDeadEngine::useTool(uint &action) {
	if (action != kMainHelp && action != kDisk && !playAmbience())
		return false;

	Audio::SoundHandle voice;
	bool ok;
	switch (action) {
	case kGuide:
		ok = playEffect(_toolSounds[1]) && guide(voice, action);
		break;
	case kDisk:
	case kMainHelp:
		_mixer->stopHandle(_ambience);
		if (action == kDisk) {
			if (_waitStep >= 0)
				finishWait();
			_atCheckpoint = true;
			ok = captureThumbnail(_diskThumbnail) && playEffect(_toolSounds[3]) && diskAccess();
			_atCheckpoint = false;
			_diskThumbnail.free();
		} else {
			ok = playEffect(_toolSounds[4]) && mainHelp(voice);
		}
		_mixer->stopHandle(_ambience);
		action = kClose;
		break;
	case kBag:
		ok = playEffect(_toolSounds[5]) && inventory(voice, action);
		break;
	case kChips:
		ok = playEffect(_toolSounds[2]) && chipman(voice, action);
		break;
	case kJournal:
		ok = playEffect(_toolSounds[7]) && journal(voice, action);
		CursorMan.setDefaultArrowCursor();
		break;
	case kMail:
		ok = playEffect(_toolSounds[6]) && mail(voice, action);
		break;
	default:
		return false;
	}
	_mixer->stopHandle(voice);
	return ok;
}

Common::Error ClubDeadEngine::run() {
	initGraphics(640, 480);
	CursorMan.showMouse(false);
	if (!disclaimer())
		return Common::Error(Common::kReadingFailed, "DISCLAIM.CLF / DISCLAIM.SCL");
	if (shouldQuit())
		return Common::kNoError;

	uint action = kNone;
	// DOS switches to VGA for TITL only. The Macintosh centers it.
	if (!_mac)
		initGraphics(320, 200);
	{
		Screen title(*_system, _catalog, _art, _mac ? kMac : kVGA);
		if (!playFilm(title, "TITL.SCN", kTitle, action))
			return Common::Error(Common::kReadingFailed, "TITL.SCN");
	}
	if (shouldQuit())
		return Common::kNoError;
	if (!_mac)
		initGraphics(640, 480);
	CursorMan.setDefaultArrowCursor();
	CursorMan.showMouse(true);
	if (!readRoom() || !readRoomSounds() || !_clockFont.open(_catalog, _mac, 4, 1769) ||
			!readWords(_catalog, _tools[17], _toolSounds, ARRAYSIZE(_toolSounds)) ||
			_toolSounds[0] != ARRAYSIZE(_toolSounds) - 1)
		return Common::kReadingFailed;

	bool playEncounter = true;
	while (!shouldQuit()) {
		if (_restored) {
			_restored = false;
			playEncounter = true;
		}
		if (_scenario.dead && (!playEncounter || _scenario.clip < 0)) {
			if (!death(action))
				return Common::kReadingFailed;
			_atCheckpoint = false;
			if (_restored)
				continue;
			if (action != kRestart || shouldQuit())
				break;
			if (!newGame())
				return Common::kReadingFailed;
			playEncounter = true;
		}
		if (_scenario.inLift) {
			const bool ok = elevator();
			_mixer->stopHandle(_ambience);
			if (!ok || !readRoomSounds())
				return Common::kReadingFailed;
			if (!shouldQuit() && !_restored && !_scenario.dead)
				_scenario.enter(_scenario.location);
			continue;
		}
		if (!drawRoom())
			return Common::kReadingFailed;
		action = kNone;
		// Disk Access remembers the encounter even after the player
		// closes. Only entering the room or loading a save starts it.
		if (playEncounter && _scenario.clip >= 0) {
			const bool toMedlab = _scenario.clip == kMedlabFilm;
			const Common::Path scene = readPath(_scenes, _scenario.clip);
			if (!playFilm(_screen, scene, kConversation, action))
				return Common::Error(Common::kReadingFailed, scene.toString());
			if (_restored)
				continue;
			// Closing 71 or using the crest sends Sam straight to the
			// lab. There is no intervening lift ride.
			if (toMedlab && !shouldQuit()) {
				_scenario.enter(36);
				continue;
			}
		} else {
			// A conversation owns the sound until its player is closed.
			_atCheckpoint = true;
			while (!shouldQuit() && !_restored && !action) {
				if (!updateRoom())
					return Common::kReadingFailed;
				Common::Event event;
				while (_eventMan->pollEvent(event) && !_restored) {
					if (!handleShortcut(event))
						return Common::kReadingFailed;
					action = roomInput(event);
					if (action != kNone)
						break;
				}
				_screen.present();
				_system->delayMillis(10);
			}
			_atCheckpoint = false;
		}
		playEncounter = false;
		// The crest dismisses a fatal film without taking the exit.
		if (_scenario.dead)
			continue;

		// A tool can hand control straight to another tool. Only entering
		// a room should run its encounter again.
		while (action >= kBag && !shouldQuit()) {
			if (action >= kRoute && _scenario.needsCode(action - kRoute) && !access(action))
				return Common::kReadingFailed;
			if (action < kBag || action >= kRoute)
				break;
			if (!drawRoom(action) || !useTool(action))
				return Common::kReadingFailed;
		}
		if (action >= kRoute && !shouldQuit()) {
			_mixer->stopHandle(_ambience);
			// The crest triggers the ending. Dismissing 95 with Escape
			// or a tool leaves Sam in the room until he uses the exit.
			if (_scenario.clip == kWinningFilm)
				return victory() ? Common::kNoError : Common::kReadingFailed;
			if (!playEffect(_room[6]))
				return Common::kReadingFailed;
			_scenario.enter(action - kRoute);
			_promptSave = true;
			playEncounter = true;
		}
	}
	return Common::kNoError;
}

} // End of namespace ClubDead

} // End of namespace VNM
