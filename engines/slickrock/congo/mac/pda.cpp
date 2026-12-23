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
	movie("PDA", name, 32, 72);
	if (number == 7) {
		palette(4801);
		movie("PDA", "GMOV08.SMK", 32, 72);
	}
}

void Game::transmit(int number) {
	Screen pda;
	if (!pda.add(_res, 4300))
		return;
	const int old = _palette;
	palette(4300);
	_sound.play(10236);
	pda.show(4331, true, _state.has(5017) ? 1 : 0);
	pda.draw(_canvas);
	drawInventory();
	_system->copyRectToScreen(_canvas.getPixels(), _canvas.pitch, 0, 0, 640, 480);
	_system->updateScreen();
	_state.transmission = number;
	_state.set(5125 + number);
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
		break;
	case 13:
		_state.set(5013, false);
		break;
	case 14:
		_state.set(5015);
		break;
	}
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

void Game::drawMap(Screen &map, int layer) {
	if (!map.find(4349))
		map.add(_res, 4349);
	const Location &p = _state.place;
	for (int i = 4349; i <= 4363; ++i)
		map.show(i, false);
	for (int i = 0; i < 2; ++i) {
		const bool amy = i == 1;
		if (amy && (!_state.has(5035) || layer != 1))
			continue;
		if (!amy && layer != mapLayer(p))
			continue;
		const int room = amy ? _state.amy : p.room;
		const int index = (56 * layer + room) * 2;
		const int x = READ_BE_UINT16(_res.data(0xdf98 + index));
		const int y = READ_BE_UINT16(_res.data(0xdcf8 + index)) - 7928 + (layer + 1) * 1000;
		Item *dot = map.find(amy ? 4358 : 4349 + p.dir);
		if (dot && x && y >= 72 && y < 312) {
			dot->pos = Common::Point(32 + x, y);
			dot->show(true);
		}
	}
	Item photo;
	if (photo.load(_res, 4367 + layer, 0) && photo.picture())
		photo.picture()->draw(_canvas, Common::Point(32, 72));
	map.show(4365, _state.has(5014), layer == 3 ? 3 : 0);
	map.draw(_canvas);
}

void Game::analyze(int index) {
	if (index < 0 || index >= 10)
		return;
	uint16 &image = _state.photos[index];
	switch (image) {
	case 31200:
		movie("PDA", "ANLZGREY.SMK", 32, 72);
		image = 31201;
		_sound.play(10562, Sound::kVoice);
		break;
	case 31126:
		image = 31127;
		_sound.play(10570, Sound::kVoice);
		break;
	case 31134:
		image = 31135;
		_state.set(5014);
		_sound.play(10569, Sound::kVoice);
		break;
	case 31212:
		image = 31213;
		_state.set(5014);
		_sound.play(10577, Sound::kVoice);
		break;
	default:
		_sound.play(image ? 10551 : 10554, Sound::kVoice);
		break;
	}
}

void Game::contact() {
	if (!_state.has(5017)) {
		_sound.play(10508, Sound::kVoice);
		return;
	}
	if (_state.place.area == kJungle && _state.has(5027) && !_state.has(5130)) {
		_state.set(5027, false);
		transmit(5);
	} else if (_state.place.area == kZinj && !_state.has(5132) && !_state.has(2017)) {
		int number = 9;
		while (number < 11 && _state.has(5125 + number))
			++number;
		transmit(number);
	} else {
		_sound.play(10584, Sound::kVoice);
	}
}

void Game::playRecording() {
	const int sound = _state.recording;
	if (!sound) {
		_sound.play(10502, Sound::kVoice);
		return;
	}
	_sound.play(sound);
	if (_view == 2141 && sound >= 10304 && sound <= 10312) {
		_state.set(2025);
		_room.show(2144, false);
	} else if (_state.place.area == kHall && _state.place.room == 46 && sound == 10700 && !_state.has(5044)) {
		_state.set(5043);
		go(kHall, 46, kWest);
	}
}

void Game::openPda() {
	if (_state.has(5008) || _state.has(5020))
		return;
	Screen pda, files, map;
	if (!pda.add(_res, 4300))
		return;
	const int old = _palette;
	const uint32 start = now();
	for (int i = 4318; i <= 4327; ++i) {
		Item *button = pda.find(i);
		if (button && _state.photos[i - 4318])
			button->flags |= Item::kClick;
	}
	int mode = 4311;
	int layer = mapLayer(_state.place);
	int picture = -1;
	int page = 0;
	int file = 0;
	bool changed = true;
	_busy = true;
	_sound.play(10236);
	while (!shouldQuit() && !_pending) {
		if (changed) {
			palette(mode == 4311 ? 4349 : mode == 4317 ? 4370 : mode == 4334 ? 4400 : 4300);
			pda.show(4331, true, _state.has(5017) ? 1 : 0);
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
		if (!_eventMan->pollEvent(event)) {
			_system->delayMillis(10);
			continue;
		}
		if (event.type == Common::EVENT_KEYDOWN && event.kbd.keycode == Common::KEYCODE_ESCAPE)
			break;
		const bool down = event.type == Common::EVENT_LBUTTONDOWN;
		if (!down && !(event.type == Common::EVENT_LBUTTONUP && _held))
			continue;
		const Common::Point pt = event.mouse;
		changed = true;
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
		_sound.play(10238);
		if (id == 4311 || id == 4317 || id == 4330 || id == 4334 || id == 4336) {
			mode = id;
			file = 0;
		} else if (id == 4312 || id == 4313) {
			mode = 4311;
			if (id == 4312 && _state.has(5014))
				_state.set(5014, false);
			else if (id == 4313 && (layer == 2 || layer == 3))
				layer = 5 - layer;
		} else if (id == 4314 || id == 4315) {
			mode = 4311;
			layer = _state.has(5035) && layer != 1 ? 1 : mapLayer(_state.place);
		} else if (id >= 4318 && id <= 4327) {
			mode = 4317;
			picture = id - 4318;
		} else if (id == 4328) {
			analyze(picture);
		} else if (id == 4331) {
			if (_held == kChip) {
				_state.remove(kChip);
				_state.set(5017);
				_held = 0;
			} else if (!_held && _state.has(5017) && _state.give(kChip)) {
				_state.set(5017, false);
				_held = kChip;
			}
			cursor(_held ? _held + 50 : 500);
		} else if (id == 4332) {
			contact();
		} else if (id == 4333) {
			pdaMovie(_state.transmission);
		} else if (id == 4337) {
			playRecording();
			break;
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
	if (_deadline)
		_deadline += now() - start;
	_busy = false;
	palette(old);
	_dirty = true;
}

} // End of namespace CongoMac
} // End of namespace SlickRock
