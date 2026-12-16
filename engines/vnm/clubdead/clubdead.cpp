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
#include "audio/mixer.h"
#include "common/archive.h"
#include "common/file.h"

namespace VNM {

namespace ClubDead {

bool ClubDeadEngine::readRoom() {
	Common::File scenario;
	return scenario.open("_DEFAULT.SAV") && _scenario.read(scenario) &&
			_catalog.open(SearchMan.createReadStreamForMember("RESOURCE.DTA")) &&
			_art.open(SearchMan.createReadStreamForMember(readPath(_catalog, 0))) &&
			_scenes.open(SearchMan.createReadStreamForMember(readPath(_catalog, 4)));
}

bool ClubDeadEngine::drawRoom() {
	uint16 root[6], nav[4], room[5], locations[42];
	uint16 descriptor, selector[3], routes[3], tools[17];
	// Location 30 uses a single still and one exit. Other rooms can have
	// multiple presentations selected by the scenario clock.
	if (!readWords(_catalog, 6, root, ARRAYSIZE(root)) ||
			!readWords(_catalog, root[2], nav, ARRAYSIZE(nav)) ||
			!readWords(_catalog, nav[3], room, ARRAYSIZE(room)) ||
			!readWords(_catalog, room[3], locations, ARRAYSIZE(locations)) ||
			locations[0] != 41 || _scenario.location >= locations[0] ||
			!readWords(_catalog, locations[1 + _scenario.location], &descriptor, 1) ||
			!readWords(_catalog, descriptor, selector, ARRAYSIZE(selector)) || selector[0] != 1 ||
			!readWords(_catalog, selector[2], routes, ARRAYSIZE(routes)) || routes[0] != 1 ||
			!readWords(_catalog, root[3], tools, ARRAYSIZE(tools)) ||
			!readWords(_catalog, room[4], _player, ARRAYSIZE(_player)))
		return false;

	_screen.clear();
	if (!_screen.still(selector[1]))
		return false;
	for (int i = 0; i < 7; ++i) {
		if (!_screen.button(tools[10 + i], kNone, 0, i == 1))
			return false;
	}
	return _screen.button(routes[1], kNone) && drawClock(root[5]);
}

bool ClubDeadEngine::playButtons(bool playing) {
	return _screen.button(_player[11], kPlay, 0, playing) && _screen.button(_player[12], kPause);
}

bool ClubDeadEngine::transport() {
	return _screen.still(_player[7], true) && _screen.still(_player[8], true) &&
			_screen.button(_player[9], kClose) && _screen.button(_player[10], kRestart) &&
			playButtons(true) && _screen.button(_player[13], kNone) &&
			_screen.button(_player[14], kNone) && _screen.button(_player[15], kNone) &&
			_screen.slider(0, _player[16]);
}

static inline SCNReader::Result readFrame(SCNReader &reader, Common::File &file, Graphic &frame,
		Audio::QueuingAudioStream &sound) {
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
	sound.queueBuffer(samples, size, DisposeAfterUse::YES, 0);
	return SCNReader::kFrame;
}

} // End of namespace ClubDead

} // End of namespace VNM
