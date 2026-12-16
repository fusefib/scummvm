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

#ifndef EARTHRISE_SAVEGAME_H
#define EARTHRISE_SAVEGAME_H

#include "earthrise/game_state.h"
#include "earthrise/user_keys.h"

namespace Earthrise {

// ERST header followed by F, C, INV and the ten Pascal user key strings.
enum {
	kPortableSaveHeaderSize = 4 + 2 + 4 + 4, // Magic, version, payload size, CRC.
	// Nineteen native words, SCORED[1..65] and the Pascal command string.
	kPortableSaveCharacterSize = 19 * 2 + (kScoreFlagCount - 1) + kCommandStorageSize,
	kSavedGameDataSize = kGameFlagCount + kPortableSaveCharacterSize + kInventorySlotCount,
	kSavedKeySize = 1 + kUserKeyMaximumLength,
	kPortableSaveSize = kPortableSaveHeaderSize + kSavedGameDataSize + kUserKeyCount * kSavedKeySize
};

struct PortableSnapshot : SavedGameData {
	UserKeyDefinitions userKeys;

	PortableSnapshot() : SavedGameData() {}
};

bool encodePortableSnapshot(SavedGameData &state, const UserKeyDefinitions &keys,
		Common::Array<byte> &output, Common::String &error);
bool decodePortableSnapshot(const Common::Array<byte> &data, PortableSnapshot &snapshot, Common::String &error);

} // End of namespace Earthrise

#endif // EARTHRISE_SAVEGAME_H
