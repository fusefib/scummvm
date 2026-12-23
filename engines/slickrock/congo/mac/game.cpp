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

#include "slickrock/congo/mac/game.h"

#include "common/archive.h"
#include "common/config-manager.h"
#include "common/fs.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "graphics/macgamma.h"
#include "graphics/paletteman.h"

namespace SlickRock {
namespace CongoMac {

Game::Game(OSystem *system) : Engine(system), _sound(_res, _mixer), _random("Congo"), _visImage(0),
		_held(0), _dragging(false), _transitions(true), _view(0), _pending(0),
		_palette(-1), _cursor(-1), _dirty(true), _busy(false), _pauseStart(0), _pausedTime(0), _lastRefresh(0),
		_hover(0), _clacker(0), _gong(), _helpMinute(0), _clue(0), _case(), _flight(), _chargeTime(0), _posting(0),
		_alarm(kNone), _soundEnd(kNone), _deadline(0), _animation(nullptr), _frameTime(0), _interval(0), _finish(kNone),
		_spriteFrame(nullptr), _spriteEnd(kNone) {
	memset(_colors, 0, sizeof(_colors));
	memset(&_state, 0, sizeof(_state));
}

Game::~Game() {
	_canvas.free();
}

bool Game::hasFeature(EngineFeature feature) const {
	return feature == kSupportsReturnToLauncher || feature == kSupportsSavingDuringRuntime ||
		feature == kSupportsLoadingDuringRuntime;
}

uint32 Game::now() const {
	return (isPaused() ? _pauseStart : _system->getMillis()) - _pausedTime;
}

void Game::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	if (pause)
		_pauseStart = _system->getMillis();
	else
		_pausedTime += _system->getMillis() - _pauseStart;
	if (_sprite.isVideoLoaded())
		_sprite.pauseVideo(pause);
	_sound.setPaused(pause);
}

void Game::syncSoundSettings() {
	Engine::syncSoundSettings();
	_sound.sync();
}

// The menu and Amy's clues both use cShuffleValue with three choices.
int Game::nextChoice() {
	if (!_choicesLeft) {
		_choicesLeft = ARRAYSIZE(_choices);
		for (int i = 0; i < _choicesLeft; ++i)
			_choices[i] = i;
	}
	const int pick = _random.getRandomNumber(_choicesLeft - 1);
	const int choice = _choices[pick];
	_choices[pick] = _choices[--_choicesLeft];
	return choice;
}

void Game::after(uint32 delay, Message msg) {
	_alarm = msg;
	_deadline = now() + delay;
}

void Game::animate(int id, Message finish) {
	_animation = _room.find(id);
	if (!_animation || _animation->steps.empty()) {
		_animation = nullptr;
		if (finish != kNone)
			post(finish);
		return;
	}
	_animation->show(true);
	_animation->frame = -1;
	_finish = finish;
	_interval = _animation->period;
	_frameTime = now();
}

void Game::tickAnimation() {
	if (!_animation || (int32)(now() - _frameTime) < 0)
		return;
	_dirty = true;
	if (++_animation->frame == (int)_animation->steps.size()) {
		--_animation->frame;
		if (_finish == kNone)
			_animation->show(false);
		else
			post(_finish);
		_animation = nullptr;
		return;
	}
	const int sound = _animation->steps[_animation->frame].sound;
	if (sound)
		_sound.play(sound);
	_frameTime = now() + _interval;
}

bool Game::cycle(Screen &screen) {
	int sample = 0;
	const bool changed = screen.cycle(now(), sample);
	if (sample)
		_sound.play(sample);
	return changed;
}

void Game::refresh(bool moved) {
	// OSD messages must appear and fade even on a still screen or in
	// the paused control panel. Keep cursor movement immediate.
	const uint32 time = _system->getMillis();
	if ((moved && CursorMan.isVisible()) || time - _lastRefresh >= 33) {
		_system->updateScreen();
		_lastRefresh = time;
	}
}

bool Game::pollModal(Common::Event &event) {
	const bool received = _eventMan->pollEvent(event);
	refresh(received && event.type == Common::EVENT_MOUSEMOVE);
	return received;
}

Common::Error Game::run() {
	if (!_res.open())
		return Common::kNoGameDataFoundError;
	const Common::FSNode folder(ConfMan.getPath("path"));
	SearchMan.addSubDirectoryMatching(folder, "MOVIES", 0, 3);
	SearchMan.addSubDirectoryMatching(folder, "MUSIC");
	if (ConfMan.hasKey("slickrock_transitions"))
		_transitions = ConfMan.getBool("slickrock_transitions");
	initGraphics(640, 480);
	_canvas.create(640, 480, Graphics::PixelFormat::createFormatCLUT8());
	if (!firstRun())
		return Common::kNoError;

	cursor(500);
	post(kIntro);
	while (!shouldQuit()) {
		Common::Event event;
		const bool received = _eventMan->pollEvent(event);
		if (received)
			input(event);
		if (_pending)
			enter(_pending);
		if (_deadline && (int32)(now() - _deadline) >= 0) {
			_deadline = 0;
			post(_alarm);
		}
		if (cycle(_room))
			_dirty = true;
		if (holdingLaser() && cycle(_tool))
			_dirty = true;
		tickAnimation();
		tickSprite();
		if (_view == 5803)
			tickCase();
		else if (_view == 5703)
			tickFlight();
		const bool effect = _soundEnd == kResolveShot || _soundEnd == kDockKey;
		if (_soundEnd != kNone && !_sound.playing(effect ? Sound::kEffect : Sound::kVoice)) {
			post(_soundEnd);
			_soundEnd = kNone;
		}
		if (playing() && _state.place.area == kHall) {
			if (_state.has(5123))
				tickClacker();
			if (_gong.expiresAt)
				tickGong();
		}
		if (_chargeTime && (int32)(now() - _chargeTime) >= 0) {
			_chargeTime = 0;
			_dirty = true;
		}

		// CODE 8, cGame::Play. Posts made during delivery wait for the
		// next pass, even when the recipient is the current room.
		Common::Queue<Message> &messages = _posts[_posting];
		_posting ^= 1;
		while (!messages.empty() && !_pending && !shouldQuit())
			handle(messages.pop());
		if (_dirty && !_pending)
			draw();
		else
			refresh(received && event.type == Common::EVENT_MOUSEMOVE);
		if (!received)
			_system->delayMillis(5);
	}
	return Common::kNoError;
}

void Game::palette(int id) {
	if (_palette != id && readPalette(_res, id, _colors))
		_palette = id;
	applyPalette(_colors);
}

void Game::applyPalette(const byte *colors) {
	// The Mac display driver applied the same gamma curve to room
	// and movie palettes. Keep the original values for later restores.
	byte corrected[768];
	for (uint i = 0; i < ARRAYSIZE(corrected); ++i)
		corrected[i] = Graphics::macGammaCorrectionLookUp[colors[i]];
	_system->getPaletteManager()->setPalette(corrected, 0, 256);
}

void Game::cursor(int id, int frame) {
	const int key = id * 4 + frame;
	if (key != _cursor) {
		Item item;
		if (!item.load(_res, id, id))
			return;
		item.frame = frame;
		const Frame *f = item.picture();
		if (!f || f->pixels.empty())
			return;
		const Common::Point hot = item.origin() + f->offset;
		CursorMan.disableCursorPalette(true);
		CursorMan.replaceCursor(f->pixels.begin(), f->w, f->h,
			CLIP<int>(-hot.x, 0, f->w - 1), CLIP<int>(-hot.y, 0, f->h - 1), 0);
		_cursor = key;
	}
	CursorMan.showMouse(true);
}

void Game::enter(int view) {
	// Queued messages belong to the previous view, even on a reload.
	_posts[0].clear();
	_posts[1].clear();
	_pending = 0;
	// The bridge timer survives turns. The cage guard's timer belongs
	// to the north view and starts when Jack faces the gate.
	const bool bridge = (_alarm == kBridgeWarning || _alarm == kBridgeExpires) && view >= 1600 && view <= 1603;
	if (!bridge)
		_deadline = 0;
	_hover = 0;
	_soundEnd = kNone;
	_animation = nullptr;
	stopSprite();
	_sound.silence(Sound::kTarget);
	_room.clear();
	_view = view;
	_room.add(_res, view);
	if (playing())
		loadRoom();
	else {
		_sound.ambient(0);
		palette(view);
	}
	if (view == 6004) {
		for (int id = 6010; id <= 6015; ++id)
			if (id != 6013)
				_room.show(id, false);
		_choicesLeft = 0;
		after(20000, kMenuIdle);
		_sound.music("TITLE.MID");
		cursor(500);
	}
	_dirty = true;
}

void Game::draw() {
	_canvas.fillRect(Common::Rect(640, 480), 255);
	_room.draw(_canvas);
	if (_view == 3163)
		drawBalls();
	if (playing())
		drawInventory();
	if (_spriteFrame && _spriteFrame->format.bytesPerPixel == 1) {
		Common::Rect area(640, 480);
		area.translate(-_spritePos.x, -_spritePos.y);
		area.clip(_spriteFrame->w, _spriteFrame->h);
		if (!area.isEmpty()) {
			_canvas.copyRectToSurfaceWithKey(*_spriteFrame, _spritePos.x + area.left,
				_spritePos.y + area.top, area, 0);
		}
	}
	if (playing() && (_held == kCamera || _held == kMic || _held == kVisualizer))
		drawGadget();
	_system->copyRectToScreen(_canvas.getPixels(), _canvas.pitch, 0, 0, 640, 480);
	_system->updateScreen();
	_dirty = false;
}

void Game::input(const Common::Event &event) {
	if (_state.has(5009) && (!_state.has(5084) || _state.has(5086)))
		return;
	if (_pending || _busy || animationBlocksInput() || (_view == 5703 && _flight.outcome != Flight::kAiming))
		return;
	if (playing()) {
		playInput(event);
		return;
	}
	if (_view == 6009) {
		if (event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_KEYDOWN) {
			_deadline = 0;
			post(kMenu);
		}
		return;
	}
	if (_view != 6004)
		return;
	if (event.type == Common::EVENT_MOUSEMOVE || event.type == Common::EVENT_LBUTTONDOWN) {
		Item *target = _room.hit(event.mouse);
		const int id = target ? target->id : 0;
		if (event.type == Common::EVENT_LBUTTONDOWN)
			menuClick(id);
		else if (id != _hover)
			menuHover(id);
	}
}

void Game::handle(Message msg) {
	switch (msg) {
	case kLava:
		lava();
		break;
	case kBats:
	case kDockKey:
	case kDockOpen:
	case kFire:
	case kCloseGate:
	case kGuardReturns:
	case kGuardPace:
	case kGuardPoised:
	case kGuardRest:
	case kGuardGesture:
	case kGuardRoar:
	case kAmyIdle:
	case kAmyRest:
	case kAmyReply:
	case kShowChoice:
	case kRateChoice:
	case kNextChoice:
	case kGreyArrives:
	case kGreyAtDoor:
	case kGreyLeaves:
	case kGreyCharge:
	case kGreySwipe:
	case kGreyDeath:
	case kBallStopped:
		mineMessage(msg);
		break;
	case kGasPuff:
		gasPuff();
		break;
	case kRaiseGun:
	case kGunRaised:
		gunMessage(msg);
		break;
	case kCamp:
		camp();
		break;
	case kAmyVisit:
		_sound.play(10488, Sound::kVoice);
		movie("SMKSPRIT", "Z08S2A00.SMK", kPlayThrough, 167, 234);
		movie("SMKSPRIT", "Z08S2B00.SMK", kPlayThrough, 167, 234);
		_sound.play(10489, Sound::kVoice);
		movie("SMKSPRIT", "Z08S2C00.SMK", kPlayThrough, 0, 234);
		_state.set(1, false);
		_state.set(5035, false);
		_state.set(2);
		loadZinj();
		break;
	case kDartFalls:
		_room.show(23, true);
		_room.show(24, true);
		_dirty = true;
		break;
	case kBridgeDown:
		movie("JUNGLE", "KJ17N200.SMK", kAllowSkip, 0, 12, 640, 344);
		_state.set(1513);
		_room.show(1, false);
		_room.show(2, true);
		_room.show(10, false);
		after(20000, kBridgeWarning);
		break;
	case kBridgeWarning:
		_sound.play(10069);
		after(10000, kBridgeExpires);
		break;
	case kBridgeExpires:
		spearTrap();
		break;
	default:
		if (msg <= kCreditMovie)
			openingMessage(msg);
		else
			endMessage(msg);
		break;
	}
}

} // End of namespace CongoMac
} // End of namespace SlickRock
