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

#include "stos/persee/resources.h"

#include "common/config-manager.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/path.h"
#include "common/textconsole.h"

#include "stos/persee/translation.h"

namespace Stos {

namespace Persee {

static bool readFile(const char *name, Common::Array<byte> &bytes, Common::String &error, const char *directory = nullptr) {
	Common::File file;
	const Common::Path path(name);
	if (!file.open(path) && (!directory || !file.open(Common::Path(directory).join(path)))) {
		error = Common::String::format("Persée: missing %s. Copy the files from both discs.", name);
		return false;
	}
	const int64 length = file.size();
	if (length <= 0 || length > 4 * 1024 * 1024) {
		error = Common::String::format("Persée: invalid size for '%s'.", name);
		return false;
	}
	bytes.resize(static_cast<uint32>(length));
	if (file.read(bytes.data(), bytes.size()) != bytes.size() || file.err()) {
		error = Common::String::format("Persée: could not read all of '%s'.", name);
		return false;
	}
	return true;
}

bool Resources::loadEmbedded(const StosProgramFile &source, uint bank, StosPackedPicture &picture, Common::String &error) {
	const byte *bytes = nullptr;
	uint32 size = 0;
	if (!source.bankData(bank, bytes, size) || !picture.decode(bytes, size)) {
		error = Common::String::format("Persée: malformed embedded picture bank %u.", bank);
		return false;
	}
	return true;
}

static void keepBank(const StosProgramFile &source, uint id, Common::Array<byte> &bank) {
	const byte *data;
	uint32 size;
	if (source.bankData(id, data, size))
		bank = Common::Array<byte>(data, size);
}

bool Resources::load(Common::String &error, const Common::String &language) {
	if (!loadPrograms(error, language))
		return false;

	Common::Array<byte> bytes;
	for (uint i = 0; i < ARRAYSIZE(_pictures); ++i) {
		const Common::String filename = Common::String(picturePrefix(static_cast<PictureId>(i))) + "PAC";
		if (!readFile(filename.c_str(), bytes, error))
			return false;
		if (!_pictures[i].decode(bytes.data(), bytes.size(), i == kPicturePE)) {
			error = Common::String::format("Persée: invalid picture '%s'.", filename.c_str());
			return false;
		}
	}
	return true;
}

bool Resources::loadPrograms(Common::String &error, const Common::String &language) {
	StosProgramFile main, intro, ending;
	Common::Array<byte> bytes;
	if (!readFile("PERSEE.PRO", bytes, error) || !main.load(bytes, &error) ||
	    !readFile("PRES.BAS", bytes, error, "STOS") || !intro.load(bytes, &error) ||
	    !readFile("F.PRO", bytes, error) || !ending.load(bytes, &error))
		return false;
	if (!readPictureLists(intro, ending, error))
		return false;

	bool translated = false;
	if (!language.empty()) {
		// Ignore extra paths, as in the launcher.
		Common::File file;
		Translation text;
		translated = file.open(Common::FSNode(ConfMan.getPath("path")).getChild("persee.dat")) &&
		             text.load(file, language) && _program.load(main, nullptr, &text, &_introNarration);
		if (!translated)
			warning("Persée: cannot load '%s', using French", language.c_str());
	}
	if (!translated && !_program.load(main, &error))
		return false;

	keepBank(main, 3, mainMusic);
	keepBank(intro, 3, introMusic);
	keepBank(ending, 3, endingMusic);

	static const uint introBanks[kIntroPictureCount] = {6, 7, 8, 10, 15};
	for (uint i = 0; i < ARRAYSIZE(introBanks); ++i)
		if (!loadEmbedded(intro, introBanks[i], _introPictures[i], error))
			return false;

	return loadEmbedded(main, 8, _athenaPicture, error) && loadSprites(main, intro, error) && loadFonts(main, error);
}

bool Resources::loadSprites(const StosProgramFile &main, const StosProgramFile &intro, Common::String &error) {
	const byte *bank = nullptr;
	uint32 size = 0;
	if (!main.bankData(1, bank, size) || !_mainSprites.loadBank(bank, size, 1) ||
	    !_mainSprites.image(25)) {
		error = "Persée: invalid book sprites.";
		return false;
	}

	// Missing sprites disable the boat sequence or map.
	if (intro.bankData(1, bank, size))
		boatSprites.loadBank(bank, size);
	if (main.bankData(4, bank, size))
		mapMarker.loadBank(bank, size);

	Common::Array<byte> bytes;
	if (!readFile("MOUSE.SPR", bytes, error, "STOS"))
		return false;
	if (!_lowCursors.loadBank(bytes.data(), bytes.size()) || !_lowCursors.image(2)) {
		error = "Persée: missing picture cursor.";
		return false;
	}
	return true;
}

bool Resources::loadFonts(const StosProgramFile &main, Common::String &error) {
	const byte *bank = nullptr;
	uint32 size = 0;
	Common::Array<byte> bytes;
	if (!main.bankData(5, bank, size) || size < StosFont::kDataSize ||
	    !_mainFont.load(bank, StosFont::kDataSize)) {
		error = "Persée: invalid custom window font in bank 5.";
		return false;
	}
	if (!readFile("8X8.CR0", bytes, error, "STOS"))
		return false;
	if (bytes.size() < StosFont::kDataSize || !_systemFont.load(bytes.data(), StosFont::kDataSize)) {
		error = "Persée: invalid STOS system font.";
		return false;
	}
	return true;
}

bool Resources::readPictureLists(const StosProgramFile &intro, const StosProgramFile &ending, Common::String &error) {
	for (uint line = 80; line <= 90; line += 10) {
		const StosProgramFile::Line *pictures = ending.line(line);
		if (!pictures)
			continue;
		for (uint i = 0; i < pictures->strings.size(); ++i) {
			const PictureId image = findPicture(pictures->strings[i] + ".");
			if (image < 0) {
				error = "Persée: ending references an unavailable picture.";
				return false;
			}
			_endingPictures.push_back(image);
		}
	}
	_introNarration = intro.literal(110, 0);
	if (_endingPictures.empty() || _introNarration.empty()) {
		error = "Persée: missing introduction text or ending pictures.";
		return false;
	}
	return true;
}

} // namespace Persee

} // namespace Stos
