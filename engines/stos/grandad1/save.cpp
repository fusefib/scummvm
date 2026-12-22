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

#include "stos/saveload.h"

namespace Stos {

namespace Grandad1 {

bool Grandad1Game::canSaveState() const {
	return _presenter && !_titleMode && !_fatalMode && !_endingMode && !_state.gameComplete &&
	       _introTick > 2 && (_panel == kWalking || _panel == kMenu) && _message.empty();
}

bool Grandad1Game::saveState(Common::Serializer &serializer) {
	_state.syncState(serializer);
	return !serializer.err();
}

bool Grandad1Game::loadState(Common::SeekableReadStream &stream) {
	if (stream.size() != 5508)
		return false;
	State candidate;
	Common::Serializer serializer(&stream, nullptr);
	serializer.setVersion(kStosSaveFormatVersion);
	candidate.syncState(serializer);
	if (serializer.err() || stream.eos() || stream.pos() != stream.size() || !candidate.isValid())
		return false;
	if (!loadRoomAssets(candidate.currentRoom))
		return false;
	_state = candidate;
	if (_shockStep >= 0 && _shockStep < kShockSteps)
		_music.playPsgPreset(); // A host load cancels the repeating shock envelope.
	resetTransientUi();
	resetHeldInput();
	_titleMode = false;
	_introTick = 3; // Resume without replaying the plot or room entry.
	_sceneDirty = true;
	return true;
}

} // namespace Grandad1

} // namespace Stos
