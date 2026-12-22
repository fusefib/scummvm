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

#include "stos/shared/graphics/packed_picture.h"

#include "common/array.h"
#include "common/endian.h"
#include "common/util.h"

namespace Stos {

StosPackedPicture::StosPackedPicture() {
	memset(_paletteWords, 0, sizeof(_paletteWords));
}

// Both full-screen modes use exactly 32,000 planar bytes.
static const uint kPlanarBytes = 32000;

struct PictureHeader {
	uint16 linesPerLump;
	uint32 width, height;
	uint32 rleOffset, pointsOffset;
};

static bool readPictureHeader(const byte *payload, uint32 size, PictureHeader &header, bool medium) {
	if (size < 70 || READ_BE_UINT32(payload) != 0x06071963)
		return false;

	if (READ_BE_UINT16(payload + 4) != (medium ? 1 : 0) || READ_BE_UINT32(payload + 6) != 0)
		return false;
	header.width = uint32(READ_BE_UINT16(payload + 10)) * 16;
	header.linesPerLump = READ_BE_UINT16(payload + 16);
	header.height = uint32(READ_BE_UINT16(payload + 12)) * header.linesPerLump;
	header.rleOffset = READ_BE_UINT32(payload + 20);
	header.pointsOffset = READ_BE_UINT32(payload + 24);

	// Both offsets are relative to the COMPALIB payload, in either order.
	if (header.rleOffset < 70 || header.rleOffset >= size ||
	    header.pointsOffset < 70 || header.pointsOffset >= size)
		return false;

	return header.width == (medium ? 640U : 320U) && header.height == 200;
}

static bool expandPicture(const byte *payload, uint32 size, const PictureHeader &header, byte *planes) {
	uint32 picture = 70;
	uint32 runs = header.rleOffset;
	uint32 points = header.pointsOffset;
	byte value = payload[picture++];
	byte run = payload[runs++];
	byte flags = 0;

	// Each point selects whether to fetch a new run mask. Each run bit
	// selects whether to fetch a new picture byte or repeat the last one.
	for (uint32 i = 0; i < kPlanarBytes; ++i) {
		if ((i & 63) == 0) {
			if (points >= size)
				return false;
			flags = payload[points++];
		}
		if ((i & 7) == 0 && (flags & (0x80 >> ((i >> 3) & 7)))) {
			if (runs >= size)
				return false;
			run = payload[runs++];
		}
		if (run & (0x80 >> (i & 7))) {
			if (picture >= size)
				return false;
			value = payload[picture++];
		}
		planes[i] = value;
	}
	return true;
}

static void unpackPixels(byte *dst, const byte *src, uint32 planeSize, uint planes) {
	memset(dst, 0, 8);
	for (uint plane = 0; plane < planes; ++plane) {
		const byte bits = src[plane * planeSize];
		for (uint bit = 0; bit < 8; ++bit) {
			if (bits & (0x80 >> bit))
				dst[bit] |= 1 << plane;
		}
	}
}

static void drawPicture(Graphics::ManagedSurface &surface, const byte *src,
                        const PictureHeader &header, uint planes) {
	const uint32 planeSize = kPlanarBytes / planes;
	// Within each horizontal strip COMPALIB stores eight-pixel columns.
	for (uint y = 0; y < header.height; y += header.linesPerLump) {
		for (uint x = 0; x < header.width; x += 8) {
			for (uint line = 0; line < header.linesPerLump; ++line) {
				byte *dst = (byte *)surface.getBasePtr(x, y + line);
				unpackPixels(dst, src++, planeSize, planes);
			}
		}
	}
}

bool StosPackedPicture::decode(const byte *data, uint32 size, bool medium) {
	_surface.free();
	memset(_paletteWords, 0, sizeof(_paletteWords));

	if (!data)
		return false;
	// A standalone file may have a bank wrapper before the picture.
	if (size >= 18 && !memcmp(data, "Lionpoubnk", 10)) {
		data += 18;
		size -= 18;
	}

	PictureHeader header;
	if (!readPictureHeader(data, size, header, medium))
		return false;
	Common::Array<byte> raw(kPlanarBytes);
	if (!expandPicture(data, size, header, raw.data()))
		return false;

	_surface.create(header.width, header.height, Graphics::PixelFormat::createFormatCLUT8());
	if (!valid())
		return false;
	drawPicture(_surface, raw.data(), header, medium ? 2 : 4);

	for (uint i = 0; i < ARRAYSIZE(_paletteWords); ++i)
		_paletteWords[i] = READ_BE_UINT16(data + 38 + i * 2);
	return true;
}

} // namespace Stos
