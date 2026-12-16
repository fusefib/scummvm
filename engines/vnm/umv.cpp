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

#include "vnm/umv.h"
#include "vnm/graphics.h"
#include "common/substream.h"

namespace VNM {

bool UMVTrack::openTrack(Common::SeekableReadStream &file, Graphic &frame) {
	if (file.size() < 116 || file.size() > 0xffffffffU)
		return false;
	file.seek(8);
	if (file.readUint32BE() != 2)
		return false;
	file.seek(72);
	if (file.readUint32BE() != 1)
		return false;
	file.seek(84);
	const uint32 width = file.readUint32BE();
	const uint32 height = file.readUint32BE();
	_fps = file.readUint32BE();
	_rate = file.readUint32BE();
	if (!width || width > 640 || !height || height > 480 || !_fps || _fps > 60 || _rate > 48000)
		return false;
	file.seek(108);
	_end = file.readUint32BE();
	if (!_end)
		_end = file.size();
	if (_end < 116 || _end > file.size())
		return false;
	frame.width = width;
	frame.height = height;
	memset(frame.palette, 0, sizeof(frame.palette));
	memset(frame.paletteWrites, 0, sizeof(frame.paletteWrites));
	frame.hasPalette = false;
	rewind();
	return !file.err() && !file.eos();
}

void UMVTrack::seekGroup(uint32 start) {
	_group = _next = start;
	_groupEnd = _end;
}

bool UMVTrack::readPacket(Common::SeekableReadStream &file, Packet &packet) {
	const uint32 start = _next;
	if (_end - start < 12 || !file.seek(start))
		return false;
	const uint32 size = file.readUint32BE();
	file.skip(4);
	packet.kind = file.readUint32BE();
	if (packet.kind == 2) {
		if (size < 16 || _end - start < 16)
			return false;
		_group = start;
		_groupEnd = file.readUint32BE();
		if (!_groupEnd)
			_groupEnd = _end;
		if (_groupEnd > _end || _groupEnd <= start)
			return false;
	}
	if (file.err() || file.eos() || start >= _groupEnd || _groupEnd - start < 12 ||
			(size && (size < 12 || size > _groupEnd - start)))
		return false;
	// The zero-sized group terminator skips the PCM and padding.
	_next = size ? start + size : _groupEnd;
	packet.begin = start + 12;
	packet.end = _next;
	return true;
}

bool UMVTrack::readPictureHeader(Common::SeekableReadStream &chunk, uint32 &audioOffset, uint32 *number) const {
	const uint32 frame = chunk.readUint32BE();
	if (number)
		*number = frame;
	const uint32 offset = chunk.readUint32BE();
	const uint bytes = _rate / _fps;
	if (offset && (!bytes || offset > _groupEnd - _group || bytes > _groupEnd - _group - offset))
		return false;
	audioOffset = offset ? _group + offset : 0;
	return !chunk.err() && !chunk.eos();
}

bool UMVReader::open(Common::SeekableReadStream &file, Graphic &frame) {
	if (!openTrack(file, frame))
		return false;
	frame.pixels.resize(frame.width * frame.height);
	frame.coverage.resize(frame.pixels.size());
	return true;
}

static bool readPalette(Common::SeekableReadStream &chunk, Graphic &frame) {
	const uint32 first = chunk.readUint32BE();
	const uint32 count = chunk.readUint32BE();
	if (chunk.eos() || first > 256 || count > 256 - first)
		return false;
	if (count) {
		if (chunk.read(frame.palette + 3 * first, 3 * count) != 3 * count)
			return false;
		for (uint i = first; i < first + count; ++i)
			frame.paletteWrites[i] = true;
		frame.hasPalette = true;
	}
	return true;
}

static bool decodePicture(Common::SeekableReadStream &chunk, Graphic &frame, uint32 kind, bool strictEscapes) {
	const uint size = frame.pixels.size();
	if (kind != 4) {
		const uint32 paletteOffset = kind == 32 ? chunk.readUint32BE() : 0;
		if (chunk.read(frame.pixels.data(), size) != size)
			return false;
		memset(frame.coverage.data(), 1, size);
		// Offsets in a key frame include the twelve-byte packet header.
		if (kind != 32)
			return true;
		if (paletteOffset < 24 + size || paletteOffset - 12 > chunk.size() - 8)
			return false;
		return chunk.seek(paletteOffset - 12) && readPalette(chunk, frame);
	}
	// A zero bit leaves the destination untouched, even in frame zero.
	// Five is escaped because it also introduces a run of skipped blocks.
	memset(frame.coverage.data(), 0, size);
	uint pos = 0;
	while (pos < size) {
		const byte mask = chunk.readByte();
		const byte escape = mask == 5 ? chunk.readByte() : 0;
		if (escape) {
			// Orpheo accepts any nonzero escape. Dracula uses 05 02.
			if (strictEscapes && escape != 2)
				return false;
			const uint skip = chunk.readUint16BE() * 8;
			if (!skip || skip > size - pos || chunk.eos())
				return false;
			pos += skip;
		} else {
			for (uint bit = 0x80; bit && pos < size; bit >>= 1, ++pos) {
				if (mask & bit) {
					frame.pixels[pos] = chunk.readByte();
					frame.coverage[pos] = 1;
				}
			}
			if (chunk.eos())
				return false;
		}
	}
	return true;
}

UMVReader::Result UMVReader::nextFrame(Common::SeekableReadStream &file, Graphic &frame,
		uint32 &audioOffset, bool strictEscapes) {
	frame.hasPalette = false;
	memset(frame.paletteWrites, 0, sizeof(frame.paletteWrites));
	while (hasPacket()) {
		Packet packet;
		if (!readPacket(file, packet))
			return kError;
		Common::SeekableSubReadStream chunk(&file, packet.begin, packet.end);
		switch (packet.kind) {
		case 0:
		case 1:
		case 2:
		case 128:
			break;
		case 64:
			if (!readPalette(chunk, frame))
				return kError;
			break;
		case 4:
		case 8:
		case 32:
			if (!readPictureHeader(chunk, audioOffset) ||
					!decodePicture(chunk, frame, packet.kind, strictEscapes) || chunk.err() || chunk.eos())
				return kError;
			return kFrame;
		default:
			return kError;
		}
	}
	return kEnd;
}

} // End of namespace VNM
