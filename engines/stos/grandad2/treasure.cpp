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

#include "stos/grandad2/game.h"
#include "stos/grandad2/audio_ids.h"

#include "common/util.h"

namespace Stos {

namespace Grandad2 {

struct Clue {
	RoomId room;
	TextId message;
	byte target;
	byte flagX;
	bool updateLiveGrid;
};

static const Clue kClues[] = {
	{kRoomMenagerie,   kTextStepClue,    5,  0, false},
	{kRoomCloakroom,   kTextPictureClue, 7,  0, true},
	{kRoomPagoda,      kTextPhoneClue,   5, 20, true},
	{kRoomOffice,      kTextOfficeClue,  9,  0, true},
	{kRoomFishingPond, kTextFisherClue,  2, 20, true},
	{kRoomForest,      kTextFigureClue,  7,  0, false},
	{kRoomCaribbean,   kTextChestClue,   5,  0, false},
	{kRoomAztec,       kTextFenceClue,   4,  0, false}
};

bool Grandad2Game::treasureTrail() {
	const int room = _state.currentRoom;
	const int target = _state.targetCode;
	if (room == kRoomArk && (target == 4 || target == 5)) {
		_state.replaceHotspotCode(4, 5);
		say(kTextTreasureNote);
		return true;
	}

	// The note starts the trail. Each clue unlocks the next through a cell in row zero.
	bool previousFound = _state.roomHotspotGrid[kRoomArk][18][4] == 5;
	for (uint i = 0; i < ARRAYSIZE(kClues); ++i) {
		const Clue &clue = kClues[i];
		byte &flag = _state.roomHotspotGrid[clue.room][clue.flagX][0];
		if (clue.room != room || clue.target != target) {
			previousFound = flag == 1;
			continue;
		}
		if (!previousFound)
			return false;

		if (!clue.updateLiveGrid)
			say(clue.message);
		if (!flag) {
			if (clue.updateLiveGrid)
				_state.fillRoomRect(room, clue.flagX, 0, clue.flagX, 0, 1);
			else
				flag = 1;
			_state.score += 10;
		}
		if (clue.updateLiveGrid)
			say(clue.message);
		return true;
	}

	if (room != kRoomUnderwater || target != 7 || !previousFound || _state.roomHotspotGrid[kRoomUnderwater][20][0])
		return false;

	say(kTextFindGoldKey);
	_state.roomHotspotGrid[kRoomUnderwater][20][0] = 1;
	_state.inventory.add(kItemGoldKey);
	_state.score += 10;
	return true;
}

void Grandad2Game::openTreasureChest() {
	say(kTextUnlockChest);
	_state.inventory.remove(kItemGoldKey);
	_state.replaceHotspotCode(5, 6);
	_state.score += 10;
	_samples.play(kG2SfxSqueakDoor);
}

void Grandad2Game::takeSandwiches(byte replacement) {
	captureSceneBackdrop();
	takeItem(replacement, 15);

	// The pickup sound continues over the final panel.
	clearMovementInput();
	_endingMode = true;
	_panel = kWalking;
	_awaitConfirmRelease = false;
	_message.clear();
	_sceneDirty = true;
}

} // namespace Grandad2

} // namespace Stos
