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

#ifndef VNM_DRACULA_H
#define VNM_DRACULA_H

#include "engines/engine.h"
#include "vnm/dracula/movie.h"
#include "vnm/dracula/screen.h"

namespace VNM {

namespace Dracula {

struct GameState {
	uint32 minutes;
	bool flags[164];
	int pendingScene;
	uint16 inSlot;
	int pendingJournal;

	GameState();
	void enterHome();
};

class DraculaEngine : public Engine {
public:
	DraculaEngine(OSystem *system, DisplayMode mode);
	Common::Error run() override;
	bool hasFeature(EngineFeature feature) const override;

private:
	enum View { kOpening, kHome, kEncounter, kStopped, kOutside };
	enum Action { kNone, kLeave, kEnter, kClose, kRestart, kPlay, kPause, kStop };

	const DisplayMode _mode;
	ResourceFile _catalog, _art, _sounds, _scenes;
	Screen _screen;
	Movie _movie;
	Audio::SoundHandle _ambience;
	GameState _state;
	View _view;
	uint32 _seed;
	uint16 _room[10], _address[7], _player[16];

	uint randomBelow(uint limit);
	bool home();
	bool drawHome();
	bool transport();
	bool playButtons();
	bool outside();
	bool playAmbience();
	bool act(uint action);
	bool update();
};

} // End of namespace Dracula

} // End of namespace VNM

#endif // VNM_DRACULA_H
