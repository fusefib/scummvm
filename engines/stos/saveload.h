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

#ifndef STOS_SAVELOAD_H
#define STOS_SAVELOAD_H

#include "common/stream.h"

namespace Stos {

static const uint32 kStosSaveFormatVersion = 1;

// Validate the complete ScummVM extended-save envelope before a title can
// commit its state. Returns the payload/metadata boundary, preserving the
// stream position and leaving payloadEnd unchanged on failure.
bool readStosSavePayloadEnd(Common::SeekableReadStream &stream, uint32 &payloadEnd);

} // namespace Stos

#endif // STOS_SAVELOAD_H
