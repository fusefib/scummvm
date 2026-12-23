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

#include "common/endian.h"
#include "common/system.h"
#include "graphics/cursorman.h"

namespace SlickRock {
namespace CongoMac {

void Game::addPhoto(int image) {
	_state.photos[_state.nextPhoto] = image;
	_state.nextPhoto = (_state.nextPhoto + 1) % ARRAYSIZE(_state.photos);
}

void Game::pdaMovie(int number) {
	if (number < 1 || number > 20)
		return;
	palette(4800 + *_res.data(0xd19c + number));
	const Common::String name = number == 1 ? "JACKNTRO.SMK" : Common::String::format("GMOV%02d.SMK", number);
	movie("PDA", name, kAllowSkip, 32, 72);
	if (number == 7) {
		palette(4801);
		movie("PDA", "GMOV08.SMK", kAllowSkip, 32, 72);
	}
}

void Game::showCallFrame(uint32 duration) {
	_system->copyRectToScreen(_canvas.getPixels(), _canvas.pitch, 0, 0, 640, 480);
	_system->updateScreen();
	const uint32 start = now();
	Common::Event event;
	while (!shouldQuit() && now() - start < duration) {
		if (!pollModal(event))
			_system->delayMillis(5);
	}
}

void Game::transmit(int number) {
	Screen pda;
	if (!pda.add(_res, 4300))
		return;
	// A transmission may also be started from the open PDA. Keep the
	// chip animation on that screen until the entire call finishes.
	const bool wasBusy = _busy;
	_busy = true;
	const int old = _palette;
	_sound.play(10236);
	if (!wasBusy) {
		// PDATransmissions flashes the tool panel before opening the
		// workstation. Calls placed from the PDA skip this sequence.
		stopSprite();
		CursorMan.showMouse(false);
		_sound.setPaused(true);
		draw();
		Screen alert;
		alert.add(_res, 4630);
		Item *flash = alert.find(3);
		if (flash) {
			flash->show(true);
			for (uint i = 0; i < flash->steps.size() && !shouldQuit(); ++i) {
				flash->frame = i;
				alert.draw(_canvas);
				showCallFrame(flash->period);
			}
		}
	}
	palette(4300);
	pda.show(4331, true, _state.has(5021) ? 2 : _state.has(5017) ? 1 : 0);
	pda.draw(_canvas);
	drawInventory();
	showCallFrame(wasBusy ? 0 : 300);
	_state.transmission = number;
	_state.lastHint = 0;
	_state.set(5125 + number);
	if (wasBusy)
		repeatCall();
	else
		pdaMovie(number);

	// ShowTransMovie has side effects. Replaying a recording does not.
	switch (number) {
	case 4:
		addPhoto(31200);
		break;
	case 7:
		_state.set(5133);
		_state.set(5013);
		_state.set(5036);
		_sound.play(_state.has(5017) ? 10504 : 10505, Sound::kVoice);
		if (_state.has(5017)) {
			movie("SMKSPRIT", "CHIPFIZZ.SMK", kPlayThrough, 510, 130);
			_state.set(5021);
			_sound.play(10506, Sound::kVoice);
		}
		break;
	case 13:
		_state.set(5013, false);
		if (_state.tracker == 3)
			_state.tracker = 0;
		break;
	case 14:
		_state.set(5015);
		break;
	}
	_busy = wasBusy;
	if (!wasBusy)
		_sound.setPaused(false);
	palette(old);
	_dirty = true;
}

// The two mine maps cover different parts of the Great Hall. The
// volcano shares the second map up to the river (BlipConverter).
static int mapLayer(const Location &p) {
	if (p.area == kHall)
		return p.room > 30 && p.room < 47 ? 3 : 2;
	if (p.area == kEnd)
		return p.room < 5 || p.room == 6 ? 3 : 4;
	return p.area;
}

// The original uses table 5 for Jack in the maze but looks up homing
// markers in table 2, where the same room numbers belong to the hall.
static int mapTable(const Location &p) {
	return p.area == kMaze ? 5 : mapLayer(p);
}

// The compass uses the full map coordinates. Each satellite photograph
// shows a band of that coordinate space, spaced 1000 units apart.
Common::Point Game::mapPosition(int signal, int *layer) const {
	const Location &p = _state.place;
	int area = mapTable(p);
	int room = p.room;
	switch (signal) {
	case 1:
		if (_state.has(5015)) {
			area = 4;
			room = 8;
		} else if (_state.has(5035)) {
			area = 1;
			room = _state.amy;
		} else if (p.area != kZinj || !_state.has(2033)) {
			area = 1;
			room = 22;
		}
		break;
	case 2:
		area = _state.homingMap;
		room = _state.homingRoom;
		break;
	case 3:
		area = 3;
		room = 33;
		break;
	}
	if (layer)
		*layer = area == 5 ? 2 : area;
	const int index = (56 * area + room) * 2;
	return Common::Point(READ_BE_UINT16(_res.data(0xdf98 + index)), READ_BE_UINT16(_res.data(0xdcf8 + index)));
}

static void nextTracker(State &state) {
	int tracker = state.tracker;
	for (int i = 0; i < 3; ++i) {
		tracker = tracker <= 1 ? 3 : tracker - 1;
		if (state.has(5010 + tracker)) {
			state.tracker = tracker;
			return;
		}
	}
	state.tracker = 0;
}

void Game::drawMap(Screen &map, int layer) {
	if (!map.find(4349)) {
		map.add(_res, 4349);
		// The map group already contains the jungle photograph.
		Item *photo = map.find(4364);
		if (photo)
			photo->show(!layer || photo->load(_res, 4367 + layer, 0));
	}
	for (int i = 4349; i <= 4363; ++i)
		map.show(i, false);
	Item *ring = map.find(4366);
	if (ring)
		ring->show(false);
	// Jack, Amy, the player's homing signal and the expedition's laser.
	// Targets outside the selected map have arrows at its top or bottom.
	const bool active[] = {true, _state.has(5011) || _state.has(5015), _state.has(5012), _state.has(5013)};
	for (int i = 0; i < 4; ++i) {
		if (!active[i])
			continue;
		int id = i ? 4352 + 3 * i : 4349 + _state.place.dir;
		int area;
		Common::Point pos = mapPosition(i, &area);
		if (area == layer) {
			pos.x += 32;
			pos.y += (layer + 1) * 1000 - 7928;
			if (pos.x == 32 || pos.y < 72 || pos.y >= 312)
				continue;
		} else {
			const bool above = area > layer;
			id = (i ? id : 4352) + (above ? 1 : 2);
			pos = Common::Point(i ? 200 : 93, above ? 76 : 300);
		}
		Item *dot = map.find(id);
		if (dot) {
			dot->pos = pos;
			dot->show(true);
		}
		if (ring && i && _state.tracker == i) {
			ring->pos = pos - Common::Point(3, 3);
			ring->show(true);
		}
	}
	map.show(4365, _state.has(5014) && layer < 4, layer);
	map.draw(_canvas);
}

void Game::analyze(int index) {
	if (index < 0 || index >= 10)
		return;
	uint16 &image = _state.photos[index];
	switch (image) {
	case 31200:
		movie("PDA", "ANLZGREY.SMK", kAllowSkip, 32, 72);
		image = 31201;
		_sound.play(10562, Sound::kVoice);
		break;
	case 31126:
		image = 31127;
		_sound.play(10570, Sound::kVoice);
		break;
	case 31134:
		image = 31135;
		_state.set(5016);
		_sound.play(10569, Sound::kVoice);
		break;
	case 31212:
		image = 31213;
		_state.set(5016);
		_sound.play(10577, Sound::kVoice);
		break;
	default:
		_sound.play(image ? 10551 : 10554, Sound::kVoice);
		break;
	}
}

void Game::updateHelp() {
	const uint32 minutes = (now() - _helpMinute) / 60000;
	_helpMinute += minutes * 60000;
	_state.helpRequests -= MIN<uint32>(minutes, _state.helpRequests);
}

void Game::contact() {
	if (!_state.has(5017) || _state.has(5021)) {
		_sound.play(10508, Sound::kVoice);
		return;
	}
	if (_state.place.area == kJungle && _state.has(5027) && !_state.has(5130)) {
		_state.set(5027, false);
		transmit(5);
	} else if (_state.place.area == kZinj && _state.has(5132) && !_state.has(2017) &&
			!_state.has(5036) && _state.recording != 10584) {
		int number = 9;
		while (number < 11 && _state.has(5125 + number))
			++number;
		transmit(number);
		_state.recording = 10584;
	} else {
		updateHelp();
		_state.lastHint = _state.selectHint(_random);
		repeatCall();
	}
}

void Game::repeatCall() {
	const int number = _state.transmission;
	// RepeatMovie uses PlayTransMovie even for a recorded incoming
	// call. Only the live transmission omits Jack's introduction.
	if (!number && !_state.lastHint)
		return;
	pdaMovie(1);
	if (!_state.lastHint) {
		pdaMovie(number);
	} else {
		const int hint = _state.lastHint;
		palette(4800 + *_res.data(0xd19c + hint));
		const Common::String movieName = hint == 80 ? "GHNOHST.SMK" : Common::String::format("GHMOV%02d.SMK", hint);
		movie("PDA", movieName, kAllowSkip, 32, 72);
	}
}

void Game::playRecording() {
	const int sound = _state.recording;
	if (!sound) {
		_sound.play(10502, Sound::kVoice);
		return;
	}
	_sound.play(sound);
	if (_view == 2051 && sound == 10584 && !_state.has(2017)) {
		_state.set(2017);
		loadZinj();
	} else if (_view == 2141 && sound >= 10304 && sound <= 10312) {
		_state.set(2025);
		_room.show(2144, false);
	} else if (_state.place.area == kHall && _state.place.room == 46 && sound == 10700 && !_state.has(5044)) {
		_state.set(5019);
		_state.set(5043);
		go(kHall, 46, kWest);
		// The geode movie interrupts the sampler, then the PDA resumes.
		enter(_pending);
	}
}

static const char *itemHelp(int id) {
	switch (id) {
	case kRaft: return "HRAFT.SMK";
	case kCamera: return "HDIGCAM.SMK";
	case kChip: return "HCOMCHIP.SMK";
	case kMic: return "HAUDSCAN.SMK";
	case kRemote: return "HREMOTE.SMK";
	case kBeacon: return "HBEACON.SMK";
	case kVisualizer: return "HRADSCAN.SMK";
	case kID: return "HID.SMK";
	case kLaser:
	case kLaserChip:
	case kLaserDiamond:
	case kLaserReady:
		return "HLASER.SMK";
	default:
		return nullptr;
	}
}

// cPDA::ButtonGroup disables the selected heading and the controls
// of the other groups. The removable chip is always accessible.
static void selectGroup(Screen &pda, int mode) {
	static const int groups[][2] = {{4311, 4315}, {4317, 4328}, {4330, 4334}, {4336, 4337}};
	for (uint i = 0; i < ARRAYSIZE(groups); ++i) {
		const int heading = groups[i][0];
		for (int id = heading; id <= groups[i][1]; ++id) {
			Item *button = pda.find(id);
			if (!button || id == 4331)
				continue;
			const bool enabled = (mode == heading) != (id == heading);
			button->frame = enabled ? 0 : 2;
			button->flags = (button->flags & ~Item::kClick) | (enabled ? Item::kClick : 0);
		}
	}
}

void Game::openPda() {
	if (gunRising() || _state.has(5008) || _state.has(5020))
		return;
	Screen pda, files, map, help;
	if (!pda.add(_res, 4300))
		return;
	const int old = _palette;
	const uint32 start = now();
	int mode = 4311;
	selectGroup(pda, mode);
	// cSatMapGrp::Blips retires Amy's beacon on the first map update
	// after she leaves. The beach signal appears separately.
	if (_state.has(2) && _state.has(5011) && !_state.has(5015)) {
		_state.set(5011, false);
		if (_state.tracker == 1)
			_state.tracker = 0;
	}
	Item *wave = pda.find(4338);
	if (wave)
		wave->show(false);
	byte &layer = _state.map;
	int picture = -1;
	int page = 0;
	int file = 0;
	bool helping = false;
	bool fromBar = false;
	bool changed = true;
	_busy = true;
	if (_sprite.isVideoLoaded())
		_sprite.pauseVideo(true);
	_sound.play(10236);
	while (!shouldQuit() && !_pending) {
		if (wave && (wave->flags & Item::kVisible) && !_sound.playing(Sound::kEffect)) {
			wave->show(false);
			changed = true;
		}
		if (cycle(pda))
			changed = true;
		if (mode == 4311 && cycle(map))
			changed = true;
		if (changed) {
			palette(mode == 4311 ? 4349 : mode == 4317 ? 4370 : mode == 4334 ? 4400 : 4300);
			pda.show(4331, true, _state.has(5021) ? 2 : _state.has(5017) ? 1 : 0);
			pda.draw(_canvas);
			drawInventory();
			if (mode == 4311) {
				drawMap(map, layer);
			} else if (mode == 4334) {
				if (!files.find(4401))
					files.add(_res, 4400);
				for (int i = 4401; i <= 4412; ++i)
					files.show(i, i <= 4405 ? !file : file && (i == file || i >= 4410), i == file ? page : 0);
				files.draw(_canvas);
			} else if (mode == 4317 && picture >= 0 && _state.photos[picture]) {
				Item image;
				if (image.load(_res, _state.photos[picture], 0) && image.picture())
					image.picture()->draw(_canvas, Common::Point(32, 72));
			}
			_system->copyRectToScreen(_canvas.getPixels(), _canvas.pitch, 0, 0, 640, 480);
			_system->updateScreen();
			changed = false;
		}
		Common::Event event;
		if (!pollModal(event)) {
			_system->delayMillis(10);
			continue;
		}
		if (event.type == Common::EVENT_KEYDOWN && event.kbd.keycode == Common::KEYCODE_ESCAPE)
			break;
		const bool down = event.type == Common::EVENT_LBUTTONDOWN;
		if (!down && !(event.type == Common::EVENT_LBUTTONUP && _held))
			continue;
		const Common::Point pt = event.mouse;
		if (down)
			fromBar = pt.y >= 368;
		changed = true;
		Item *toggle = pda.find(4344);
		if (down && toggle && toggle->hit(pt)) {
			if (!help.find(1))
				help.add(_res, 4401);
			helping = !helping;
			cursor(helping ? 4247 : 500);
			continue;
		}
		if (helping) {
			const int slot = inventoryAt(pt);
			if (slot >= 0) {
				const char *clip = itemHelp(_state.slots[slot]);
				if (clip)
					movie("PDA", clip, kAllowSkip, 32, 72);
				cursor(4247);
			} else {
				Item *region = help.hit(pt);
				if (region && region->id >= 1 && region->id <= 18)
					_sound.play(10517 + region->id, Sound::kVoice);
			}
			continue;
		}
		if (pt.y >= 368) {
			Item *button = _bar.hit(pt);
			if (button && button->id == 4605)
				break;
			const int slot = inventoryAt(pt);
			if (slot >= 0 && (down || _state.slots[slot] != _held))
				inventoryClick(slot);
			cursor(_held ? _held + 50 : 500);
			continue;
		}
		Item *target = mode == 4334 ? files.hit(pt) : nullptr;
		if (!target)
			target = pda.hit(pt);
		if (!target)
			continue;
		const int id = target->id;
		// Releasing a newly lifted chip over its socket is not a drop.
		if (!down && (id != 4331 || !fromBar))
			continue;
		_sound.play(10238);
		if (id == 4311 || id == 4317 || id == 4330 || id == 4334 || id == 4336) {
			mode = id;
			selectGroup(pda, mode == 4334 ? 4330 : mode);
			file = 0;
		} else if (id == 4312) {
			if (_state.has(5016))
				_state.set(5014, !_state.has(5014));
			else
				_sound.play(10581, Sound::kVoice);
		} else if (id == 4313) {
			map.clear();
			layer = mapLayer(_state.place);
			const uint32 offset = READ_BE_UINT32(_res.data(0xcf50 + layer * 4));
			if (offset && offset < 0x10000) {
				const Common::String clip((const char *)_res.data(offset), 12);
				movie("PDA", clip.c_str(), kAllowSkip, 32, 72);
			}
		} else if (id == 4314) {
			_state.set(5012, !_state.has(5012));
			if (_state.has(5012)) {
				_state.homingMap = mapTable(_state.place);
				_state.homingRoom = _state.place.room;
			} else if (_state.tracker == 2) {
				nextTracker(_state);
			}
		} else if (id == 4315) {
			nextTracker(_state);
		} else if (id >= 4318 && id <= 4327) {
			picture = id - 4318;
		} else if (id == 4328) {
			analyze(picture);
		} else if (id == 4331) {
			if (_held == kChip && !_state.has(5017)) {
				_state.remove(kChip);
				_state.set(5017);
				_state.set(5021, false);
				_held = 0;
			} else if (!_held && _state.has(5017) && _state.has(5021)) {
				_state.set(5017, false);
				_state.set(5021, false);
				_sound.play(10469, Sound::kVoice);
			} else if (!_held && _state.has(5017) && _state.give(kChip)) {
				_state.set(5017, false);
				_held = kChip;
			}
			cursor(_held ? _held + 50 : 500);
		} else if (id == 4332) {
			contact();
		} else if (id == 4333) {
			repeatCall();
		} else if (id == 4337) {
			playRecording();
			if (wave && _state.recording) {
				wave->cycleMethod = 5;
				wave->show(true);
			}
		} else if (id >= 4402 && id <= 4405) {
			static const int pages[] = {4409, 4407, 4406, 4408};
			file = pages[id - 4402];
			page = 0;
		} else if (id == 4410 || id == 4411) {
			page = CLIP(page + (id == 4410 ? -1 : 1), 0, file == 4408 ? 2 : 1);
		} else if (id == 4412) {
			file = 0;
		}
	}
	const uint32 elapsed = now() - start;
	if (_deadline)
		_deadline += elapsed;
	if (_gong.expiresAt)
		_gong.expiresAt += elapsed;
	if (_view == 5803) {
		_case.remindAt += elapsed;
		if (_case.verified)
			_case.closeAt += elapsed;
	} else if (_view == 5703) {
		_flight.expiresAt += elapsed;
	}
	if (_sprite.isVideoLoaded())
		_sprite.pauseVideo(false);
	_busy = false;
	palette(old);
	cursor(_held ? _held + 50 : 500);
	_dirty = true;
}

} // End of namespace CongoMac
} // End of namespace SlickRock
