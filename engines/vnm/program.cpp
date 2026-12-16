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

#include "vnm/program.h"
#include "vnm/resource.h"
#include "common/endian.h"
#include "common/ptr.h"

namespace VNM {

bool Program::fail(const char *message) {
	_error = message;
	_saveSignature = 0;
	_segments.clear();
	_variables.clear();
	return false;
}

bool Program::load(ResourceFile &archive) {
	_segments.clear();
	_variables.clear();
	_error.clear();
	Common::ScopedPtr<Common::SeekableReadStream> header(archive.readResource(0));
	if (!header)
		return fail("Missing program header");
	if (header->size() < 30 || header->readUint16BE() != 0xd00d) {
		return fail("Invalid program header");
	}
	const uint32 variableBytes = header->readUint32BE();
	header->seek(22);
	const uint16 segmentCount = header->readUint16BE();
	header->seek(25);
	const byte version = header->readByte();
	const uint32 directoryEnd = 30 + uint32(segmentCount) * 6;
	if (version != 3 || !segmentCount || (variableBytes & 3) || variableBytes > header->size() - directoryEnd) {
		return fail("Unsupported or truncated program layout");
	}

	_segments.resize(segmentCount);
	_saveSignature = header->readUint32BE();
	uint32 previousEnd = 0;
	for (uint i = 0; i < segmentCount; ++i) {
		const uint16 id = header->readUint16BE();
		Segment &segment = _segments[i];
		segment.base = header->readUint32BE();
		Common::ScopedPtr<Common::SeekableReadStream> stream(archive.readResource(id));
		if (!stream)
			return fail("Missing or unreadable program segment");
		const int64 decodedSize = stream->size();
		if (segment.base < previousEnd || decodedSize <= 0 || decodedSize > UINT32_MAX - segment.base)
			return fail("Invalid or overlapping program segment");
		const uint32 size = uint32(decodedSize);
		previousEnd = segment.base + size;
		segment.data.resize(size);
		const bool complete = stream->read(segment.data.data(), size) == size && !stream->err();
		if (!complete) {
			return fail("Truncated program segment");
		}
	}

	_variables.resize(variableBytes / 4);
	for (uint i = 0; i < _variables.size(); ++i)
		_variables[i] = header->readUint32BE();
	const bool complete = !header->err() && !header->eos();
	header.reset();
	if (!complete || !contains(0, 2))
		return fail("Missing program initializer or entry point");
	return true;
}

const byte *Program::locate(uint32 pc, uint32 length) const {
	for (uint i = 0; i < _segments.size(); ++i) {
		const Segment &segment = _segments[i];
		if (pc >= segment.base) {
			const uint32 offset = pc - segment.base;
			if (offset < segment.data.size() && length <= segment.data.size() - offset)
				return segment.data.data() + offset;
		}
	}
	return nullptr;
}

bool Program::contains(uint32 pc, uint32 length) const {
	return locate(pc, length) != nullptr;
}

bool Program::readByte(uint32 &pc, byte &value) const {
	const byte *data = locate(pc, 1);
	if (!data)
		return false;
	value = *data;
	++pc;
	return true;
}

bool Program::readUint16(uint32 &pc, uint16 &value) const {
	const byte *data = locate(pc, 2);
	if (!data)
		return false;
	value = READ_BE_UINT16(data);
	pc += 2;
	return true;
}

bool Program::readUint32(uint32 &pc, uint32 &value) const {
	const byte *data = locate(pc, 4);
	if (!data)
		return false;
	value = READ_BE_UINT32(data);
	pc += 4;
	return true;
}

bool Program::readItem(uint32 &pc, Item &item) const {
	const byte *data = locate(pc, 6);
	if (!data)
		return false;
	item.type = READ_BE_UINT16(data);
	item.value = READ_BE_UINT32(data + 2);
	pc += 6;
	return true;
}

bool Program::readString(uint32 pc, Common::String &value) const {
	value.clear();
	byte ch;
	while (readByte(pc, ch)) {
		if (!ch)
			return true;
		value += char(ch);
	}
	return false;
}

bool Program::readInlineString(uint32 &pc, uint32 length, Common::String &value) const {
	const byte *data = locate(pc, length);
	if (!data || !length)
		return false;
	const byte *end = (const byte *)memchr(data, 0, length);
	if (!end)
		return false;
	value = Common::String((const char *)data, uint32(end - data));
	pc += length;
	return true;
}

bool Program::getVariable(uint32 index, uint32 &value) const {
	if (index >= _variables.size())
		return false;
	value = _variables[index];
	return true;
}

bool Program::setVariable(uint32 index, uint32 value) {
	if (index >= _variables.size())
		return false;
	_variables[index] = value;
	return true;
}

} // End of namespace VNM
