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

#include "earthrise/earthrise.h"

namespace Earthrise {

bool isRoomPressurized(uint16 room, const GameState &state) {
	if (room == 2)
		return state.flags[kFlagAirlockPressurized];
	if (room == 3)
		return !state.flags[kFlagShuttleBayOpen];
	if (room >= 8 && room <= 31)
		return false;
	static const byte kVacuumRooms[] = {
		34, 37, 38, 39, 40, 55, 56, 59, 66, 67, 77, 78, 85, 99, 100,
		102, 109, 110, 114, 115, 116, 126, 130, 149
	};
	for (uint i = 0; i < ARRAYSIZE(kVacuumRooms); ++i) {
		if (kVacuumRooms[i] == room)
			return false;
	}
	return true;
}

bool Route::drawDecompressionFrame(const IconData &frame, byte depth) {
	const int x = (int16)_state.character.x, y = (int16)_state.character.y;
	// The POW images are 39 rows tall. The original/work/live copies
	// include the fortieth row below each image.
	copy(_room.pixels, _work, x, y, 10, 40);
	if (!compositeFigure3D(_room, frame, x, y, depth, _work))
		return false;
	copy(_work, _live, x, y, 10, 40);
	_host.present();
	return true;
}

bool Route::decompress() {
	CharacterState &actor = _state.character;
	actor.y = actor.y > 3 ? actor.y - 3 : 1;
	const uint16 row = actor.y + 33;
	if (row >= kDepthRowCount)
		return false;
	const byte depth = _state.flags[kFlagOnLadder] ? 7 : _state.depth[row];
	{
		IconData frames[10];
		for (uint i = 0; i < ARRAYSIZE(frames); ++i) {
			if (!_resources.loadIcon("VOLUMEX", numberedResourceName("POW", i + 1), frames[i]))
				return false;
			if (i == 0 && !drawDecompressionFrame(frames[i], depth))
				return false;
		}

		static const GameTextId kDecompressionOpening[] = {
			kTextDecompressionOpening0First, kTextDecompressionOpening1First, kTextDecompressionOpening2First
		};
		uint branch = turboRandom(_state.randomSeed, 5);
		if (branch > 2)
			branch = 0;
		if (!_host.sayRoomText(kDecompressionOpening[branch], branch ? 3 : 2))
			return false;
		for (uint i = 0; i < ARRAYSIZE(frames); ++i) {
			if (!_host.waitRoomDeadline(_host.gameTime() + 80) || !drawDecompressionFrame(frames[i], depth))
				return false;
		}
	}
	actor.direction = kDirectionNone;
	if (!_host.sayRoomText(kTextDecompressionAfterFirst, 5))
		return false;
	return publishCue(kSoundCueTaps) && _host.sayRoomText(kTextDecompressionTerminal) && _host.postGameMenu();
}

bool Route::showEquipmentWarning(int row) {
	// Each equipment warning uses the accent SAYIT and drains prior keys.
	if (!_host.collectRoomKeys())
		return false;
	_host._movementKeys.clear();
	return waitOverRoomWork(row, true);
}

bool Route::batteryWarning(bool lamp) {
	const bool empty = !(lamp ? _state.character.lampPower : _state.character.magnetPower);
	const GameTextId lines[] = {
		lamp ? kTextDaemonLampLowPrefix : kTextDaemonMagnetLowPrefix,
		lamp ? (empty ? kTextDaemonLamp0 : kTextDaemonLamp20) :
				(empty ? kTextDaemonMagnet0 : kTextDaemonMagnet20)
	};
	if (!_host.readRoomLines(lines, ARRAYSIZE(lines)) || !showEquipmentWarning(0))
		return false;
	if (empty)
		_state.flags[lamp ? kFlagLampOn : kFlagMagnetOn] = false;
	return true;
}

bool Route::outOfOxygen() {
	const CharacterState &actor = _state.character;
	const uint row = actor.y + 33U;
	{
		IconData frame;
		if (!_host.readRoomPassage(kTextDaemonOxygen0First, 4) || row >= kDepthRowCount ||
				!_resources.loadIcon("VOLUMEX", "NOAIR", frame))
			return false;

		resetWorkFromRoom();
		if (!compositeFigure3D(_room, frame, (int16)actor.x, (int16)actor.y, _state.depth[row], _work))
			return false;
		copy(_work, _live, (int16)actor.x, (int16)actor.y, 10, 33);
	}
	// DEAMONS:04B8 pushes (1, 1, 2, 0). The override selects text row 2.
	if (!publishCue(kSoundCueTaps) || !showEquipmentWarning(2) || !_host.postGameMenu())
		return false;

	// Restarting or restoring from this menu retires the suspended room.
	_host._roomReplaced = true;
	return false;
}

} // End of namespace Earthrise
