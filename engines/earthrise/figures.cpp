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

#include "earthrise/figures.h"

#include "common/str.h"
#include "common/util.h"

namespace Earthrise {

namespace {

static const byte kDirectionGroups[kDirectionCount] = {0, 4, 3, 1, 2, 2, 2, 1, 1};

struct FigureTable {
	char prefix[4];
	byte groups, frames, height;

	uint count() const { return groups * frames * 2; }
};

static const FigureTable kFigureTables[] = {
	{"", 5, 7, 33},
	{"HUB", 4, 3, 16}
};

} // End of anonymous namespace

bool validateFigurePixels(const IconData &icon) {
	if ((icon.width & 1) || icon.pixels.size() != (uint)icon.width * icon.height)
		return false;
	for (uint y = 0; y < icon.height; ++y) {
		for (uint x = 0; x < icon.width; x += 2) {
			const bool leftTransparent = icon.pixels[y * icon.width + x] == kFigureTransparent;
			const bool rightTransparent = icon.pixels[y * icon.width + x + 1] == kFigureTransparent;
			if (leftTransparent != rightTransparent)
				return false;
		}
	}
	return true;
}

bool PlayerFigureSet::load(ResourceManager &resources) {
	_icons.clear();
	_icons.resize(kFigureTables[0].count() + kFigureTables[1].count());
	uint index = 0;
	for (uint i = 0; i < ARRAYSIZE(kFigureTables); ++i) {
		const FigureTable &table = kFigureTables[i];
		for (uint group = 0; group < table.groups; ++group) {
			for (uint frame = 1; frame <= table.frames; ++frame) {
				for (uint helmet = 0; helmet <= 1; ++helmet) {
					IconData &icon = _icons[index++];
					const Common::String name = Common::String::format("%s%c%s%u", table.prefix,
							"LTFBA"[group], helmet ? "H" : "", frame);
					if (!resources.loadIcon("VOLUMEX", name, icon) || icon.width != 20 ||
							icon.height != table.height || !validateFigurePixels(icon)) {
						_icons.clear();
						return false;
					}
				}
			}
		}
	}
	return true;
}

const IconData *PlayerFigureSet::iconFor(byte group, uint16 phase, bool helmet, bool inHub) const {
	static const byte kHubFrames[] = {1, 1, 2, 2, 3, 3, 2, 2};
	const FigureTable &table = kFigureTables[inHub];
	if (_icons.empty() || group < 1 || group > table.groups || phase < 1 || phase > 8)
		return nullptr;
	// A held MOVE can carry phase 8 out of a hub. In the contiguous DOS
	// tables it selects the next seven-frame group's first pair, then PLH.
	const uint frame = inHub ? kHubFrames[phase - 1] : phase;
	const uint start = inHub ? kFigureTables[0].count() : 0;
	return &_icons[start + ((group - 1) * table.frames + frame - 1) * 2 + (helmet ? 1 : 0)];
}

byte playerDirectionGroup(uint16 lastDirection, bool forcedGroup) {
	if (forcedGroup)
		return 5;
	if (lastDirection < kDirectionUp || lastDirection > kDirectionUpLeft)
		return 0;
	return kDirectionGroups[lastDirection];
}

bool compositeFigure3D(const RoomData &room, const IconData &icon,
					   int xPacked, int y, byte depth, Common::Array<byte> &frame) {
	if (room.pixels.size() != (uint)kScreenWidth * kScreenHeight ||
		icon.pixels.size() != (uint)icon.width * icon.height ||
		(icon.width & 1) || depth > 15)
		return false;

	if (frame.size() != (uint)kScreenWidth * kScreenHeight)
		frame = room.pixels;

	for (uint sourceY = 0; sourceY < icon.height; ++sourceY) {
		const int destinationY = y + (int)sourceY;
		for (uint sourceX = 0; sourceX < icon.width; sourceX += 2) {
			const byte left = icon.pixels[sourceY * icon.width + sourceX];
			const byte right = icon.pixels[sourceY * icon.width + sourceX + 1];
			const bool leftTransparent = left == kFigureTransparent;
			const bool rightTransparent = right == kFigureTransparent;
			if (leftTransparent && rightTransparent)
				continue;
			if (leftTransparent != rightTransparent)
				return false;

			const int destinationPackedX = xPacked + (int)(sourceX / 2);
			const int destinationX = destinationPackedX * 2;
			if (destinationPackedX < 0 || destinationPackedX >= kScreenWidth / 2 ||
				destinationY < 0 || destinationY >= kScreenHeight)
				continue;
			if (depth > room.priorityAt((uint16)destinationX, (uint16)destinationY))
				continue;
			frame[destinationY * kScreenWidth + destinationX] = left;
			frame[destinationY * kScreenWidth + destinationX + 1] = right;
		}
	}
	return true;
}

bool renderPlayerFigure(const PlayerFigureSet &figures, const GameState &state,
                        const RoomData &room, Common::Array<byte> &frame) {
	const byte group = playerDirectionGroup(state.character.lastDirection, state.flags[kFlagOnLadder]);
	const IconData *icon = figures.iconFor(group, state.character.figureCount, state.flags[kFlagHelmetWorn], state.inHub);
	if (!icon)
		return false;

	byte depth = 7;
	if (!state.inHub && !state.flags[kFlagOnLadder]) {
		// COMSUBS:497A..4986 adds to PY as a native word.
		const uint16 depthIndex = (uint16)(state.character.y + 33);
		if (depthIndex >= kDepthRowCount || state.depth[depthIndex] > 15)
			return false;
		depth = state.depth[depthIndex];
	}

	return compositeFigure3D(room, *icon, (int16)state.character.x, (int16)state.character.y,
	                         depth, frame);
}

} // End of namespace Earthrise
