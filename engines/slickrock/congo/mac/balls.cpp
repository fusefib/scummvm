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

static Common::Point cell(int index) {
	return Common::Point(226 + 75 * (index % 3), 109 + 71 * (index / 3));
}

void Game::setupBalls() {
	// cM44N builds its eight balls from two window groups. The
	// initially empty square is at the bottom, not in the middle.
	static const byte start[] = {35, 35, 35, 39, 35, 39, 38, 0, 38};
	memcpy(_balls, start, sizeof(start));
	_room.add(_res, 3200);
	_room.add(_res, 3201);
	_rolling = 0;
}

void Game::drawBalls() {
	for (int i = 0; i < 9; ++i) {
		if (!_balls[i] || (_rolling && i == _to))
			continue;
		Item *ball = _room.find(MIN<int>(_balls[i], 39));
		if (ball && ball->picture())
			ball->picture()->draw(_canvas, cell(i));
	}
	if (_rolling && _animation) {
		const Item *actor = _room.find(_rolling);
		if (!actor || actor->frame < 0 || actor->steps.empty())
			return;
		const int step = _balls[_to] == 39 || _balls[_to] == 40 || _balls[_to] == 36 ?
			actor->frame : (int)actor->steps.size() - 1 - actor->frame;
		const uint image = actor->steps[step].image;
		if (image < actor->images.size()) {
			const Common::Point delta = cell(_to) - cell(_from);
			const int last = MAX(1, (int)actor->steps.size() - 1);
			actor->images[image].draw(_canvas, cell(_from) +
				Common::Point(delta.x * actor->frame / last, delta.y * actor->frame / last));
		}
	}
}

void Game::rollBall(Common::Point pos) {
	Item *exit = _room.find(10, Item::kHotRect);
	if (exit && exit->hit(pos)) {
		go(kHall, 43, kNorth);
		return;
	}
	_from = _to = -1;
	for (int i = 0; i < 9; ++i) {
		if (!_balls[i])
			_to = i;
		else if (Common::Rect(52, 51).contains(pos - cell(i)))
			_from = i;
	}
	if (_from < 0 || _to < 0)
		return;
	const int dx = _to % 3 - _from % 3;
	const int dy = _to / 3 - _from / 3;
	if (ABS(dx) + ABS(dy) != 1)
		return;

	// Sun and water alternate on every move. For the other balls the
	// eye can have either of two orientations. Keep the hidden axis so
	// a reverse move exposes the same face that just rolled away.
	const int face = _balls[_from];
	int next;
	if (face == 35 || face == 36)
		next = 71 - face;
	else if (face == 37 || face == 38)
		next = ((face == 38) == (dx != 0)) ? 39 : 40;
	else
		next = ((face == 39) == (dx != 0)) ? 38 : 37;

	const int direction = dy < 0 ? 0 : dy > 0 ? 1 : dx > 0 ? 2 : 3;
	static const byte rolls[][4] = {
		{15, 14, 20, 21}, {14, 15, 21, 20},
		{13, 12, 18, 19}, {11, 10, 16, 17}
	};
	_rolling = rolls[(face >= 39 ? next : face) - 35][direction];
	_balls[_from] = 0;
	_balls[_to] = next;
	_sound.play(10169 + direction);
	animate(_rolling, kBallStopped);
	_room.show(_rolling, false);
}

void Game::ballStopped() {
	_rolling = 0;
	_dirty = true;
	static const byte goal[] = {38, 35, 37, 36, 0, 36, 37, 36, 38};
	if (!memcmp(_balls, goal, sizeof(goal))) {
		_state.set(5107);
		go(kHall, 43, kNorth);
	}
}

} // End of namespace CongoMac
} // End of namespace SlickRock
