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

namespace SlickRock {
namespace CongoMac {

static Common::Point slotOrigin(int slot) {
	return Common::Point(10 + slot % 11 * 45, slot < 11 ? 384 : 430);
}

int Game::inventoryAt(Common::Point pos) {
	for (uint i = 0; i < ARRAYSIZE(_state.slots); ++i) {
		if (!Common::Rect(39, 39).contains(pos - slotOrigin(i)))
			continue;
		if (_state.slots[i] == kRaft && raftDeployed())
			return -1;
		return i;
	}
	return -1;
}

// Turning away from an inflated raft returns it to its original slot.
bool Game::raftDeployed() {
	if (_state.place.area != kJungle && _view != 5403 && _view != 5601)
		return false;
	const Item *raft = _room.find(24, Item::kHotRect);
	return raft && (raft->flags & Item::kVisible);
}

void Game::drawInventory() {
	const bool pda = _state.has(1503);
	_bar.show(4601, pda);
	// cMiniPDA shows the heading on a sliding compass strip. Its arrow
	// points to the selected tracker relative to that heading.
	const int dir = _state.place.dir;
	Item *strip = _bar.find(4607);
	if (strip)
		strip->pos.x = 482 - 20 * (dir == kWest ? -1 : dir);
	const Common::Point delta = mapPosition(_state.tracker) - mapPosition(0);
	const bool here = !delta.x && !delta.y;
	const int bearing = here ? 0 : (int)(atan2((double)delta.x, (double)-delta.y) / M_PI_4 + 8.5);
	_bar.show(4602, pda && !here, (bearing - dir * 2) & 7);
	_bar.show(4603, pda && here);
	_bar.show(4605, pda);
	_bar.show(4606, pda);
	_bar.show(4607, pda);
	_bar.draw(_canvas);
	if (holdingLaser())
		drawLaser();
	for (uint i = 0; i < ARRAYSIZE(_state.slots); ++i) {
		const int id = _state.slots[i];
		if (id < kRaft || id > kGreyHand || id == _held)
			continue;
		if (id == kRaft && raftDeployed())
			continue;
		Item &icon = _icons[id - kRaft];
		if (icon.images.empty() && !icon.load(_res, id, id))
			continue;
		if (icon.picture())
			icon.picture()->draw(_canvas, slotOrigin(i));
	}
}

bool Game::pickUp(int id) {
	if (_held || !_state.give(id))
		return false;
	_held = id;
	return true;
}

void Game::changeItem(int oldItem, int newItem) {
	const int slot = _state.slot(oldItem);
	if (slot < 0)
		return;
	_state.slots[slot] = newItem;
	if (_held == oldItem)
		_held = newItem;
	_dirty = true;
}

void Game::inventoryClick(int slot) {
	const int id = _state.slots[slot];
	int result = 0;
	if (!_held) {
		_held = id;
	} else if ((_held == kRope && (id == kBentStick || id == kStake)) ||
			(id == kRope && (_held == kBentStick || _held == kStake))) {
		const int stake = id == kRope ? _held : id;
		result = stake == kBentStick ? kHook : kRopeStick;
	} else if ((_held == kBlowgun && (id == kDart || id == kPoisonDart)) ||
			(id == kBlowgun && (_held == kDart || _held == kPoisonDart))) {
		const int dart = id == kBlowgun ? _held : id;
		result = dart == kDart ? kLoadedGun : kPoisonGun;
	} else if ((_held == kChip || id == kChip) &&
			(_held == kLaser || id == kLaser || _held == kLaserDiamond || id == kLaserDiamond)) {
		const int weapon = _held == kChip ? id : _held;
		result = weapon == kLaser ? kLaserChip : kLaserReady;
	} else if ((_held == kDiamond || id == kDiamond) &&
			(_held == kLaser || id == kLaser || _held == kLaserChip || id == kLaserChip)) {
		const int weapon = _held == kDiamond ? id : _held;
		result = weapon == kLaser ? kLaserDiamond : kLaserReady;
	} else {
		const int old = _state.slot(_held);
		if (old >= 0) {
			_state.slots[old] = id;
			_state.slots[slot] = _held;
		}
		_held = 0;
	}
	if (result) {
		_state.remove(_held);
		_state.slots[slot] = result;
		_held = 0;
	}
	if (_held == kLaserDiamond || _held == kLaserReady)
		_chargeTime = now() + 800;
	_dirty = true;
}

void Game::playInput(const Common::Event &event) {
	if (_held != kPda && event.type == Common::EVENT_KEYDOWN && event.kbd.keycode == Common::KEYCODE_ESCAPE) {
		controlPanel();
		return;
	}
	const bool down = event.type == Common::EVENT_LBUTTONDOWN;
	const bool drop = event.type == Common::EVENT_LBUTTONUP && _dragging && _held;
	if (down || event.type == Common::EVENT_LBUTTONUP)
		_dragging = false;
	if (!down && event.type != Common::EVENT_MOUSEMOVE && !drop)
		return;
	const Common::Point pt = event.mouse;
	_mouse = pt;
	if (_held == kPda) {
		if (down && pt.y >= 368) {
			_held = 0;
			_state.set(1503);
			_state.set(5027);
			transmit(2);
			loadJungle();
		}
		return;
	}
	if (_view == 3163 && pt.y < 368) {
		if (down && !_held)
			rollBall(pt);
		return;
	}
	int id = 0;
	int pointer = 500;
	if (pt.y >= 368) {
		if (holdingLaser() && pt.x >= 507 && pt.x < 617) {
			Item *button = _tool.hit(pt);
			if (down && button)
				eject(button->id);
			return;
		}
		Item *item = _bar.hit(pt);
		if (item)
			id = item->id;
		if (down && id == 4604) {
			controlPanel();
			return;
		}
		if (down && id == 4605 && _state.has(1503)) {
			openPda();
			return;
		}
		const int i = inventoryAt(pt);
		if (i >= 0) {
			if (down || (drop && _state.slots[i] != _held)) {
				inventoryClick(i);
				_dragging = down && _held;
			}
			id = _state.slots[i];
		}
	} else {
		// The first lava crossing adds turn rectangles in front of
		// the rocks. The left one overlaps the lethal rock at x = 37.
		const bool inBand = pt.y >= 48 && pt.y < 348;
		const bool edge = inBand && (pt.x < 100 || pt.x >= 540);
		Item *item = _view == 5000 && edge ? nullptr : _room.hit(pt);
		if (item && item->id) {
			id = item->id;
			if (item->cursor >= 500 && item->cursor <= 504)
				pointer = item->cursor;
		} else if (edge) {
			id = pt.x < 100 ? -2 : -3;
		} else if (_state.place.area == kZinj && inBand) {
			id = -1;
		}
	}
	if (_view == 5703 && id != _hover) {
		_hover = id;
		_sound.silence(Sound::kTarget);
		if (_held == kLaserReady && id >= 5710 && id <= 5712)
			_sound.play(10034 + id - 5710, Sound::kTarget, true);
	}
	if (_held == kCamera || _held == kMic || _held == kVisualizer) {
		if (pt.y >= 28 && pt.y < 368 && (down || drop))
			useGadget();
		_dirty = true;
	} else if (pt.y < 368 && (down || drop))
		action(id);
	if (_held)
		cursor(_held + 50, id ? 1 : 0);
	else
		cursor(id == -1 ? 501 : id == -2 ? 503 : id == -3 ? 502 : pointer, id > 0 ? 1 : 0);
}

} // End of namespace CongoMac
} // End of namespace SlickRock
