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

#ifndef VNM_RESOURCE_H
#define VNM_RESOURCE_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/str.h"

namespace VNM {

// GNC and DTA files use the same resource index and storage groups.
class ResourceFile {
public:
	explicit ResourceFile(bool packed = false);
	~ResourceFile();

	// Takes ownership, including on failure.
	bool open(Common::SeekableReadStream *stream);
	bool hasResource(uint16 id) const;
	uint32 resourceSize(uint16 id) const;
	bool preloadResource(uint16 id);
	Common::SeekableReadStream *readResource(uint16 id);
	const Common::String &getError() const { return _error; }

private:
	struct CacheEntry {
		uint16 group;
		Common::SharedPtr<byte> data;
	};
	Common::SeekableReadStream *_stream;
	const bool _packed;
	Common::Array<uint16> _ids;
	Common::Array<uint16> _groups;
	Common::Array<uint16> _boundaries;
	Common::Array<uint32> _offsets;
	Common::Array<CacheEntry> _cache;
	Common::String _error;

	void close();
	bool trimCache(uint32 incoming, bool all = false);
	Common::SharedPtr<byte> loadGroup(uint16 group);
	Common::SharedPtr<byte> loadResourceGroup(uint16 id);
	bool fail(const char *message);
	ResourceFile(const ResourceFile &);
	ResourceFile &operator=(const ResourceFile &);
};

} // End of namespace VNM

#endif // VNM_RESOURCE_H
