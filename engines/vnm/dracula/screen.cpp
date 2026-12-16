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

#include "vnm/dracula/screen.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/system.h"
#include "graphics/paletteman.h"

namespace VNM {

namespace Dracula {

bool readWords(ResourceFile &file, uint16 id, uint16 *words, uint count) {
	Common::ScopedPtr<Common::SeekableReadStream> in(file.readResource(id));
	if (!in || in->size() < count * 2)
		return false;
	for (uint i = 0; i < count; ++i)
		words[i] = in->readUint16BE();
	return !in->err() && !in->eos();
}

Common::String readName(ResourceFile &file, uint16 id, uint offset) {
	Common::ScopedPtr<Common::SeekableReadStream> in(file.readResource(id));
	if (!in || offset >= in->size() || in->size() - offset > 64 || !in->seek(offset))
		return Common::String();
	Common::String name = in->readString();
	// The first DOS release keeps both archives and movies in the root.
	if (in->err() || in->eos() || name.contains('/') || name.contains('\\') || name.contains(':'))
		return Common::String();
	return name;
}

void Screen::setPalette(const Graphic &graphic) {
	byte colors[768];
	for (uint i = 0; i < 256;) {
		if (!graphic.paletteWrites[i]) {
			++i;
			continue;
		}
		const uint first = i;
		while (i < 256 && graphic.paletteWrites[i])
			++i;
		// DOS applies gamma before writing the six-bit VGA DAC. Keep
		// the original samples in the bitmap and the movie decoder.
		for (uint j = first * 3; j < i * 3; ++j) {
			const uint dac = MIN(63U, uint(64 * pow(graphic.palette[j] / 256.0, 1.0 / 1.36) + 0.5));
			colors[j] = (dac * 255 + 31) / 63;
		}
		_system.getPaletteManager()->setPalette(colors + first * 3, first, i - first);
	}
}

} // End of namespace Dracula

} // End of namespace VNM
