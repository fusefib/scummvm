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

#include "stos/grandad1/game.h"

namespace Stos {

namespace Grandad1 {

void Grandad1Game::tearBookCover() {
	if (!_state.secretPassageOpen())
		return say(kTextNothingHappens);

	_state.replaceHotspotCode(kBeadleBook, kTornCover);
	_state.score += 10;
	_music.playTune(_musicBank, 1);
	say(kTextTearBookCover);
}

void Grandad1Game::lookAtBasket() {
	const bool coverTorn = _state.roomHotspotGrid[kRoomLounge][2][2] == kTornCover;
	if (!coverTorn)
		return say(kTextHangingBaskets);

	_state.replaceHotspotCode(kMiddleBasket, kBasketNote);
	_state.score += 10;
	say(kTextBasketClue);
}

void Grandad1Game::lookAtDrainpipe() {
	const bool readBasketNote = _state.roomHotspotGrid[kRoomConservatory][5][4] == kBasketNote;
	if (!readBasketNote)
		return say(kTextDrainpipe);

	_state.replaceHotspotCode(kDrainpipe, kDrainpipeNote);
	_state.score += 10;
	say(kTextDrainpipeNote);
}

void Grandad1Game::digUpNote() {
	const bool readDrainpipeNote = _state.roomHotspotGrid[kRoomFrontGarden][20][0] == kDrainpipeNote;
	if (!readDrainpipeNote)
		return say(kTextNothingHappens);

	_state.replaceHotspotCode(kDaffodils, kDaffodilNote);
	_state.score += 10;
	say(kTextDigUpNote);
}

void Grandad1Game::lookAtPainting() {
	const bool dugUpNote = _state.roomHotspotGrid[kRoomBackGarden][20][0] == kDaffodilNote;
	if (!dugUpNote)
		return say(kTextPainting);

	_state.replaceHotspotCode(kPainting, kPaintingNote);
	_state.score += 10;
	say(kTextPaintingNote);
}

void Grandad1Game::lookAtPlant() {
	const bool readPaintingNote = _state.roomHotspotGrid[kRoomGalleryWest][13][6] == kPaintingNote;
	if (!readPaintingNote)
		return say(kTextRubberPlant);

	_state.inventory.add(kItemGoldKey);
	_state.replaceHotspotCode(kRubberPlant, 1);
	_state.score += 20;
	_music.playTune(_musicBank, 1);
	say(kTextGoldKeyUnderPlant);
}

} // namespace Grandad1

} // namespace Stos
