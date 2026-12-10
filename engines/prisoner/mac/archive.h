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

#ifndef PRISONER_MAC_ARCHIVE_H
#define PRISONER_MAC_ARCHIVE_H

#include "common/array.h"
#include "common/path.h"
#include "common/stream.h"
#include "common/str.h"

#include "prisoner/kroarchive.h"

namespace Prisoner {

/** Macintosh KRO index and encrypted package-directory reader. */
class MacKroArchive {
public:
	MacKroArchive();
	~MacKroArchive();

	bool openMac(const Common::Path &fileName);
	void closeMac();

	bool readMacDirectory(Common::SeekableReadStream &stream);
	bool readMacDirectory(const Common::Path &fileName);
	bool setMacDirectory(const _PakDirectoryEntry *directory);
	bool findMacPakBase(const Common::String &pakName, uint32 &base) const;
	byte *loadMacEntry(uint32 index, uint32 &size);

	const Common::String &getMacError() const { return _macError; }

private:
	MacKroArchive(const MacKroArchive &);
	MacKroArchive &operator=(const MacKroArchive &);
	bool failMac(const char *message);
	bool readMacIndex();

	Common::SeekableReadStream *_macStream;
	Common::Array<KroArchiveEntry> _macEntries;
	Common::Array<PakDirectoryEntry> _macDirectory;
	Common::String _macError;
};

} // End of namespace Prisoner

#endif // PRISONER_MAC_ARCHIVE_H
