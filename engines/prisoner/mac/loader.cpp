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

#include "common/archive.h"
#include "common/endian.h"
#include "common/macresman.h"
#include "common/textconsole.h"

#include "prisoner/mac/language.h"
#include "prisoner/mac/loader.h"

namespace Prisoner {

MacResourceLoader::MacResourceLoader(char languagePrefix) : _macLanguagePrefix(languagePrefix) {
}

void MacResourceLoader::addMacSearchPaths(const Common::FSNode &gameDirectory) {
	// Movies and Speech contain bundled demos, not Prisoner game data.
	SearchMan.addSubDirectoryMatching(gameDirectory, "mac_kro");
	SearchMan.addSubDirectoryMatching(gameDirectory, "mac_mux");
}

bool MacResourceLoader::readMacApplicationDirectory(Common::MacResManager *application, uint archive, uint16 resourceID,
		const _PakDirectoryEntry *fallback) {
	bool result;
	if (application) {
		Common::SeekableReadStream *stream = application->getResource(MKTAG('D', 'A', 'T', 'A'), resourceID);
		if (!stream) {
			_macError = Common::String::format("Macintosh application is missing DATA %u", resourceID);
			return false;
		}
		result = _macArchives[archive].readMacDirectory(*stream);
		delete stream;
	} else {
		result = _macArchives[archive].setMacDirectory(fallback);
	}
	if (!result)
		_macError = _macArchives[archive].getMacError();
	return result;
}

bool MacResourceLoader::initializeMac() {
	_macError.clear();
	if (getMacLanguage(_macLanguagePrefix) == Common::UNK_LANG) {
		_macError = "Unsupported Macintosh data-language prefix";
		return false;
	}
	const Common::String languageKro = Common::String::format("%c_KLANG.KRO", _macLanguagePrefix);
	const Common::Path paths[] = {Common::Path("KSVGA.KRO"), Common::Path("KSOUND.KRO"), Common::Path(languageKro)};
	for (uint i = 0; i < ARRAYSIZE(paths); ++i) {
		if (!_macArchives[i].openMac(paths[i])) {
			_macError = Common::String::format("%s: %s", paths[i].toString().c_str(),
				_macArchives[i].getMacError().c_str());
			return false;
		}
	}
	const Common::Path applicationPath("Prisoner of Ice");
	Common::MacResManager application;
	Common::MacResManager *directories = nullptr;
	if (application.open(applicationPath) && application.hasResFork())
		directories = &application;
	if (!readMacApplicationDirectory(directories, 0, 132, getPrisonerGraphicsDirectory()) ||
			!readMacApplicationDirectory(directories, 1, 131, getPrisonerSoundDirectory()))
		return false;
	// DATA 137 in the application contains a French directory. The selected
	// language's external BIN is authoritative for each translation.
	const Common::Path languageBin(Common::String::format("%c_KLANG.BIN", _macLanguagePrefix));
	if (!_macArchives[2].readMacDirectory(languageBin)) {
		_macError = _macArchives[2].getMacError();
		return false;
	}
	return true;
}

uint32 MacResourceLoader::getMacMusicIndex(const Common::String &pakName, int16 pakSlot) const {
	uint32 base = 0;
	if (pakSlot < 0 || !_macArchives[1].findMacPakBase(pakName, base))
		error("Unknown Macintosh music package %s slot %d", pakName.c_str(), pakSlot);
	return base + (uint32)pakSlot;
}

static bool hasMacResourceType(const int16 *types, int16 type) {
	for (; *types != -1; ++types) {
		if (*types == type)
			return true;
	}
	return false;
}

MacKroArchive *MacResourceLoader::findMacArchive(int16 type) {
	if (hasMacResourceType(getPrisonerGraphicsResourceTypes(), type))
		return &_macArchives[0];
	if (hasMacResourceType(getPrisonerSoundResourceTypes(), type))
		return &_macArchives[1];
	if (hasMacResourceType(getPrisonerLanguageResourceTypes(), type))
		return &_macArchives[2];
	return nullptr;
}

byte *MacResourceLoader::load(Common::String &pakName, int16 pakSlot, int16 type, uint32 &dataSize) {
	dataSize = 0;
	MacKroArchive *archive = findMacArchive(type);
	Common::String localizedName = pakName;
	if (archive == &_macArchives[2] && !localizedName.empty())
		localizedName.setChar(_macLanguagePrefix, 0);
	uint32 base = 0;
	if (!archive || pakSlot < 0 || !archive->findMacPakBase(localizedName, base))
		error("MacResourceLoader: %s slot %d type %d: Unknown Macintosh resource type, package, or slot",
			pakName.c_str(), pakSlot, type);
	byte *data = archive->loadMacEntry(base + (uint32)pakSlot, dataSize);
	if (!data)
		error("MacResourceLoader: %s slot %d type %d: %s", pakName.c_str(), pakSlot, type,
			archive->getMacError().c_str());
	return data;
}

} // End of namespace Prisoner
