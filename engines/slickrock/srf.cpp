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

#include "slickrock/srf.h"

#include "common/bitstream.h"
#include "common/endian.h"
#include "common/memstream.h"

namespace SlickRock {

// SRTF chunks have no padding, even when the next header falls on an odd byte.
static int64 chunkEnd(Common::File &file, uint32 tag, int64 limit) {
	if (file.pos() + 8 > limit || file.readUint32BE() != tag)
		return -1;
	const uint32 size = file.readUint32LE();
	const int64 end = file.pos() + size;
	return file.err() || file.eos() || end > limit ? -1 : end;
}

static bool readHeader(Common::File &file, int64 limit, uint32 version, uint32 size = 4) {
	const int64 end = chunkEnd(file, MKTAG('h', 'd', 'r', '_'), limit);
	return end == file.pos() + size && file.readUint32LE() == version;
}

static bool readTable(Common::File &file, uint32 tag, int64 limit, Common::Array<byte> &data) {
	const int64 end = chunkEnd(file, tag, limit);
	const int64 size = end - file.pos();
	// The largest possible index is 65535 nodes of 16 bytes each.
	if (size <= 0 || size > 1024 * 1024)
		return false;
	data.resize((uint32)size);
	return file.read(data.begin(), data.size()) == data.size() && !file.err();
}

struct SrfStrings {
	Common::Array<byte> pieces, text, links;
	uint width;

	bool load(Common::File &file, uint32 tag, bool congo) {
		const int64 end = chunkEnd(file, tag, file.size());
		width = congo ? 4 : 2;
		return readHeader(file, end, congo ? 0x10001 : 0x10000) &&
		       readTable(file, MKTAG('a', 'p', 'c', 'e'), end, pieces) && !(pieces.size() % width) &&
		       readTable(file, MKTAG('a', 's', 't', 'r'), end, text) &&
		       readTable(file, MKTAG('a', 'l', 'n', 'k'), end, links) && !(links.size() % 2) &&
		       file.pos() == end;
	}

	bool expand(uint32 index, Common::String &out, uint capacity, uint depth, uint &budget) const {
		if (!index)
			return true;
		while (index < pieces.size() / width && depth && budget) {
			--budget;
			const byte *p = &pieces[index++ * width];
			const uint32 token = width == 4 ? READ_LE_UINT32(p) : READ_LE_UINT16(p);
			const uint32 target = token >> 2;
			if (token & 2) {
				if (!expand(target, out, capacity, depth - 1, budget))
					return false;
			} else {
				if (target >= links.size() / 2)
					return false;
				const uint offset = READ_LE_UINT16(&links[target * 2]);
				if (offset >= text.size())
					return false;
				const byte *start = &text[offset];
				const byte *end = (const byte *)memchr(start, 0, text.size() - offset);
				if (!end || out.size() + (end - start) > capacity)
					return false;
				out += (const char *)start;
			}
			if (token & 1)
				return true;
		}
		return false;
	}

