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

static const uint kBeeTimerInterval = 30;

bool Route::updateBee(bool pressurized) {
	CharacterState &actor = _state.character;
	if (actor.beeIn && _state.beeCounter >= kBeeTimerInterval) {
		++actor.beeIn;
		_state.beeCounter = 0;
	}
	if (actor.beeIn == kBeeCylinderSuffocation40) {
		if (!sayOverRoomWork(kTextDaemonBeeSuffocationFirst, 4, 0, true))
			return false;
		actor.beeIn = kBeeDeadInCylinder50;
	} else if (!pressurized && _state.inventory[kInventoryBee] && !actor.beeIn) {
		if (!sayOverRoomWork(kTextDaemonBeeDecompressionFirst, 2, 0, true))
			return false;
		actor.beeIn = kBeeDeadInJar100;
	} else {
		return true;
	}
	if (!_state.flags[kFlagZeldAlive])
		return true;
	if (!sayOverRoomWork(kTextDaemonBeePenaltyFirst, 2, 0, true))
		return false;
	actor.score = 0;
	_state.pendingScoreFeedback = true;
	return _host.publishRoomEffects() && sayOverRoomWork(kTextDaemonBeeScoreLoss, 1, 0, true);
}

bool Route::beeCommand(const ParsedCommand &parsed, bool &handled) {
	CharacterState &actor = _state.character;
	handled = true;
	const bool toCylinder = parsed.matches("PUT BEE IN CYLINDER");
	if (toCylinder || parsed.matches("PUT BEE IN JAR")) {
		if (!_state.inventory[kInventoryBee] || _state.flags[kFlagBeeUnavailable])
			return sayOverRoomWork(kTextGlobalBeeTransferUnavailable);
		if (actor.beeIn == kBeeDeadInCylinder50 || actor.beeIn == kBeeDeadInJar100)
			return sayOverRoomWork(kTextGlobalBeeTransferBlocked);
		if (!toCylinder) {
			if (!actor.beeIn)
				return sayOverRoomWork(kTextGlobalBeeAlreadyInJar);
			if (!sayOverRoomWork(kTextGlobalBeeToJarFirst, isRoomPressurized(actor.room, _state) ? 2 : 6))
				return false;
			actor.beeIn = kBeeInJar0;
			return true;
		}
		if (!_state.inventory[kInventoryCylinder])
			return sayOverRoomWork(kTextGlobalBeeTransferMissingCylinder);
		if (actor.beeIn)
			return sayOverRoomWork(kTextGlobalBeeAlreadyInCylinder);
		if (!_host.readRoomPassage(kTextGlobalBeeToCylinderFirst, 3))
			return false;
		actor.beeIn = kBeeCylinderTimerStart1;
		_state.beeCounter = 0;
		return waitOverRoomWork(0, false);
	}
	if (parsed.matches("OPEN CYLINDER")) {
		if (!_state.inventory[kInventoryCylinder])
			return sayOverRoomWork(kTextGlobalOpenCylinderMissing);
		if (!actor.beeIn || actor.beeIn == kBeeDeadInJar100)
			return sayOverRoomWork(kTextGlobalOpenCylinderEmptyFirst, 2);
		return sayOverRoomWork(
				actor.beeIn == kBeeDeadInCylinder50 ? kTextGlobalOpenCylinderDeadBeeFirst : kTextGlobalOpenCylinderLiveBeeFirst, 2);
	}
	handled = false;
	return true;
}

} // End of namespace Earthrise
