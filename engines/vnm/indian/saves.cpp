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

#include "vnm/indian/saves.h"
#include "common/file.h"

namespace VNM {

namespace Indian {

bool readSaveSlot(uint16 slot, uint32 programSignature, Common::String &name) {
	Common::File file;
	if (!file.open("INDIAN.svg"))
		return false;

	name.clear();
	// The first block holds the save header. Blocks 1 through 9 hold slots
	// 0 through 8, each beginning with its own slot number and display name.
	if (slot >= 9 || file.size() < 10 || file.readUint16BE() != 0x0dd0 ||
			file.readUint32BE() != programSignature)
		return false;
	if (!file.seek((slot + 1) * 0x5000) || file.readUint16BE() != slot)
		return false;

	char label[21] = {};
	if (file.read(label, sizeof(label) - 1) != sizeof(label) - 1 || file.err())
		return false;
	name = label;
	return true;
}

} // End of namespace Indian

} // End of namespace VNM
