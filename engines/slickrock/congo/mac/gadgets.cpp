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

int Game::cameraImage(Common::Point pos) const {
	// cDigCam assigns a rectangular subject and a library image to
	// each view. In the maze many locations share the same subject.
	const Location &p = _state.place;
	pos.y -= 28;
	if (p.area == kMaze) {
		static const byte subjects[][4] = {
			{1,2,19,19}, {1,2,3,4}, {5,6,7,8}, {14,13,15,16}, {14,13,15,16},
			{18,3,19,20}, {2,1,3,4}, {15,3,13,2}, {0,2,16,3}, {10,9,11,12},
			{19,0,0,19}, {2,3,4,2}, {2,3,4,2}, {2,1,19,19}, {0,0,19,0},
			{2,1,3,4}, {16,19,0,2}, {19,2,19,1}, {2,1,3,4}, {19,2,19,3}, {19,2,1,2}
		};
		if ((uint)(p.room - 1) >= ARRAYSIZE(subjects))
			return 0;
		const int image = subjects[p.room - 1][p.dir];
		Common::Rect area(162, 0, 464, 83);
		if (p.room == 1 && p.dir == kSouth)
			area = Common::Rect(270, 0, 620, 72);
		else if (p.room == 1 && p.dir == kWest)
			area = Common::Rect(150, 0, 403, 67);
		else if (p.room == 1 && p.dir == kEast)
			area.translate(0, 30);
		else if ((p.room == 2 || p.room == 13) && p.dir == kNorth)
			area.translate(0, 27);
		return image && area.contains(pos) ? 31100 + image : 0;
	}
	static const struct {
		int view, image, x, y, w, h;
	} subjects[] = {
		{1601, 31202, 339, 224, 185, 107}, {2051, 31204, 169, 216, 69, 136},
		{2082, 31205, 252, 95, 143, 61}, {2152, 31206, 272, 97, 146, 95},
		{2242, 31208, 204, 13, 150, 216}, {2252, 31209, 203, 31, 150, 204},
		{2271, 31212, 219, 102, 160, 167}, {2291, 31214, 452, 2, 76, 235},
		{2293, 31215, 62, 5, 88, 233}, {3054, 31148, 239, 93, 167, 73},
		{3063, 31122, 11, 84, 256, 132}, {3065, 31121, 63, 184, 244, 66},
		{3066, 31124, 419, 133, 164, 110}, {3068, 31126, 182, 136, 100, 100},
		{3072, 31128, 368, 100, 100, 100}, {3082, 31129, 245, 115, 158, 33},
		{3112, 31130, 301, 76, 166, 47}, {3113, 31131, 266, 202, 303, 77},
		{3117, 31134, 252, 111, 149, 139}, {3120, 31136, 245, 56, 191, 64},
		{3123, 31137, 204, 34, 257, 78}, {3124, 31138, 0, 34, 228, 265},
		{3147, 31149, 260, 16, 115, 56}, {3151, 31142, 270, 14, 120, 101},
		{3155, 31144, 269, 133, 88, 68}, {3159, 31145, 236, 54, 191, 131},
		{3174, 31146, 100, 75, 110, 70}, {3177, 31147, 430, 65, 121, 84}
	};
	for (uint i = 0; i < ARRAYSIZE(subjects); ++i) {
		if (subjects[i].view != _view || !Common::Rect(subjects[i].w, subjects[i].h).contains(
				pos - Common::Point(subjects[i].x, subjects[i].y)))
			continue;
		switch (_view) {
		case 1601: return _state.has(1512) ? 31202 : 31203;
		case 2152: return _state.has(2003) ? 31206 : 31207;
		case 2252: return _state.has(2039) ? 31210 : _state.has(2040) ? 31211 : 31209;
		case 3065: return _state.has(5096) ? 31121 : 31123;
		case 3066: return _state.has(5095) ? 31124 : 31125;
		case 3113: return !_state.has(5099) ? 31131 : _state.has(5097) ? 31132 : 31133;
		case 3124: return _state.has(5083) ? 31141 : 31139;
		default: return subjects[i].image;
		}
	}
	return 0;
}

