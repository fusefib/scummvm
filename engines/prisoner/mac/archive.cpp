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

#include "common/compression/deflate.h"
#include "common/endian.h"
#include "common/macresman.h"
#include "common/memstream.h"

#include "prisoner/mac/archive.h"

namespace Prisoner {

static const uint32 kMacMaxResourceSize = 64 * 1024 * 1024;

MacKroArchive::MacKroArchive() : _macStream(nullptr) {
}

MacKroArchive::~MacKroArchive() {
	closeMac();
}

bool MacKroArchive::failMac(const char *message) {
	_macError = message;
	return false;
}

void MacKroArchive::closeMac() {
	delete _macStream;
	_macStream = nullptr;
	_macEntries.clear();
	_macDirectory.clear();
}

bool MacKroArchive::openMac(const Common::Path &fileName) {
	closeMac();
	_macError.clear();
	_macStream = Common::MacResManager::openFileOrDataFork(fileName);
	if (!readMacIndex()) {
		closeMac();
		return false;
	}
	return true;
}

bool MacKroArchive::readMacIndex() {
	if (!_macStream)
		return failMac("Could not open Macintosh KRO data fork");
	const int64 fileSize = _macStream->size();
	if (fileSize < 8 || fileSize > 0xFFFFFFFFLL || !_macStream->seek(0))
		return failMac("Invalid Macintosh KRO size");
	if (_macStream->readUint32BE() != MKTAG('B', 'u', 'r', 'p'))
		return failMac("Missing Macintosh KRO signature");

	const uint32 count = _macStream->readUint32BE();
	if (!count || count > ((uint64)fileSize - 8) / 20)
		return failMac("Macintosh KRO index exceeds the file");
	const uint32 tableEnd = 8 + count * 20;
	_macEntries.reserve(count);
	for (uint32 i = 0; i < count; ++i) {
		KroArchiveEntry entry;
		entry.size = _macStream->readUint32BE();
		entry.compressedSize = _macStream->readUint32BE();
		_macStream->readUint32BE(); // Unused index word.
		entry.offset = _macStream->readUint32BE();
		// This field retains 04 00 00 00 for DEFLATE, unlike the BE index words.
		entry.compressionType = _macStream->readUint32LE();
		if (entry.size > kMacMaxResourceSize || entry.compressedSize > kMacMaxResourceSize ||
			entry.offset < tableEnd || (uint64)entry.offset + entry.compressedSize > (uint64)fileSize)
			return failMac("Macintosh KRO entry exceeds its supported extent");
		if (entry.compressionType != 0 && entry.compressionType != 4)
			return failMac("Unsupported Macintosh KRO compression tag");
		if (entry.compressionType == 0 && entry.size != entry.compressedSize)
			return failMac("Macintosh KRO raw sizes disagree");
		_macEntries.push_back(entry);
	}
	if (_macStream->err() || _macStream->eos())
		return failMac("Incomplete Macintosh KRO index");
	return true;
}

bool MacKroArchive::readMacDirectory(const Common::Path &fileName) {
	Common::SeekableReadStream *stream = Common::MacResManager::openFileOrDataFork(fileName);
	if (!stream)
		return failMac("Could not open Macintosh language directory");
	const bool result = readMacDirectory(*stream);
	delete stream;
	return result;
}

bool MacKroArchive::readMacDirectory(Common::SeekableReadStream &stream) {
	_macError.clear();
	_macDirectory.clear();
	if (stream.size() - stream.pos() < 4)
		return failMac("Incomplete Macintosh directory length");
	const uint32 length = stream.readUint32BE();
	if (length < 4 || length > kMacMaxResourceSize || length > (uint64)(stream.size() - stream.pos()))
		return failMac("Invalid Macintosh directory length");
	Common::Array<byte> bytes;
	bytes.resize(length);
	if (stream.read(&bytes[0], length) != length)
		return failMac("Incomplete Macintosh encrypted directory");
	byte key = 0x5A;
	for (uint32 i = 0; i < length; ++i) {
		bytes[i] ^= key;
		key = bytes[i];
	}
	Common::MemoryReadStream directory(&bytes[0], length);
	const uint32 count = directory.readUint32BE();
	if (!count || (uint64)count * 12 + 4 != length)
		return failMac("Invalid Macintosh package-directory record count");
	Common::Array<PakDirectoryEntry> entries;
	entries.reserve(count);
	for (uint32 i = 0; i < count; ++i) {
		char name[9];
		directory.read(name, 8);
		name[8] = 0;
		PakDirectoryEntry entry;
		entry.pakName = name;
		entry.baseIndex = directory.readUint32BE();
		if (entry.pakName.empty() || entry.baseIndex >= _macEntries.size())
			return failMac("Macintosh package base is outside its KRO archive");
		for (uint j = 0; j < entries.size(); ++j) {
			if (entries[j].pakName.equalsIgnoreCase(entry.pakName))
				return failMac("Duplicate Macintosh package name");
		}
		entries.push_back(entry);
	}
	_macDirectory.swap(entries);
	return true;
}

bool MacKroArchive::setMacDirectory(const _PakDirectoryEntry *directory) {
	_macDirectory.clear();
	for (const _PakDirectoryEntry *item = directory; item && item->pakName; ++item) {
		if (item->baseIndex >= _macEntries.size())
			return failMac("Compiled Macintosh package base is outside its KRO archive");
		PakDirectoryEntry entry;
		entry.pakName = item->pakName;
		entry.baseIndex = item->baseIndex;
		_macDirectory.push_back(entry);
	}
	return !_macDirectory.empty() || failMac("Empty Macintosh package directory");
}

bool MacKroArchive::findMacPakBase(const Common::String &pakName, uint32 &base) const {
	for (uint i = 0; i < _macDirectory.size(); ++i) {
		if (_macDirectory[i].pakName.equalsIgnoreCase(pakName)) {
			base = _macDirectory[i].baseIndex;
			return true;
		}
	}
	return false;
}

byte *MacKroArchive::loadMacEntry(uint32 index, uint32 &size) {
	size = 0;
	_macError.clear();
	if (!_macStream || index >= _macEntries.size()) {
		failMac("Macintosh KRO resource index is out of range");
		return nullptr;
	}
	const KroArchiveEntry &entry = _macEntries[index];
	if (!_macStream->seek(entry.offset)) {
		failMac("Could not seek to Macintosh KRO resource");
		return nullptr;
	}
	byte *data = (byte *)malloc(entry.size ? entry.size : 1);
	if (!data) {
		failMac("Could not allocate Macintosh KRO resource");
		return nullptr;
	}
	bool valid;
	if (entry.compressionType == 0) {
		valid = _macStream->read(data, entry.size) == entry.size;
	} else {
		Common::Array<byte> packed;
		packed.resize(entry.compressedSize ? entry.compressedSize : 1);
		uint unpackedSize = entry.size;
		valid = _macStream->read(&packed[0], entry.compressedSize) == entry.compressedSize &&
			Common::inflateZlibHeaderless(data, &unpackedSize, &packed[0], entry.compressedSize) &&
			unpackedSize == entry.size;
	}
	if (!valid) {
		free(data);
		failMac("Incomplete or invalid Macintosh KRO resource payload");
		return nullptr;
	}
	size = entry.size;
	return data;
}

} // End of namespace Prisoner
