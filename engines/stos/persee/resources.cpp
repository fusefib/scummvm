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

#include "common/file.h"
#include "common/path.h"

namespace Stos {

namespace Persee {

static const char *const kPictureFiles[] = {
	"A.PAC", "B1.PAC", "C.PAC", "CL.PAC", "D.PAC", "F.PAC", "GR.PAC", "M.PAC", "M3.PAC", "MO.PAC",
	"P0.PAC", "P1.PAC", "P2.PAC", "P3.PAC", "P4.PAC", "P5.PAC", "P6.PAC", "P7.PAC", "P8.PAC", "P9.PAC",
	"P10.PAC", "P11.PAC", "P14.PAC", "P17.PAC", "PE.PAC", "ST.PAC"
};

static bool readFile(const char *name, Common::Array<byte> &bytes, Common::String &error) {
	Common::File file;
	if (!file.open(Common::Path(name))) {
		error = Common::String::format("Persée: missing %s. Copy both discs and keep the STOS folder.", name);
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

bool Resources::load(Common::String &error) {
	// Reserve stable slots for the ending sequence, then release the program
	// files before expanding the standalone pictures.
	_pictures.resize(ARRAYSIZE(kPictureFiles));
	if (!loadPrograms(error))
		return false;

	Common::Array<byte> bytes;
	for (uint i = 0; i < _pictures.size(); ++i) {
		const Common::String filename = kPictureFiles[i];
		if (!readFile(filename.c_str(), bytes, error))
			return false;
		if (!_pictures[i].decode(bytes.data(), bytes.size(), filename == "PE.PAC")) {
			error = Common::String::format("Persée: invalid picture '%s'.", filename.c_str());
			return false;
		}
	}
	return true;
}

bool Resources::loadPrograms(Common::String &error) {
	StosProgramFile main, intro, ending;
	Common::Array<byte> bytes;
	if (!readFile("PERSEE.PRO", bytes, error) || !main.load(bytes, &error))
		return false;

	if (!_program.load(main, &error))
		return false;
	if (!readFile("STOS/PRES.BAS", bytes, error) || !intro.load(bytes, &error) ||
	    !readFile("F.PRO", bytes, error) || !ending.load(bytes, &error))
		return false;

	keepBank(main, 3, mainMusic);
	keepBank(intro, 3, introMusic);
	keepBank(ending, 3, endingMusic);

	static const uint introBanks[kIntroPictureCount] = {6, 7, 8, 10, 15};
	for (uint i = 0; i < ARRAYSIZE(introBanks); ++i)
		if (!loadEmbedded(intro, introBanks[i], _introPictures[i], error))
			return false;

	// Only the Athena picture is used from PERSEE.PRO.
	return loadEmbedded(main, 8, _athenaPicture, error) && loadSprites(main, intro, error) &&
	       loadFonts(main, error) && readPictureLists(intro, ending, error);
}

bool Resources::loadSprites(const StosProgramFile &main, const StosProgramFile &intro, Common::String &error) {
	const byte *bank = nullptr;
	uint32 size = 0;
	if (!main.bankData(1, bank, size) || !_mainSprites.loadBank(bank, size, 1) ||
	    !_mainSprites.image(25)) {
		error = "Persée: invalid book sprites.";
		return false;
	}

	// Without these sprites the game skips the boat sequence or the map.
	if (intro.bankData(1, bank, size))
		boatSprites.loadBank(bank, size);
	if (main.bankData(4, bank, size))
		mapMarker.loadBank(bank, size);

	Common::Array<byte> bytes;
	if (!readFile("STOS/MOUSE.SPR", bytes, error))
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
	if (!readFile("STOS/8X8.CR0", bytes, error))
		return false;
	if (bytes.size() < StosFont::kDataSize || !_systemFont.load(bytes.data(), StosFont::kDataSize)) {
		error = "Persée: invalid STOS system font.";
		return false;
	}
	return true;
}

bool Resources::readPictureLists(const StosProgramFile &intro, const StosProgramFile &ending, Common::String &error) {
	for (uint i = 0; i < _program.scenes().size(); ++i) {
		const Scene &scene = _program.scenes()[i];
		if (scene.type == 'D' && scene.picture != "#" && !picture(scene.picture)) {
			error = Common::String::format("Persée: scene %u references unknown picture '%s'.", scene.id, scene.picture.c_str());
			return false;
		}
	}
	for (uint line = 80; line <= 90; line += 10) {
		const StosProgramFile::Line *pictures = ending.line(line);
		if (!pictures)
			continue;
		for (uint i = 0; i < pictures->strings.size(); ++i) {
			const StosPackedPicture *image = picture(pictures->strings[i]);
			if (!image) {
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

const StosPackedPicture *Resources::picture(const Common::String &key) const {
	if (key.empty() || key == "#")
		return nullptr;
	Common::String name = key;
	name.toUppercase();
	if (!name.hasSuffix(".PAC"))
		name += name.hasSuffix(".") ? "PAC" : ".PAC";
	for (uint i = 0; i < _pictures.size(); ++i)
		if (name == kPictureFiles[i])
			return &_pictures[i];
	return nullptr;
}

} // namespace Persee

} // namespace Stos