int Game::visualizerImage() const {
	if (_state.place.area == kMaze) {
		static const byte views[] = {2, 7, 8, 9, 10, 14, 15, 16, 19};
		static const byte dirs[] = {kNorth, kEast, kEast, kEast, kNorth, kNorth, kWest, kWest, kNorth};
		for (uint i = 0; i < ARRAYSIZE(views); ++i)
			if (_state.place.room == views[i] && _state.place.dir == dirs[i])
				return 31017 + i;
	}
	switch (_view) {
	case 2013: return _state.has(2000) ? 0 : 31000;
	case 2082: return _state.has(2001) ? 31001 : 31002;
	case 2122: return _state.has(2023) && !_state.has(2002) ? 31003 : 0;
	case 2152: return _state.has(2003) ? 31004 : 31005;
	case 2240: return _state.has(2004) ? 0 : _state.has(2030) ? 31007 : 31006;
	case 2242: return 31008;
	case 2250: return _state.has(2005) ? 0 : _state.has(2034) ? 31010 : 31009;
	case 2252: return 31037;
	case 2290: {
		static const int next[] = {2059, 2062, 2058, 2061, 2063, 2060};
		for (uint i = 0; i < ARRAYSIZE(next); ++i)
			if (!_state.has(next[i]))
				return 31011 + i;
		return 0;
	}
	case 2291: return 31035;
	case 2293: return 31036;
	case 3051: return 31026;
	case 3057: return 31027;
	case 3087: return 31028;
	case 3115: return 31029;
	case 3120: return 31031;
	case 3123: return 31032;
	case 3175: return 31033;
	default: return 0;
	}
}

int Game::microphone() {
	if (_view == 3145 && _sprite.isVideoLoaded()) {
		Item *bat = _room.find(3);
		if (bat && !(bat->flags & Item::kVisible))
			return 10700;
	}
	if (_view == 2223 || _view == 2231 || _view == 2293)
		return 10304;
	switch (_state.place.area) {
	case kJungle: return 10611;
	case kZinj: return 10786;
	case kEnd: return _state.place.room < 5 ? 10633 : 10602;
	default: return 10721;
	}
}

void Game::drawGadget() {
	if (!_tool.find(4631)) {
		_tool.clear();
		_tool.add(_res, 4630);
	}
	const bool vis = _held == kVisualizer;
	const int image = vis ? visualizerImage() : 0;
	_tool.show(4631, true, vis ? 0 : _held == kCamera ? 1 : 2);
	_tool.show(4632, vis);
	_tool.show(4634, image != 0);
	_tool.show(4636, _held == kMic);
	const int sample = _held == kMic ? microphone() : 0;
	_tool.show(4637, sample == 10304 || sample == 10700);
	_tool.show(4639, _held == kCamera && cameraImage(_mouse));
	_tool.draw(_canvas);
	if (!image || _mouse.y < 28 || _mouse.y >= 368)
		return;
	if (_visImage != image) {
		_visor = Item();
		_visImage = _visor.load(_res, image, 0) ? image : 0;
	}
	const Frame *frame = _visor.picture();
	if (frame && frame->w == 640 && frame->h == 340) {
		// cVisObj clips the sampling window at both edges of the stage.
		const int x = CLIP<int>(_mouse.x - 41, 0, 558);
		const int y = CLIP<int>(_mouse.y - 67, 0, 262);
		_canvas.copyRectToSurface(frame->pixels.begin() + y * frame->pitch + x, frame->pitch, x, 28 + y, 82, 78);
	}
}

void Game::useGadget() {
	if (_held == kCamera) {
		const int image = cameraImage(_mouse);
		if (image)
			addPhoto(image);
		_sound.play(10019);
	} else if (_held == kMic) {
		_state.recording = microphone();
		_sound.play(_state.recording);
	}
	_held = 0;
}

} // End of namespace CongoMac
} // End of namespace SlickRock
