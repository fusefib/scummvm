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

#ifndef STOS_STOS_H
#define STOS_STOS_H

#include "common/ptr.h"
#include "engines/engine.h"
#include "graphics/framelimiter.h"
#include "stos/presenter.h"

namespace Stos {

class StosGame;

class StosEngine : public Engine {
public:
	StosEngine(OSystem *syst, StosGame *game, int saveSlot, bool fixedCanvas);
	~StosEngine() override;
	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;
	void getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) override;
	HotspotKeyMode hotspotsKeyMode() const override { return kHotspotKeyModeHold; }
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;

protected:
	void pauseEngineIntern(bool pause) override;

private:
	const int _saveSlot;
	StosPresenter _presenter;
	Common::ScopedPtr<StosGame> _game;
	Graphics::FrameLimiter _frameLimiter;
};

} // namespace Stos

#endif // STOS_STOS_H
