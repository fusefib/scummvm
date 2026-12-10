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

#ifndef PRISONER_MAC_LOADER_H
#define PRISONER_MAC_LOADER_H

#include "prisoner/mac/archive.h"
#include "prisoner/resourcemgr.h"

namespace Common {
class FSNode;
class MacResManager;
}

namespace Prisoner {

class MacResourceLoader : public ResourceLoader {
public:
	explicit MacResourceLoader(char languagePrefix);
	static void addMacSearchPaths(const Common::FSNode &gameDirectory);
	bool initializeMac();
	uint32 getMacMusicIndex(const Common::String &pakName, int16 pakSlot) const;
	bool isMacintosh() const override { return true; }
	byte *load(Common::String &pakName, int16 pakSlot, int16 type, uint32 &dataSize) override;
	const Common::String &getMacError() const { return _macError; }

private:
	bool readMacApplicationDirectory(Common::MacResManager *application, uint archive, uint16 resourceID,
		const _PakDirectoryEntry *fallback);
	MacKroArchive *findMacArchive(int16 type);

	char _macLanguagePrefix;
	MacKroArchive _macArchives[3];
	Common::String _macError;
};

} // End of namespace Prisoner

#endif // PRISONER_MAC_LOADER_H
