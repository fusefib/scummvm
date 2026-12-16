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

#ifndef EARTHRISE_FIGURES_H
#define EARTHRISE_FIGURES_H

#include "earthrise/game_state.h"
#include "earthrise/resources.h"

#include "common/array.h"
#include "common/scummsys.h"

namespace Earthrise {

static const byte kFigureTransparent = 0xFF;

/** PLI/PLH-equivalent player tables populated from VOLUMEX. */
class PlayerFigureSet {
public:
	bool load(ResourceManager &resources);
	const IconData *iconFor(byte group, uint16 phase, bool helmet, bool inHub) const;

private:
	Common::Array<IconData> _icons;
};

byte playerDirectionGroup(uint16 lastDirection, bool forcedGroup = false);
/** Check the complete packed-pair image before modifying a scene. */
bool validateFigurePixels(const IconData &icon);

/** Reproduce DRAWIMAGE3D's transparent packed-pair priority operation. */
bool compositeFigure3D(const RoomData &room, const IconData &icon,
					   int xPacked, int y, byte depth, Common::Array<byte> &frame);

bool renderPlayerFigure(const PlayerFigureSet &figures,
						const GameState &state, const RoomData &room,
						Common::Array<byte> &frame);

} // End of namespace Earthrise

#endif // EARTHRISE_FIGURES_H
