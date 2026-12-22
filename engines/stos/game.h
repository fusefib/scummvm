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

#ifndef STOS_GAME_H
#define STOS_GAME_H

#include "common/error.h"
#include "common/events.h"
#include "common/serializer.h"
#include "graphics/hotspot_renderer.h"

namespace Stos {

class StosPresenter;

class StosGame {
public:
	virtual ~StosGame() {}
	virtual Common::Error initialize(StosPresenter &presenter) = 0;
	virtual void handleEvent(const Common::Event &event) = 0;
	virtual void tick() = 0;
	virtual void render() = 0;
	virtual void pause(bool paused) = 0;
	virtual void getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) const {}
	virtual bool overridesQuitDialog() const { return false; }

	virtual bool canSaveState() const = 0;
	virtual bool canLoadState() const = 0;
	virtual bool saveState(Common::Serializer &serializer) = 0;
	virtual bool loadState(Common::SeekableReadStream &stream) = 0;
};

} // namespace Stos

#endif
