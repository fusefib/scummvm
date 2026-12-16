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

#ifndef VNM_PROGRAM_H
#define VNM_PROGRAM_H

#include "common/array.h"
#include "common/str.h"

namespace VNM {

class ResourceFile;

struct Item {
	uint16 type;
	uint32 value;
};

// Resource zero describes the code segments and initial variables of a V3 program.
class Program {
public:
	Program() : _saveSignature(0) {}
	bool load(ResourceFile &archive);
	bool readByte(uint32 &pc, byte &value) const;
	bool readString(uint32 pc, Common::String &value) const;
	bool readInlineString(uint32 &pc, uint32 length, Common::String &value) const;
	bool readUint16(uint32 &pc, uint16 &value) const;
	bool readUint32(uint32 &pc, uint32 &value) const;
	bool readItem(uint32 &pc, Item &item) const;
	bool contains(uint32 pc, uint32 length) const;
	bool getVariable(uint32 index, uint32 &value) const;
	bool setVariable(uint32 index, uint32 value);
	uint variableCount() const { return _variables.size(); }
	uint32 saveSignature() const { return _saveSignature; }
	const Common::String &getError() const { return _error; }

private:
	struct Segment {
		uint32 base;
		Common::Array<byte> data;
	};
	Common::Array<Segment> _segments;
	Common::Array<uint32> _variables;
	uint32 _saveSignature;
	Common::String _error;

	const byte *locate(uint32 pc, uint32 length) const;
	bool fail(const char *message);
};

} // End of namespace VNM

#endif // VNM_PROGRAM_H
