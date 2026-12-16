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

#include "earthrise/savegame.h"

#include "common/crc.h"
#include "common/endian.h"
#include "common/memstream.h"
#include "common/serializer.h"
#include "common/util.h"

namespace Earthrise {

namespace {

const uint16 kPortableSaveVersion = 1;
const uint kPayloadSize = kPortableSaveSize - kPortableSaveHeaderSize;

static_assert(kPortableSaveSize == 680, "Version 1 saves must retain their 680-byte layout");

bool syncGameData(Common::Serializer &s, SavedGameData &state) {
	for (uint i = 0; i < kGameFlagCount; ++i)
		s.syncAsByte(state.flags[i]);

	CharacterState &actor = state.character;
	s.syncAsUint16LE(actor.x);
	s.syncAsUint16LE(actor.y);
	s.syncAsUint16LE(actor.room);
	s.syncAsUint16LE(actor.direction);
	s.syncAsUint16LE(actor.lastDirection);
	s.syncAsUint16LE(actor.figureCount);
	s.syncAsUint16LE(actor.keyPosition);
	s.syncAsUint16LE(actor.speed);
	s.syncAsUint16LE(actor.beeIn);
	s.syncAsUint16LE(actor.oxygen);
	s.syncAsUint16LE(actor.lampPower);
	s.syncAsUint16LE(actor.turns);
	s.syncAsUint16LE(actor.combo);
	s.syncAsUint16LE(actor.zeldCorpsePosition);
	s.syncAsUint16LE(actor.magnetPower);
	s.syncAsUint16LE(actor.deviceStep);
	s.syncAsUint16LE(actor.score);
	s.syncAsUint16LE(actor.lastLocationX);
	s.syncAsUint16LE(actor.lastLocationY);
	for (uint i = 1; i < kScoreFlagCount; ++i)
		s.syncAsByte(actor.scored[i]);
	s.syncBytes(actor.commandString, sizeof(actor.commandString));

	for (uint i = 0; i < kInventorySlotCount; ++i)
		s.syncAsByte(state.inventory[i]);
	return !s.err() && s.bytesSynced() == kSavedGameDataSize;
}

} // End of anonymous namespace

bool encodePortableSnapshot(SavedGameData &state, const UserKeyDefinitions &keys,
		Common::Array<byte> &output, Common::String &error) {
	if (!UserKeys::validateDefinitions(keys)) {
		error = "invalid user key definitions";
		return false;
	}
	Common::Array<byte> encoded(kPortableSaveSize, 0);
	byte *payload = encoded.begin() + kPortableSaveHeaderSize;
	Common::MemoryWriteStream stream(payload, kSavedGameDataSize);
	Common::Serializer serializer(nullptr, &stream);
	if (!syncGameData(serializer, state)) {
		error = "invalid save payload";
		return false;
	}

	// Copy the Pascal strings straight into their zero-padded slots.
	for (uint i = 0; i < kUserKeyCount; ++i) {
		byte *slot = payload + kSavedGameDataSize + i * kSavedKeySize;
		slot[0] = (byte)keys[i].size();
		if (!keys[i].empty())
			memcpy(slot + 1, keys[i].data(), keys[i].size());
	}

	WRITE_BE_UINT32(encoded.begin(), MKTAG('E', 'R', 'S', 'T'));
	WRITE_LE_UINT16(encoded.begin() + 4, kPortableSaveVersion);
	WRITE_LE_UINT32(encoded.begin() + 6, kPayloadSize);
	WRITE_LE_UINT32(encoded.begin() + 10, Common::CRC32().crcFast(payload, kPayloadSize));
	output.swap(encoded);
	return true;
}

bool decodePortableSnapshot(const Common::Array<byte> &data, PortableSnapshot &snapshot, Common::String &error) {
	if (data.size() != kPortableSaveSize || READ_BE_UINT32(data.begin()) != MKTAG('E', 'R', 'S', 'T') ||
			READ_LE_UINT16(data.begin() + 4) != kPortableSaveVersion || READ_LE_UINT32(data.begin() + 6) != kPayloadSize) {
		error = "invalid save header";
		return false;
	}
	const byte *payload = data.begin() + kPortableSaveHeaderSize;
	if (Common::CRC32().crcFast(payload, kPayloadSize) != READ_LE_UINT32(data.begin() + 10)) {
		error = "save CRC mismatch";
		return false;
	}

	PortableSnapshot decoded;
	decoded.userKeys.resize(kUserKeyCount);
	for (uint i = 0; i < kUserKeyCount; ++i) {
		const byte *slot = payload + kSavedGameDataSize + i * kSavedKeySize;
		const byte length = slot[0];
		if (length > kUserKeyMaximumLength) {
			error = "invalid save payload";
			return false;
		}
		decoded.userKeys[i].assign(slot + 1, slot + 1 + length);
	}

	Common::MemoryReadStream stream(payload, kSavedGameDataSize);
	Common::Serializer serializer(&stream, nullptr);
	if (!syncGameData(serializer, decoded) || !UserKeys::validateDefinitions(decoded.userKeys)) {
		error = "invalid save payload";
		return false;
	}
	snapshot = Common::move(decoded);
	return true;
}

} // End of namespace Earthrise
