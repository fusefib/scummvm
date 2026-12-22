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

#include "stos/shared/graphics/sprite_bank.h"
#include "stos/shared/bounds.h"

#include "common/endian.h"

namespace Stos {

struct SpriteTable {
	const byte *params;
	uint count;
	uint planes;
};

static bool readSpriteTable(const byte *data, uint32 size, uint resolution, SpriteTable &table) {
	if (!data || size < 22 || resolution > 1 || READ_BE_UINT32(data) != 0x19861987)
		return false;
	const uint32 relative = READ_BE_UINT32(data + 4 + resolution * 4);
	table.count = READ_BE_UINT16(data + 16 + resolution * 2);
	if (relative < 18 || relative > size - 4 || !table.count || table.count > 512)
		return false;

	// Only populated tables delimit the current image section.
	uint32 end = size;
	for (uint other = 0; other < 3; ++other) {
		if (!READ_BE_UINT16(data + 16 + other * 2))
			continue;
		const uint32 offset = READ_BE_UINT32(data + 4 + other * 4);
		if (offset > relative && offset < end - 4)
			end = offset + 4;
	}

	const uint32 start = relative + 4;
	if (!containsSpan(end, start, table.count * 8))
		return false;
	table.params = data + start;
	table.planes = 4 >> resolution;
	uint32 previousEnd = 0;
	for (uint i = 0; i < table.count; ++i) {
		const byte *param = table.params + i * 8;
		const uint32 offset = READ_BE_UINT32(param);
		const uint widthWords = param[4];
		const uint height = param[5];
		if (!widthWords || widthWords > (resolution ? 40U : 20U) || !height || height > 200)
			return false;
		const uint32 bytes = widthWords * 2 * height * (table.planes + 1);
		if (offset < table.count * 8 || (i && offset != previousEnd) ||
		    !containsSpan(end - start, offset, bytes))
			return false;
		previousEnd = offset + bytes;
	}
	return true;
}

static bool decodeImage(const SpriteTable &table, uint index, SpriteImage &image) {
	const byte *param = table.params + index * 8;
	image.pixels.create(param[4] * 16, param[5]);
	image.hotX = static_cast<int8>(param[6]);
	image.hotY = static_cast<int8>(param[7]);
	const uint pixels = image.pixels.w * image.pixels.h;

	// A complete mask plane precedes the interleaved color words.
	const byte *mask = table.params + READ_BE_UINT32(param);
	const byte *colors = mask + pixels / 8;
	for (uint start = 0; start < pixels; start += 16) {
		byte *dst = static_cast<byte *>(image.pixels.getBasePtr(start % image.pixels.w, start / image.pixels.w));
		const uint16 maskWord = READ_BE_UINT16(mask);
		mask += 2;
		uint16 words[4];
		for (uint plane = 0; plane < table.planes; ++plane) {
			words[plane] = READ_BE_UINT16(colors);
			colors += 2;
		}
		for (uint bit = 0; bit < 16; ++bit) {
			const uint16 flag = 0x8000 >> bit;
			byte color = 0;
			for (uint plane = 0; plane < table.planes; ++plane) {
				if (words[plane] & flag)
					color |= 1 << plane;
			}
			// Persee uses the mask for transparency, including on the cursor.
			// A masked OR pixel would require the original background color.
			if ((maskWord & flag) && color)
				return false;
			dst[bit] = (maskWord & flag) ? SpriteImage::kTransparent : color;
		}
	}
	return true;
}

bool StosSpriteBank::loadBank(const byte *data, uint32 size, uint resolution) {
	SpriteTable table;
	if (!readSpriteTable(data, size, resolution, table))
		return false;
	Common::Array<SpriteImage> images;
	images.resize(table.count);
	for (uint i = 0; i < table.count; ++i) {
		if (!decodeImage(table, i, images[i]))
			return false;
	}
	_images.swap(images);
	return true;
}

const SpriteImage *StosSpriteBank::image(int oneBasedImage) const {
	if (oneBasedImage <= 0 || uint(oneBasedImage) > _images.size())
		return nullptr;
	return &_images[oneBasedImage - 1];
}

void StosSpriteBank::blit(Graphics::ManagedSurface &dst, int oneBasedImage, int x, int y) const {
	const SpriteImage *sprite = image(oneBasedImage);
	if (!sprite)
		return;

	Common::Point pos(x - sprite->hotX, y - sprite->hotY);
	Common::Rect src(sprite->pixels.w, sprite->pixels.h);
	if (Common::Rect::getBlitRect(pos, src, Common::Rect(dst.w, dst.h)))
		dst.copyRectToSurfaceWithKey(sprite->pixels.rawSurface(), pos.x, pos.y, src, SpriteImage::kTransparent);
}

} // namespace Stos
