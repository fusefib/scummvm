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

#include "stos/stos.h"
#include "stos/game.h"
#include "stos/saveload.h"

#include "common/events.h"
#include "common/serializer.h"
#include "common/substream.h"
#include "common/system.h"
#include "engines/util.h"

namespace Stos {

StosEngine::StosEngine(OSystem *syst, StosGame *game, int saveSlot, bool fixedCanvas)
	: Engine(syst), _saveSlot(saveSlot), _presenter(syst, fixedCanvas),
	  _game(game), _frameLimiter(syst, 50, false) {
}

StosEngine::~StosEngine() {
}

void StosEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	_game->pause(pause);
	_frameLimiter.pause(pause);
}

bool StosEngine::hasFeature(EngineFeature f) const {
	if (f == kSupportsQuitDialogOverride)
		return _game->overridesQuitDialog();
	return f == kSupportsSavingDuringRuntime || f == kSupportsLoadingDuringRuntime ||
	       f == kSupportsReturnToLauncher;
}

void StosEngine::getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) {
	_game->getHotspotPositions(hotspots);
}

bool StosEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	return _game->canSaveState();
}

bool StosEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	return _game->canLoadState();
}

Common::Error StosEngine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	Common::Serializer ser(nullptr, stream);
	ser.syncVersion(kStosSaveFormatVersion);
	if (ser.err())
		return Common::kWritingFailed;
	return _game->saveState(ser) && !ser.err() ? Common::kNoError : Common::kWritingFailed;
}

Common::Error StosEngine::loadGameStream(Common::SeekableReadStream *stream) {
	if (!stream)
		return Common::kReadingFailed;
	uint32 payloadEnd = 0;
	if (!readStosSavePayloadEnd(*stream, payloadEnd))
		return Common::kReadingFailed;
	Common::SeekableSubReadStream payload(stream, sizeof(uint32), payloadEnd);
	return _game->loadState(payload) ? Common::kNoError : Common::kReadingFailed;
}

Common::Error StosEngine::run() {
	const uint scale = _presenter.scaleY();
	initGraphics(320 * scale, 200 * scale);
	_frameLimiter.initialize();

	Common::Error err = _game->initialize(_presenter);
	if (err.getCode() != Common::kNoError)
		return err;
	if (_saveSlot >= 0) {
		err = loadGameState(_saveSlot);
		if (err.getCode() != Common::kNoError)
			return err;
	}

	while (!shouldQuit()) {
		_frameLimiter.startFrame();
		Common::Event event;
		while (_system->getEventManager()->pollEvent(event) && !shouldQuit())
			_game->handleEvent(event);
		if (shouldQuit())
			break;
		_game->tick();
		_game->render();
		_frameLimiter.delayBeforeSwap();
		_presenter.flush();
	}
	return Common::kNoError;
}

} // namespace Stos
