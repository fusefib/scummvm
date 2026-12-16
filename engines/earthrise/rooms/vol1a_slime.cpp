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
#include "common/util.h"

// ROOM12 landing-site slime and the cake that distracts it.

namespace Earthrise {

bool Route::slimeAttack() {
	{
		IconData frames[18];
		if (!loadFrames(roomResourceArchive(12), "R12S", frames, ARRAYSIZE(frames)) ||
				!_host.sayRoomText(kTextRoom12FatalInitialFirst, 3))
			return false;
		if (!showSlimeFrames(frames, ARRAYSIZE(frames), 86, 94, 14, 39, 50))
			return false;

		if (!_host.sayRoomText(kTextRoom12FatalMotion))
			return false;
		static const GameTextId kAttackMessages[] = {
			kTextRoom12FatalPulse1First, kTextRoom12FatalPulse2First, kTextRoom12FatalPulse3First
		};
		for (uint pulse = 0; pulse < 5; ++pulse) {
			for (uint cycle = 0; cycle < 3; ++cycle) {
				if (!showSlimeFrames(frames + 14, 4, 86, 94, 14, 39, 50))
					return false;
			}
			if (pulse < ARRAYSIZE(kAttackMessages) && !_host.sayRoomText(kAttackMessages[pulse], pulse == 1 ? 3 : 2))
				return false;
		}
	}
	if (!_host.sayRoomText(kTextRoom12FatalFinalFirst, 5))
		return false;
	return publishCue(kSoundCueTaps) && _host.sayRoomText(kTextRoom12FatalTaps) && _host.postGameMenu();
}

bool Route::showSlimeFrames(const IconData frames[], uint count,
		int xPacked, int y, int widthPacked, int height, uint milliseconds) {
	for (uint i = 0; i < count; ++i) {
		if (!draw(_work, frames[i], xPacked, y))
			return false;
		copy(_work, _live, xPacked, y, widthPacked, height);
		if (!_host.roomHold(milliseconds))
			return false;
	}
	return true;
}

bool Route::throwCake() {
	IconData frames[16];
	CharacterState &actor = _state.character;
	if (!loadFrames(roomResourceArchive(12), "R12KM", frames, 12) ||
			!walkManually(actor.y > 124 ? kDirectionUp : kDirectionDown, ABS((int)actor.y - 124)) ||
			!walkManually(actor.x > 76 ? kDirectionLeft : kDirectionRight, ABS((int)actor.x - 76)))
		return false;
	actor.figureCount = 1;
	if (!walkManually(kDirectionRight, 1) || !showSlimeFrames(frames, 12, 79, 115, 21, 26, 50) ||
			!_host.sayRoomText(kTextRoom12CakeHit) || !loadFrames(roomResourceArchive(12), "R12MF", frames, 16) ||
			!showSlimeFrames(frames, 16, 88, 94, 9, 40, 75))
		return false;
	copy(_work, _room.pixels, 88, 94, 9, 10);
	for (uint pulse = 0; pulse < 2; ++pulse) {
		for (uint cycle = 0; cycle < 3; ++cycle) {
			if (!showSlimeFrames(frames + 11, 5, 88, 94, 9, 40, 50))
				return false;
		}
		if (!pulse && !_host.sayRoomText(kTextRoom12SlimeSweetTooth))
			return false;
	}

	if (!loadFrames(roomResourceArchive(12), "R12MM", frames, 14) ||
			!showSlimeFrames(frames, 6, 87, 123, 11, 34, 150) ||
			!showSlimeFrames(frames + 6, 8, 89, 141, 17, 38, 150) ||
			!_host.sayRoomText(kTextRoom12SlimeFinalFirst, 2))
		return false;
	// The room background keeps MM13. Work and live retain the final MM14 frame.
	if (!draw(_room.pixels, frames[12], 89, 141))
		return false;
	_state.flags[kFlagSlimeAlive] = false;
	_state.inventory[kInventoryCake] = false;
	scoreOnce(20, kScoreFeedSlimeCake);
	return true;
}

} // End of namespace Earthrise