	bool decode(uint32 ref, Common::String &out) const {
		// The low 14 bits give a capacity, sometimes larger than the text.
		// Bound both recursion and repeated expansion of empty pieces.
		uint budget = 0x4000;
		return expand(ref >> 14, out, ref & 0x3fff, 16, budget);
	}
};

bool Srf::open(const Common::Path &file, bool congo) {
	_nodes.clear();
	_file.close();
	if (file.empty() || !_file.open(file) || _file.size() > 0xffffffff ||
	    chunkEnd(_file, MKTAG('S', 'R', 'T', 'F'), _file.size()) != _file.size())
		return false;

	SrfStrings infoTable, names;
	if (!infoTable.load(_file, MKTAG('C', 'X', 'S', 'I'), congo) ||
	    !names.load(_file, MKTAG('C', 'X', 'S', 'N'), congo))
		return false;

	Common::Array<byte> index;
	const int64 indexEnd = chunkEnd(_file, MKTAG('F', 'S', 'N', 'A'), _file.size());
	if (!readHeader(_file, indexEnd, 0x10001) ||
	    !readTable(_file, MKTAG('d', 'a', 't', 'a'), indexEnd, index) || _file.pos() != indexEnd ||
	    index.size() % 16 || index.size() < 32 || index.size() / 16 > 0xffff)
		return false;

	const int64 end = chunkEnd(_file, MKTAG('F', 'I', 'L', 'E'), _file.size());
	if (end != _file.size() || !readHeader(_file, end, 0x10000, 8))
		return false;
	// Leaf offsets are relative to the stored absolute base inside FILE/data.
	const uint32 base = _file.readUint32LE();
	if (chunkEnd(_file, MKTAG('d', 'a', 't', 'a'), end) != end || base < _file.pos() || base > end)
		return false;

	const byte nullNode[16] = {0};
	if (memcmp(index.begin(), nullNode, sizeof(nullNode)))
		return false;
	Common::Array<Node> nodes(index.size() / 16);
	for (uint i = 1; i < nodes.size(); ++i) {
		const byte *p = &index[i * 16];
		Node &node = nodes[i];
		const uint32 a = READ_LE_UINT32(p + 4);
		const uint32 b = READ_LE_UINT32(p + 8);
		node.next = READ_LE_UINT16(p + 12);
		node.first = READ_LE_UINT16(p + 14);
		if (!names.decode(READ_LE_UINT32(p), node.name))
			return false;
		if (node.first == 0xffff) {
			if (!b || a > end - base || b > end - base - a)
				return false;
			node.first = 0;
			node.offset = base + a;
			node.size = b;
		} else {
			if (!names.decode(a, node.type) || !infoTable.decode(b, node.info))
				return false;
			node.offset = node.size = 0;
		}
	}

	if (nodes[1].size || nodes[1].next)
		return false;
	Common::Array<byte> seen(nodes.size(), 0);
	Common::Array<uint16> order;
	order.push_back(1);
	seen[1] = 1;
	for (uint i = 0; i < order.size(); ++i) {
		for (uint16 id = nodes[order[i]].first; id; id = nodes[id].next) {
			if (id >= nodes.size() || seen[id])
				return false;
			seen[id] = 1;
			order.push_back(id);
		}
	}
	if (order.size() + 1 != nodes.size())
		return false;
	// RKSHARE resolves only positive signed WORD node IDs.
	if (nodes.size() > 0x8000)
		nodes.resize(0x8000);
	_nodes.swap(nodes);
	_congo = congo;
	return true;
}

uint16 Srf::first(uint16 id) const {
	return id < _nodes.size() && _nodes[id].first < _nodes.size() ? _nodes[id].first : 0;
}

uint16 Srf::next(uint16 id) const {
	return id < _nodes.size() && _nodes[id].next < _nodes.size() ? _nodes[id].next : 0;
}

uint16 Srf::child(uint16 parent, const Common::String &name) const {
	for (uint16 id = first(parent); id; id = next(id)) {
		const Common::String &entry = _nodes[id].name;
		if (_congo ? entry.equalsIgnoreCase(name) : entry == name)
			return id;
	}
	return 0;
}

Common::String Srf::name(uint16 id) const {
	return id < _nodes.size() ? _nodes[id].name : Common::String();
}

Common::String Srf::type(uint16 id) const {
	return id < _nodes.size() ? _nodes[id].type : Common::String();
}

Common::String Srf::info(uint16 id, const Common::String &key, const Common::String &fallback) const {
	if (id >= _nodes.size())
		return fallback;
	const char *line = _nodes[id].info.c_str();
	while (*line) {
		const char *end = line + strcspn(line, "\r\n");
		// The first matching key wins. Spaces on either side of '=' are significant.
		if ((uint)(end - line) > key.size() && line[key.size()] == '=' &&
		    !scumm_strnicmp(line, key.c_str(), key.size()))
			return Common::String(line + key.size() + 1, end);
		if (!*end)
			break;
		line = end + 1;
		if (*line == '\r' || *line == '\n')
			++line;
		if (*line == '\r' || *line == '\n')
			break;
	}
	return fallback;
}

int Srf::number(uint16 id, const Common::String &key, int fallback) const {
	const Common::String value = info(id, key);
	return value.empty() ? fallback : strtol(value.c_str(), nullptr, _congo ? 0 : 10);
}

static bool decompress(Common::SeekableReadStream &input, byte *output, uint32 size) {
	Common::BitStream8LSB bits(input);
	bits.skip(12 * 8); // SEFCLS01 and uncompressed size
	uint32 pos = 0;
	while (!bits.eos()) {
		if (bits.getBit()) {
			if (pos == size)
				return false;
			output[pos++] = bits.getBits<8>();
		} else {
			const uint distance = bits.getBits<12>();
			if (!distance)
				return pos == size && bits.pos() <= bits.size();
			uint count = bits.getBits<4>() + 2;
			if (distance > pos || count > size - pos)
				return false;
			while (count--) {
				output[pos] = output[pos - distance];
				++pos;
			}
		}
	}
	return false;
}

Common::SeekableReadStream *Srf::stream(uint16 id) const {
	if (id >= _nodes.size() || !_nodes[id].size)
		return nullptr;
	const Node &node = _nodes[id];
	// All shipped members are under 400 KiB. Bound allocations on damaged media.
	const uint32 maxSize = 16 * 1024 * 1024;
	if (node.size > maxSize || !_file.seek(node.offset))
		return nullptr;
	byte *data = (byte *)malloc(node.size);
	if (!data || _file.read(data, node.size) != node.size || _file.err()) {
		free(data);
		return nullptr;
	}
	if (!_congo || node.size < 8 || memcmp(data, "SEFCLS01", 8))
		return new Common::MemoryReadStream(data, node.size, DisposeAfterUse::YES);

	Common::MemoryReadStream packed(data, node.size, DisposeAfterUse::YES);
	const uint32 size = node.size >= 12 ? READ_LE_UINT32(data + 8) : 0;
	if (!size || size > maxSize)
		return nullptr;
	byte *output = (byte *)malloc(size);
	if (!output || !decompress(packed, output, size)) {
		free(output);
		return nullptr;
	}
	return new Common::MemoryReadStream(output, size, DisposeAfterUse::YES);
}

} // End of namespace SlickRock
