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

#include "vnm/clubdead/scn.h"
#include "vnm/graphics.h"
#include "common/bitstream.h"
#include "common/substream.h"

namespace VNM {

namespace ClubDead {

bool SCNReader::open(Common::SeekableReadStream &file, Graphic &frame, bool mac) {
	if (!openTrack(file, frame) || frame.width % 8 || frame.height % 8 ||
			frame.width > 320 || frame.height > 240)
		return false;

	file.seek(80);
	_last = file.readUint32BE();
	_resume = 0;
	_snapshotCount = _spacing = 0;
	if (trackEnd() < file.size()) {
		// After the main groups, SCN stores a 3 fps preview track.
		// Its index gives a group, group size and offset for each picture.
		if (file.size() - trackEnd() < 112 || !file.seek(trackEnd() + 64) ||
				file.readUint32BE() != 36 || !file.skip(4) || file.readUint32BE() != 0x200)
			return false;
		_snapshotCount = file.readUint32BE();
		if (file.readUint32BE() != 3 || file.readUint32BE() != rate())
			return false;
		_spacing = file.readUint32BE();
		const uint32 index = trackEnd() + 112;
		// The transport converts frame numbers to 13-bit fixed point.
		if (!_last || _last > (0xffffffffU >> 13) || !_spacing || _snapshotCount < 2 ||
				_snapshotCount > (file.size() - index) / 12 ||
				!file.seek(index - 12) || file.readUint32BE() != 12 + _snapshotCount * 12 ||
				!file.skip(4) || file.readUint32BE() != 0x100)
			return false;
	}
	if (file.err() || file.eos())
		return false;

	_mac = mac;
	// Luma is full size. Each chroma plane has half the width and height.
	_planes.resize(frame.width * frame.height * 3 / 2);
	memset(_planes.data(), 0, _planes.size());
	frame.width *= 2;
	frame.height *= 2;
	frame.pixels.resize(frame.width * frame.height);
	frame.coverage.clear();
	return true;
}

static void transform(const int *in, int *out, int step) {
	const int a = in[0] + in[1];
	const int b = in[0] - in[1];
	const int c = in[2] + in[3];
	const int d = in[2] - in[3];
	out[0] = a + c;
	out[step] = a - c;
	out[2 * step] = b - d;
	out[3 * step] = b + d;
}

template<bool mac, class Bits>
static void decodeBlock(Bits &bits, byte *samples, int pitch, bool luma, bool predictive) {
	uint masks = bits.getBits(16);
	int block[16];
	for (int x = 0; x < 4; ++x, masks >>= 4) {
		const uint mask = masks & 15;
		int coeff[4] = {};
		int carry = 0;
		for (int i = 0; i < 4; ++i) {
			if (!(mask & (1 << i)))
				continue;
			const int raw = bits.getBits(6);
			const bool dc = !predictive && luma && !x && !i;
			const int value = !dc && raw >= 32 ? raw - 64 : raw;
			coeff[i] = value * (predictive ? 128 : 64) + carry;
			// DOS carries bits into the next coefficient. The 68k
			// decoder extracts and masks each field independently.
			if (mac)
				continue;
			if (mask == 15 && !i)
				carry = raw * (predictive ? 2 : 1);
			else
				carry = (coeff[i] & 0xffff) >> (predictive ? 9 : 10);
		}
		transform(coeff, block + x, 4);
		// Two Mac column handlers store the preceding row twice.
		// DOS instead drops the second term on odd rows of mask 14.
		if (mac && mask == 7) {
			block[12 + x] = block[8 + x];
		} else if (mac && mask == 13) {
			block[8 + x] = block[4 + x];
		} else if (!mac && mask == 14) {
			block[4 + x] -= coeff[1];
			block[12 + x] += coeff[1];
		}
	}

	for (int y = 0; y < 4; ++y) {
		byte *dst = samples + y * pitch;
		int row[4];
		transform(block + 4 * y, row, 1);
		for (int x = 0; x < 4; ++x) {
			int sample = row[x];
			if (predictive)
				sample += 16 * (luma ? dst[x] : int8(dst[x]));
			// The Mac clipping tables take a signed word. DOS wraps at 14 bits.
			sample = mac ? int16(sample) >> 4 : (sample & 0x3fff) >> 4;
			if (!mac && sample >= 512)
				sample -= 1024;
			dst[x] = luma ? CLIP(sample, 0, 255) : CLIP(sample, -128, 127);
		}
	}
}

template<class Bits, bool mac>
static bool decodePlanes(Common::SeekableReadStream &chunk, byte *samples, int width, int height) {
	Bits bits(chunk);
	const bool predictive = bits.getBit();
	if (bits.getBits(4) != 6)
		return false;
	int planes = 3;
	for (int plane = 0; plane < planes; ++plane) {
		const int w = plane ? width / 2 : width;
		const int h = plane ? height / 2 : height;
		for (int y = 0; y < h; y += 4) {
			for (int x = 0; x < w; x += 4) {
				if (!predictive || bits.getBit()) {
					decodeBlock<mac>(bits, samples + y * w + x, w, !plane, predictive);
				} else if (mac && plane == 1) {
					// The Mac skip jumps into the final plane's loop.
					// It finishes Cr there and leaves Cb unchanged.
					planes = 2;
				}
			}
			if (chunk.err() || chunk.eos())
				return false;
		}
		samples += w * h;
	}
	return true;
}

static int quantize(int value) {
	value &= 1023;
	if (value < 64)
		return value / 4;
	if (value >= 512)
		return 0;
	return MIN(31, 16 + (value - 64) * 5 / 62);
}

static void drawPicture(const byte *samples, Graphic &frame) {
	const int w = frame.width / 2;
	const int h = frame.height / 2;
	const byte *red = samples + w * h;
	const byte *blue = red + w * h / 4;
	// Each source sample becomes a 2 by 2 tile of red, green, blue
	// and black pixels. The three ramps are supplied by the movie.
	for (int y = 0; y < h; ++y) {
		byte *dst = frame.pixels.data() + 2 * y * frame.width;
		for (int x = 0; x < w; ++x, dst += 2) {
			const int chroma = (y / 2) * (w / 2) + x / 2;
			const int cr = int8(red[chroma] & 0xf8);
			const int cb = int8(blue[chroma] & 0xf8);
			const int luma = *samples++ & 0xfc;
			dst[0] = 158 + quantize(luma + ((91881 * cr + 32768) >> 16));
			dst[1] = 190 + quantize(luma + ((-46801 * cr - 22553 * cb + 32768) >> 16));
			dst[frame.width] = 222 + quantize(luma + ((116129 * cb + 32768) >> 16));
			// Mac writes black here. DOS leaves the black backdrop
			// untouched. Index 158 belongs to the film in either case.
			dst[frame.width + 1] = 158;
		}
	}
}

bool SCNReader::decodePicture(Common::SeekableReadStream &chunk, Graphic &frame) {
	const int w = frame.width / 2;
	const int h = frame.height / 2;
	const bool ok = _mac ? decodePlanes<Common::BitStream8MSB, true>(chunk, _planes.data(), w, h)
	                     : decodePlanes<Common::BitStream8LSB, false>(chunk, _planes.data(), w, h);
	if (!ok)
		return false;
	drawPicture(_planes.data(), frame);
	return true;
}

bool SCNReader::snapshot(Common::SeekableReadStream &file, Graphic &frame, uint index, uint32 &number) {
	if (index >= _snapshotCount || !file.seek(trackEnd() + 112 + index * 12))
		return false;
	const uint32 group = file.readUint32BE();
	const uint32 size = file.readUint32BE();
	const uint32 offset = file.readUint32BE();
	if (group < trackEnd() || size > file.size() - group || offset > size ||
			size - offset < 28 || !file.seek(group + offset))
		return false;
	const uint32 bytes = file.readUint32BE();
	if (bytes <= 28 || bytes > size - offset || !file.skip(4) || file.readUint32BE() != 0x800)
		return false;
	number = file.readUint32BE();
	file.skip(4); // The preview audio is silent on both discs.
	uint32 main = file.readUint32BE();
	if (number >= _last || main >= trackEnd() || trackEnd() - main < 64)
		return false;
	// Odd pictures need their even predecessor. In 82A and 96 the
	// terminal picture occupies a group of its own.
	if (number & 1) {
		if (!file.seek(main + 40))
			return false;
		if (file.readUint32BE() == number) {
			const uint32 sector = file.readUint32BE();
			if (sector >= main / 2048)
				return false;
			main = sector * 2048;
		}
	}
	if (file.err() || file.eos())
		return false;

	frame.hasPalette = false;
	Common::SeekableSubReadStream chunk(&file, group + offset + 28, group + offset + bytes);
	seekGroup(main);
	_resume = number;
	return decodePicture(chunk, frame);
}

SCNReader::Result SCNReader::nextFrame(Common::SeekableReadStream &file, Graphic &frame, uint32 &audioOffset) {
	frame.hasPalette = false;
	memset(frame.paletteWrites, 0, sizeof(frame.paletteWrites));
	while (hasPacket()) {
		Packet packet;
		if (!readPacket(file, packet))
			return kError;
		Common::SeekableSubReadStream chunk(&file, packet.begin, packet.end);
		switch (packet.kind) {
		case 1:
		case 2:
		case 0x80:
		case 0x4000:
			break;
		case 0x2000:
			if (frame.readPalette(chunk))
				return kError;
			frame.hasPalette = true;
			break;
		case 0x400: {
			uint32 number;
			if (!readPictureHeader(chunk, audioOffset, &number) || !audioOffset || (_resume && number > _resume))
				return kError;
			if (number < (_resume & ~1U))
				break;
			if (!decodePicture(chunk, frame))
				return kError;
			if (number < _resume)
				break;
			_resume = 0;
			return kFrame;
		}
		default:
			return kError;
		}
	}
	return kEnd;
}

} // End of namespace ClubDead

} // End of namespace VNM
