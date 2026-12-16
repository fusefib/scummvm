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
#include "common/events.h"
#include "common/system.h"

namespace VNM {

namespace ClubDead {

bool ClubDeadEngine::mainHelp(Audio::SoundHandle &voice) {
	uint16 panel[28];
	_screen.clear();
	if (!readWords(_catalog, _tools[7], panel, ARRAYSIZE(panel)) || !_screen.still(panel[3]))
		return false;

	// Each button is paired with its explanation. The eye's sound
	// introduces the screen, though pressing the eye closes it.
	for (uint i = 0; i < 11; ++i) {
		if (!_screen.button(panel[4 + 2 * i], i + 1))
			return false;
	}
	if (!playSound(panel[5], &voice, Audio::Mixer::kSpeechSoundType))
		return false;
	while (!shouldQuit()) {
		if (!_mixer->isSoundHandleActive(_ambience) && !playSound(panel[27], &_ambience))
			return false;
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			const uint button = _screen.input(event);
			if (!button)
				continue;
			_mixer->stopHandle(voice);
			if (button == 1)
				return playSound(panel[26], nullptr);
			if (!playSound(panel[3 + 2 * button], &voice, Audio::Mixer::kSpeechSoundType))
				return false;
		}
		_screen.present();
		_system->delayMillis(10);
	}
	return true;
}

} // End of namespace ClubDead

} // End of namespace VNM
