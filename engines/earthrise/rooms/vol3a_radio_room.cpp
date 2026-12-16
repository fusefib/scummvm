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

// ROOM35 communications equipment and radio contact with Earth.

namespace Earthrise {

bool Route::prepareRadioRoom(uint16 from) {
	setDepthBands(1, 138, 142, 154);
	if (!loadHeldImages("R35RAD", kRadioDisplayFrames, 16, 18, 1, true) ||
			!loadHeldImages("R35PAN", kRadioDisplayFrames, 6, 21, 1, true) ||
			!loadHeldImages("R35CHT", kRadioDisplayFrames, 18, 26, 1, true) ||
			!loadHeldImages("R35DA", kRadioDoorFrames, 24, 61, 1, true) || !loadHeldImages("R35DB", kRadioDoorFrames, 22, 62, 1, true))
		return false;
	_state.left = 14;
	_state.right = 134;
	_radiationFrame = _radiationStep = 1;
	CharacterState &actor = _state.character;
	if (from == 33 || from == 36) {
		actor.setPosition(from == 33 ? 134 : 14, 102);
		if (from == 33)
			actor.direction = actor.lastDirection = kDirectionLeft;
	}
	return true;
}

bool Route::updateRadioRoom() {
	if (++_state.panelCounter == 4) {
		_state.panelCounter = 0;
		if (++_state.panelFrame > kRadioDisplayFrames)
			_state.panelFrame = 1;
		_radiationFrame += _radiationStep;
		if (_radiationFrame == 1 || _radiationFrame == kRadioDisplayFrames)
			_radiationStep = -_radiationStep;
	}
	const uint frame = _state.panelFrame - 1;
	return draw(_work, _images[_radiationFrame - 1].icon, 75, 75) &&
			draw(_work, _images[2 * kRadioDisplayFrames + frame].icon, 11, 120) &&
			draw(_work, _images[kRadioDisplayFrames + frame].icon, 42, 98);
}

bool Route::moveRadioRoom() {
	CharacterState &actor = _state.character;
	if (actor.y >= 98 && actor.y <= 105 && (actor.x < _state.left || actor.x > _state.right))
		return changeRoom(actor.x < _state.left ? 36 : 33);
	return updateDoorPair(actorSpecial(), kRadioLeftDoorBank, kRadioDoorFrames, 22, 81, 123, 80);
}

bool Route::radioRoomCommand(ParsedCommand &parsed) {
	if (parsed.matches("REPORT") || parsed.matches("CONTACT")) {
		if (!parsed.addWord("TALK"))
			return false;
	}
	const bool transmit = parsed.matches("TALK EARTH") || parsed.matches("TALK GUILD") ||
			parsed.matches("USE RADIO") || parsed.matches("RADIO EARTH");
	if (!transmit)
		return commonCommand(parsed);
	if (!atPosition(75, 121, 8))
		return sayOverRoomWork(farText());
	if (!_state.flags[kFlagAntennaPowered])
		return sayOverRoomWork(kTextRoom35AntennaNotReadyFirst, 5);
	if (_state.character.scored[kScoreRadioReport])
		return sayOverRoomWork(kTextRoom35ReportRepeated);
	if (!sayOverRoomWork(kTextRoom35ReportFirst, 4))
		return false;
	scoreOnce(5, kScoreRadioReport);
	return true;
}

} // End of namespace Earthrise
