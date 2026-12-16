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

#ifndef VNM_VNM_H
#define VNM_VNM_H

#include "engines/engine.h"
#include "common/platform.h"

namespace VNM {

enum GameId { kGameWiener, kGameIndian, kGameOrpheo };

class Clock;
class Script;

class VNMEngine : public Engine {
public:
	VNMEngine(OSystem *system, GameId game, bool alphaDissolves, Common::Platform platform = Common::kPlatformWindows);

	Common::Error run() override;
	bool hasFeature(EngineFeature feature) const override;
	int getAutosaveSlot() const override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveAutosaveCurrently() override;
	Common::Error saveGameState(int slot, const Common::String &desc, bool isAutosave) override;
	Common::Error loadGameState(int slot) override;

protected:
	void pauseEngineIntern(bool pause) override;

private:
	const GameId _game;
	const Common::Platform _platform;
	const bool _alphaDissolves;
	// Borrowed from run() only while its session is alive.
	Clock *_clock;
	Script *_script;
};

} // End of namespace VNM

#endif // VNM_VNM_H
