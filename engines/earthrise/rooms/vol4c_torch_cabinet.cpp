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

// ROOM73 office cabinet and welding torch.

namespace Earthrise {

bool Route::prepareTorchRoom(uint16 from) {
	if (!loadHeldImages("R73D", 12, 32, 50, 1, true) || !loadHeldImages("R73C", 6, 28, 39, 1, true))
		return false;
	for (uint row = 1; row < kDepthRowCount; ++row)
		_state.depth[row] = row <= 123 ? 12 : row <= 142 ? 10 : row <= 145 ? 8 : row <= 147 ? 6 : 4;
	_state.top = 85;
	if (from == 71)
		_state.character.setPosition(54, 86);
	return true;
}

bool Route::drawTorchRoomEntry() {
	if (!_state.flags[kFlagArchiveDoorOpen]) {
		IconData mask;
		if (!_resources.loadIcon(roomResourceArchive(73), "R73ATRC", mask) || !drawAttributes(mask, 50, 113) ||
				!draw(_room.pixels, _images[11].icon, 50, 71))
			return false;
	}
	return !_state.flags[kFlagTorchCabinetOpen] || draw(_room.pixels, _images[12].icon, 134, 122);
}

bool Route::torchRoomCommand(const ParsedCommand &parsed) {
	if (parsed.matches("LOOK PICTURE")) {
		const bool far = !atPosition(35, 96, 5);
		return sayOverRoomWork(far ? kTextRoom73PictureFarFirst : kTextRoom73PictureNearFirst, far ? 5 : 4);
	}
	if (parsed.matches("PRESS BUTTON")) {
		if (!atPosition(63, 89, 5))
			return sayOverRoomWork(farText());
		const bool open = !_state.flags[kFlagArchiveDoorOpen];
		IconData mask;
		if (!_resources.loadIcon(roomResourceArchive(73), open ? "R73ATRO" : "R73ATRC", mask))
			return false;
		resetWorkFromRoom();
		if (!drawAttributes(mask, 50, 113) ||
				!playDoorToCompletion(0, 12, 50, 71, open, open ? kSoundCueOpenLock : kSoundCueCloseLock))
			return false;
		_state.flags[kFlagArchiveDoorOpen] = open;
		return true;
	}
	const bool far = !atPosition(135, 126, 12);
	const bool cabinetOpen = _state.flags[kFlagTorchCabinetOpen];
	const bool carried = _state.inventory[kInventoryTorch];
	if (parsed.matches("LOOK CABINET")) {
		if (far)
			return sayOverRoomWork(farText());
		if (!cabinetOpen)
			return sayOverRoomWork(kTextRoom73CabinetClosed);
		const GameTextId lines[] = {
			kTextRoom73CabinetOpenPrefix,
			carried ? kTextRoom73CabinetOpenEmptySecond : kTextRoom73CabinetOpenTorchSecond
		};
		return _host.readRoomLines(lines, ARRAYSIZE(lines)) && waitOverRoomWork(0, false);
	}
	if (parsed.matches("CABINET")) {
		const bool open = parsed.matches("OPEN");
		if (open || parsed.matches("CLOSE")) {
			if (far)
				return sayOverRoomWork(farText());
			if (cabinetOpen == open)
				return sayOverRoomWork(open ? kTextRoom73CabinetAlreadyOpen : kTextRoom73CabinetAlreadyClosed);
			if (!playDoorToCompletion(12, 6, 134, 122, open, open ? kSoundCueOpenCabinet : kSoundCueCloseCabinet))
				return false;
			_state.flags[kFlagTorchCabinetOpen] = open;
			return true;
		}
	}
	if (parsed.matches("TAKE TORCH")) {
		if (carried)
			return sayOverRoomWork(kTextRoom73TorchAlreadyHeld);
		if (!cabinetOpen)
			return sayOverRoomWork(kTextRoom73TorchNotVisible);
		if (far)
			return sayOverRoomWork(farText());
		if (!sayOverRoomWork(kTextRoom73TakeTorchSuccess))
			return false;
		scoreOnce(15, kScoreTakeTorch);
		_state.inventory[kInventoryTorch] = true;
		return true;
	}
	if (!carried && parsed.matches("LOOK TORCH"))
		return sayOverRoomWork(kTextRoom73LookTorch);
	return commonCommand(parsed);
}

} // End of namespace Earthrise
