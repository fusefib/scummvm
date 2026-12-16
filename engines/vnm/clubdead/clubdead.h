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

#ifndef VNM_CLUBDEAD_H
#define VNM_CLUBDEAD_H

#include "audio/mixer.h"
#include "common/random.h"
#include "engines/engine.h"
#include "vnm/clubdead/font.h"
#include "vnm/clubdead/scenario.h"
#include "vnm/screen.h"

namespace VNM {

namespace ClubDead {

class ClubDeadEngine : public Engine {
public:
	ClubDeadEngine(OSystem *system, bool mac);
	Common::Error run() override;
	bool hasFeature(EngineFeature feature) const override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error saveGameState(int slot, const Common::String &desc, bool isAutosave = false) override;
	Common::Error loadGameState(int slot) override;

private:
	enum Action {
		kNone, kClose, kRestart, kHelp, kPlay, kPause, kStop, kRewind, kForward, kSeek, kHold,
		kNextMessage, kRestore,
		// Leave room for the tool's own controls, including PDA links.
		kWait = 256, kBag, kChips, kJournal, kMail, kGuide, kMainHelp, kDisk, kRoute
	};

	enum Option { kLiftEffects, kLiftMusic, kGameEffects, kGameMusic, kAnimations, kOptionCount };
	bool _options[kOptionCount];

	const bool _mac;
	uint _volume;
	ResourceFile _catalog, _art, _scenes, _sounds;
	Screen _screen;
	Scenario _scenario;
	Common::RandomSource _rng;
	Audio::SoundHandle _ambience;
	bool _atCheckpoint, _restored, _promptSave;
	Graphics::Surface _diskThumbnail;
	int _lastSlot;
	Common::String _lastName;
	uint _journalPage;
	uint16 _ambientSounds[6], _toolSounds[8];
	PanelFont _clockFont;
	uint16 _clock[15];
	Graphics::ManagedSurface _clockBack;
	uint32 _waitStart, _waitTarget;
	int _waitStep;
	uint16 _root[6], _nav[6], _room[7], _player[17], _tools[18];

	bool captureThumbnail(Graphics::Surface &thumb);
	bool disclaimer();
	bool newGame();
	bool readRoom();
	bool death(uint &action);
	bool victory();
	byte channelVolume() const;
	bool playSound(uint16 id, Audio::SoundHandle *handle, Audio::Mixer::SoundType type = Audio::Mixer::kSFXSoundType);
	bool playEffect(uint16 id);
	bool readRoomSounds();
	bool playAmbience();
	bool updateRoom();
	bool roomResources(const Scenario &state, uint16 &still, uint16 &exits);
	bool drawRoom(uint tool = kNone);
	bool drawTools(uint tool = kNone, bool locked = false);
	bool useTool(uint &action);
	bool guide(Audio::SoundHandle &voice, uint &action);
	bool diskAccess();
	bool toolInput(const Common::Event &event, uint &action, bool busy = false);
	bool handleShortcut(const Common::Event &event, bool *redrawDisk = nullptr);
	bool fileCommand(uint action);
	bool confirmLeave();
	bool mainHelp(Audio::SoundHandle &voice);
	bool openPanel(uint16 animation, uint16 still, Graphics::ManagedSurface *room = nullptr);
	bool access(uint &action);
	void moveItem(const Common::Rect &from, const Common::Rect &to, bool exchange);
	bool inventory(Audio::SoundHandle &voice, uint &action);
	bool mailButtons(const uint16 *panel);
	bool mail(Audio::SoundHandle &voice, uint &action);
	bool journal(Audio::SoundHandle &voice, uint &action);
	bool chipman(Audio::SoundHandle &voice, uint &action);
	bool drawFields(const uint16 *fields, uint count, const Common::String &text);
	uint roomInput(const Common::Event &event);
	void finishWait();
	bool updateClock();
	bool drawClock();
	bool liftFilm(uint16 still, uint &action);
	bool elevator();
	bool cabinTools(const uint16 *lift, uint &action, Graphics::ManagedSurface &closed);
	bool waitForLiftButton(uint16 id, uint &action);
	bool pickFloor(const uint16 *lift, uint &action);

	struct Frame {
		int16 x, y;
		uint16 ticks, bitmap;

		bool readImage(ResourceFile &art, Graphic &image) const;
		bool draw(Graphics::Surface &dst, const Graphic &image) const;
	};

	bool readFrames(uint16 id, Common::Array<Frame> &frames);
	bool animate(uint16 id, bool reverse, uint16 cues, const Graphics::Surface &background, bool travel = false);
	bool transport();
	bool playButtons(uint mode);
	enum { kMedlabFilm = 82, kWinningFilm = 112 };
	enum Film { kTitle, kConversation, kMessage, kCredits, kEnding };
	bool filmInput(Film type, uint mode, bool &skipPressed, uint last, uint &target, uint &action);
	bool playFilm(Screen &screen, const Common::Path &name, Film type, uint &action,
			Common::Point pos = Common::Point());
};

} // End of namespace ClubDead

} // End of namespace VNM

#endif // VNM_CLUBDEAD_H
