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

#include "stos/saveload.h"

#include "common/endian.h"
#include "engines/metaengine.h"

namespace Stos {

namespace {

bool readExtendedPayloadEnd(Common::SeekableReadStream &stream, uint32 &payloadEnd) {
	byte version[4];
	if (!stream.seek(0) || stream.read(version, sizeof(version)) != sizeof(version) || stream.err() ||
	    READ_LE_UINT32(version) != kStosSaveFormatVersion)
		return false;

	const int64 fileSize = stream.size();
	byte footer[4];
	if (fileSize < 8 || !stream.seek(-4, SEEK_END) || stream.read(footer, 4) != 4 || stream.err())
		return false;
	const uint32 boundary = READ_LE_UINT32(footer);
	const int64 metadataEnd = fileSize - 4;
	// The shared metadata reader stores this offset in a signed int.
	if (boundary < 4 || boundary > 0x7fffffffU || boundary >= metadataEnd ||
	    metadataEnd - boundary < 17 || !stream.seek(boundary))
		return false;
	byte header[17]; // SVMCR\0, version, date, time, play time
	if (stream.read(header, sizeof(header)) != sizeof(header) || stream.err() ||
	    memcmp(header, "SVMCR", 6) || header[6] != EXTENDED_SAVE_VERSION)
		return false;
	byte length, autosave;
	if (stream.pos() >= metadataEnd || stream.read(&length, 1) != 1 ||
	    metadataEnd - stream.pos() < length || !stream.skip(length) ||
	    stream.pos() >= metadataEnd || stream.read(&autosave, 1) != 1 || autosave > 1)
		return false;

	// skipThumbnail() accepts a failed seek. Check the actual pixel extent.
	const int64 thumbnailStart = stream.pos();
	byte thumbnail[22];
	if (metadataEnd - thumbnailStart < int64(sizeof(thumbnail)) ||
	    stream.read(thumbnail, sizeof(thumbnail)) != sizeof(thumbnail) || stream.err())
		return false;
	if (READ_BE_UINT32(thumbnail) != MKTAG('T', 'H', 'M', 'B') || thumbnail[8] != 2)
		return false;
	const uint width = READ_BE_UINT16(thumbnail + 9);
	const uint height = READ_BE_UINT16(thumbnail + 11);
	const uint bytesPerPixel = thumbnail[13];
	if (!width || !height || (bytesPerPixel != 2 && bytesPerPixel != 4))
		return false;
	for (uint i = 0; i < 4; ++i) {
		const uint loss = thumbnail[14 + i], shift = thumbnail[18 + i];
		if (loss > 8 || shift >= 32 || (loss < 8 && shift + 8 - loss > bytesPerPixel * 8))
			return false;
	}
	const uint64 thumbnailBytes = uint64(width) * height * bytesPerPixel + sizeof(thumbnail);
	if (thumbnailBytes != READ_BE_UINT32(thumbnail + 4) ||
	    thumbnailBytes != uint64(metadataEnd - thumbnailStart))
		return false;
	payloadEnd = boundary;
	return true;
}

} // namespace

bool readStosSavePayloadEnd(Common::SeekableReadStream &stream, uint32 &payloadEnd) {
	const int64 position = stream.pos();
	if (position < 0)
		return false;
	uint32 candidate = 0;
	const bool valid = readExtendedPayloadEnd(stream, candidate);
	if (!stream.seek(position) || !valid)
		return false;
	payloadEnd = candidate;
	return true;
}

} // namespace Stos
