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
#include "stos/saveload.h"

namespace Stos {

namespace Grandad2 {

bool Grandad2Game::canSaveState() const {
	return _presenter && !_titleMode && !_fatalMode && !_endingMode && !_awaitConfirmRelease &&
	       (_panel == kWalking || _panel == kMenu);
}

bool Grandad2Game::canLoadState() const {
	return _presenter && !hasGuardedSelection() && !hasBlockingMessage() && !_awaitConfirmRelease;
}

bool Grandad2Game::saveState(Common::Serializer &serializer) {
	_state.syncState(serializer);
	return !serializer.err();
}

bool Grandad2Game::loadState(Common::SeekableReadStream &stream) {
	if (!canLoadState() || stream.size() != 7708)
		return false;
	State candidate;
	Common::Serializer serializer(&stream, nullptr);
	serializer.setVersion(kStosSaveFormatVersion);
	candidate.syncState(serializer);
	if (serializer.err() || stream.eos() || stream.pos() != stream.size() || !candidate.isValid())
		return false;
	if (!loadRoomAssets(candidate.currentRoom))
		return false;

	// Resume the saved grid without replaying the room's puzzle setup.
	_state = candidate;
	resetTransientUi();
	_titleMode = false;
	_music.stop();
	_samples.stop();
	_ambient.reset();
	startRoomPresentation();
	_sceneDirty = true;
	return true;
}

} // namespace Grandad2

} // namespace Stos
