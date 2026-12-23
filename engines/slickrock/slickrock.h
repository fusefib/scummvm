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

#ifndef SLICKROCK_SLICKROCK_H
#define SLICKROCK_SLICKROCK_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/queue.h"
#include "common/rect.h"
#include "engines/engine.h"
#include "slickrock/congo/branch.h"
#include "slickrock/congo/inventory.h"
#include "slickrock/congo/midi.h"
#include "slickrock/hyperman/balloon.h"
#include "slickrock/hyperman/mine.h"
#include "slickrock/script.h"
#include "slickrock/sound.h"
#include "slickrock/srf.h"
#include "slickrock/stage.h"
#include "slickrock/state.h"

namespace Graphics {
struct Surface;
}

namespace Video {
class VideoDecoder;
}

namespace SlickRock {

bool readModuleData(const char *fileName, uint segment, uint offset, byte *dst, uint length);

class CongoSave;

class SlickRockEngine : public Engine {
public:
	SlickRockEngine(OSystem *system, bool congo);
	~SlickRockEngine() override;
	Common::Error run() override;
	bool hasFeature(EngineFeature feature) const override;
	void pauseEngineIntern(bool pause) override;
	void syncSoundSettings() override;

	Srf &srf() { return _srf; }
	Mine &mine() { return _mine; }
	Inventory &inventory() { return _inventory; }
	bool isCongo() const { return _congo; }
	uint32 scriptSerial() const { return _serial; }
	uint32 now() const;
	int32 value(const Common::String &name) const { return _state.value(name); }
	bool windowActive() const;
	bool updateMovie(bool sprite);
	void nudgeMouse() { _mousePending = true; }
	const Common::Rect &movieWindow() const { return _window; }
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveAutosaveCurrently() override { return false; }
	Common::Error loadGameState(int slot) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	uint32 send(Cue &cue);
	void post(const Cue &cue);

private:
	struct Scene {
		Scene() : id(0) {}
		uint16 id;
		Common::String group;
		Common::SharedPtr<Script> script;
	};

	const bool _congo;
	uint32 _pauseStart, _pausedTime;
	Srf _srf;
	State _state;
	Stage _stage;
	Inventory _inventory;
	Sound _sound;
	Midi _midi;
	Mine _mine;
	Balloon _balloon;
	Common::Array<Scene> _scenes;
	Common::Queue<Cue> _posts;
	uint32 _serial;
	uint _depth;
	bool _changing, _mousePending;
	PauseToken _panelPause;
	Common::SharedPtr<CongoSave> _restore;
	Common::Error _failure;

	Video::VideoDecoder *_movie;
	Common::Rect _window;
	Common::SharedPtr<Cue> _movieEnd;
	uint16 _movieId;
	bool _spriteMovie, _holdSprites, _spriteWait;
	Common::SharedPtr<Cue> _heldSprite;
	Common::HashMap<uint16, Common::SharedPtr<Cue>> _spriteReturns;
	Branch _branch;
	int _firstFrame;
	Common::Array<byte> _scaledFrame;

	bool poll();
	uint32 dispatch(const Cue &cue);
	void enter(uint16 id, const Common::String &group);
	void leave(uint index);
	uint32 play(const Common::String &command, const Cue &cue);
	uint32 desk(const Common::String &command, const Cue &cue);
	bool syncCongo(Common::Serializer &s);
	void restoreCongo();
	uint32 movie(const Common::String &command, const Cue &cue, bool sprite);
	bool drawMovie(const Graphics::Surface &frame);
	void closeMovie();
	void setValue(const char *name, int value);
	void showMovieRegion(bool show);
};

} // End of namespace SlickRock

#endif // SLICKROCK_SLICKROCK_H
