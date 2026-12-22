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

#include "stos/grandad2/program.h"
#include "stos/shared/resources/compiled.h"

#include "common/endian.h"

namespace Stos {

namespace Grandad2 {

bool unpackProgram(const Common::Array<byte> &prg, Common::Array<byte> &image) {
	const uint32 headerSize = 28;
	if (prg.size() < headerSize || READ_BE_UINT16(prg.data()) != 0x601a)
		return false;
	uint32 sourceSize = READ_BE_UINT32(&prg[2]);
	if (sourceSize > prg.size() - headerSize)
		return false;

	// The 197093-byte executable has an extra packing layer.
	const byte *source = prg.data() + headerSize;
	Common::Array<byte> outer;
	if (sourceSize == 0x301c2) {
		if (!unpackProgramLayer(source, sourceSize, 0x30118, 0x3152f, outer))
			return false;
		source = outer.data();
		sourceSize = 0x31528; // Exclude the intermediate wrapper's relocations.
	} else if (sourceSize != 0x31528) {
		return false;
	}

	const uint32 wrapperSize = 0x36776;
	static const byte kWrapperRelocation[] = {0, 0, 0, 2, 6, 0x1a, 0};
	Common::Array<byte> wrapper;
	if (!unpackProgramLayer(source, sourceSize, 0x3147e, wrapperSize + sizeof(kWrapperRelocation), wrapper))
		return false;
	if (memcmp(&wrapper[wrapperSize], kWrapperRelocation, sizeof(kWrapperRelocation)) != 0)
		return false;

	return unpackProgramLayer(wrapper.data(), wrapperSize, 0x366cc, 0x84c80, image);
}

} // namespace Grandad2

} // namespace Stos
