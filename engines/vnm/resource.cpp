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

#include "vnm/resource.h"
#include "vnm/orpheo/resource.h"
#include "common/endian.h"
#include "common/memstream.h"

namespace VNM {

namespace {

class ResourceReadStream : public Common::MemoryReadStream {
public:
	ResourceReadStream(const Common::SharedPtr<byte> &data, uint32 offset, uint32 size)
		: Common::MemoryReadStream(data.get() + offset, size), _owner(data) {
	}

	bool seek(int64 offset, int whence = SEEK_SET) override {
		int64 base;
		switch (whence) {
		case SEEK_SET:
			base = 0;
			break;
		case SEEK_CUR:
			base = pos();
			break;
		case SEEK_END:
			base = size();
			break;
		default:
			return false;
		}

		// Check before addition so even overflowing offsets leave the stream intact.
		if (offset < -base || offset > size() - base)
			return false;
		return Common::MemoryReadStream::seek(base + offset, SEEK_SET);
	}

private:
	// The base views one resource; this reference keeps its entire group alive.
	Common::SharedPtr<byte> _owner;
};

} // End of anonymous namespace

static const uint32 kMaxCacheBytes = 16 * 1024 * 1024;
static const uint kMaxCacheGroups = 256;

ResourceFile::ResourceFile(bool packed) : _stream(nullptr), _packed(packed) {
}

ResourceFile::~ResourceFile() {
	close();
}

void ResourceFile::close() {
	delete _stream;
	_stream = nullptr;
	_ids.clear();
	_groups.clear();
	_boundaries.clear();
	_offsets.clear();
	_cache.clear();
}

bool ResourceFile::fail(const char *message) {
	_error = message;
	close();
	return false;
}

bool ResourceFile::open(Common::SeekableReadStream *stream) {
	close();
	_error.clear();
	_stream = stream;
	if (!_stream || _stream->size() < 10 || !_stream->seek(0))
		return fail("Missing or truncated resource archive");

	const uint32 map = _stream->readUint32BE();
	if (map < 4 || map > _stream->size() - 6 || !_stream->seek(map))
		return fail("Invalid resource map offset");

	byte header[6];
	if (_stream->read(header, sizeof(header)) != sizeof(header) || _stream->err())
		return fail("Could not read resource map header");
	const uint16 logicalCount = READ_BE_UINT16(header);
	const uint16 physicalCount = READ_BE_UINT16(header + 2);
	const uint16 groupCount = READ_BE_UINT16(header + 4);
	const uint32 mapSize = 6 + uint32(logicalCount) * 2 +
		(uint32(physicalCount) + 1) * 4 + uint32(physicalCount) * 2 +
		(uint32(groupCount) + 1) * 2;
	if (!logicalCount || !physicalCount || !groupCount || mapSize > _stream->size() - map)
		return fail("Truncated resource map");
	byte *buffer = (byte *)malloc(mapSize - sizeof(header));
	if (!buffer)
		return fail("Could not allocate resource map");
	Common::MemoryReadStream mapStream(buffer, mapSize - sizeof(header), DisposeAfterUse::YES);
	if (_stream->read(buffer, mapStream.size()) != uint32(mapStream.size()) || _stream->err())
		return fail("Could not read resource map");

	_ids.resize(logicalCount);
	for (uint i = 0; i < logicalCount; ++i) {
		_ids[i] = mapStream.readUint16BE();
		if (_ids[i] != 0xffff && _ids[i] >= physicalCount)
			return fail("Invalid logical resource index");
	}

	_offsets.resize(uint(physicalCount) + 1);
	for (uint i = 0; i <= physicalCount; ++i) {
		_offsets[i] = mapStream.readUint32BE();
		if (_offsets[i] < 4 || _offsets[i] > map ||
			(i && _offsets[i] < _offsets[i - 1]))
			return fail("Invalid resource extent");
	}

	_groups.resize(physicalCount);
	_boundaries.resize(uint(groupCount) + 1);
	for (uint i = 0; i < physicalCount; ++i)
		_groups[i] = mapStream.readUint16BE();
	for (uint i = 0; i <= groupCount; ++i) {
		_boundaries[i] = mapStream.readUint16BE();
		if (_boundaries[i] > physicalCount || (i && _boundaries[i] < _boundaries[i - 1]))
			return fail("Invalid resource group boundary");
	}
	if (_boundaries[0] != 0 || _boundaries[groupCount] != physicalCount)
		return fail("Resource groups do not cover the archive");
	for (uint i = 0; i < physicalCount; ++i) {
		const uint group = _groups[i];
		if (group >= groupCount || i < _boundaries[group] || i >= _boundaries[group + 1])
			return fail("Inconsistent resource group membership");
	}
	if (mapStream.err() || mapStream.eos())
		return fail("Could not read resource map");
	return true;
}

bool ResourceFile::hasResource(uint16 id) const {
	return _stream && id < _ids.size() && _ids[id] != 0xffff;
}

uint32 ResourceFile::resourceSize(uint16 id) const {
	if (!hasResource(id))
		return 0;
	const uint index = _ids[id];
	return _offsets[index + 1] - _offsets[index];
}

bool ResourceFile::trimCache(uint32 incoming, bool all) {
	// On a miss, the incoming and cached groups are disjoint extents
	// below the same 32-bit map offset.
	uint32 bytes = incoming;
	for (uint i = 0; i < _cache.size(); ++i) {
		const uint group = _cache[i].group;
		bytes += _offsets[_boundaries[group + 1]] - _offsets[_boundaries[group]];
	}
	// Live streams keep their buffers; admit new cache entries only within budget.
	for (uint i = 0; i < _cache.size() && (all || _cache.size() >= kMaxCacheGroups || bytes > kMaxCacheBytes);) {
		if (_cache[i].data.unique()) {
			const uint group = _cache[i].group;
			bytes -= _offsets[_boundaries[group + 1]] - _offsets[_boundaries[group]];
			_cache.remove_at(i);
		} else {
			++i;
		}
	}
	return _cache.size() < kMaxCacheGroups && bytes <= kMaxCacheBytes;
}

static void freeResource(byte *data) {
	free(data);
}

Common::SharedPtr<byte> ResourceFile::loadGroup(uint16 group) {
	for (uint i = 0; i < _cache.size(); ++i) {
		if (_cache[i].group == group) {
			CacheEntry entry = _cache[i];
			_cache.remove_at(i);
			_cache.push_back(entry);
			return entry.data;
		}
	}
	const uint32 start = _offsets[_boundaries[group]];
	const uint32 size = _offsets[_boundaries[group + 1]] - start;
	_stream->clearErr();
	if (!_stream->seek(start)) {
		_error = "Could not seek to resource";
		return Common::SharedPtr<byte>();
	}
	bool cache = trimCache(size);
	byte *buffer = (byte *)malloc(size);
	if (!buffer) {
		cache = trimCache(size, true);
		buffer = (byte *)malloc(size);
	}
	if (!buffer) {
		_error = "Could not allocate resource buffer";
		return Common::SharedPtr<byte>();
	}
	if (_stream->read(buffer, size) != size || _stream->err()) {
		free(buffer);
		_error = "Could not read complete resource";
		return Common::SharedPtr<byte>();
	}
	CacheEntry entry;
	entry.group = group;
	entry.data = Common::SharedPtr<byte>(buffer, freeResource);
	if (cache)
		_cache.push_back(entry);
	return entry.data;
}

Common::SharedPtr<byte> ResourceFile::loadResourceGroup(uint16 id) {
	_error.clear();
	if (!hasResource(id)) {
		_error = "Missing resource";
		return Common::SharedPtr<byte>();
	}
	if (!resourceSize(id)) {
		_error = "Empty resource";
		return Common::SharedPtr<byte>();
	}
	return loadGroup(_groups[_ids[id]]);
}

bool ResourceFile::preloadResource(uint16 id) {
	// A preload brings the storage group into memory. Decode individual
	// members when a script actually opens them.
	return loadResourceGroup(id).get() != nullptr;
}

Common::SeekableReadStream *ResourceFile::readResource(uint16 id) {
	Common::SharedPtr<byte> data = loadResourceGroup(id);
	if (!data)
		return nullptr;
	const uint group = _groups[_ids[id]];
	const uint32 start = _offsets[_boundaries[group]];
	const uint32 offset = _offsets[_ids[id]] - start;
	Common::SeekableReadStream *stream = new ResourceReadStream(data, offset, resourceSize(id));
	if (_packed) {
		stream = Orpheo::unpackResource(stream);
		if (!stream)
			_error = "Invalid packed resource";
	}
	return stream;
}

} // End of namespace VNM
