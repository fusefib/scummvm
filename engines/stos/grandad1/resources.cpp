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

#include "stos/grandad1/game.h"
#include "stos/grandad1/program.h"

#include "common/config-manager.h"
#include "common/file.h"
#include "common/util.h"

namespace Stos {

namespace Grandad1 {

static bool readFile(const Common::Path &name, Common::Array<byte> &data) {
	Common::File file;
	if (!file.open(name))
		return false;
	const int64 size = file.size();
	if (size <= 0 || size > 1024 * 1024)
		return false;
	data.resize(size);
	return file.read(data.data(), data.size()) == data.size() && !file.err();
}

static bool loadPicture(const Common::String &name, StosPackedPicture &picture) {
	Common::Array<byte> data;
	return readFile(Common::Path(name), data) && picture.decode(data.data(), data.size());
}

bool Grandad1Game::loadEmbeddedAssets() {
	Common::Array<byte> packed, image;
	if (!readFile(Common::Path("GRANDAD.PRG"), packed) && !readFile(Common::Path("AUTO/GRANDAD.PRG"), packed))
		return false;
	if (!unpackProgram(packed, image) || !_text.load(image))
		return false;

	// Both wrappers expand to the same bank layout. Use the first Window font.
	if (!_font.load(&image[0x4fa0a], StosFont::kDataSize) ||
	    !_sprites.loadBank(&image[0x56182], 0x66de0 - 0x56182) || !_sprites.image(38))
		return false;

	_musicBank.assign(&image[0x66e82], &image[0x66e82 + 598]);
	return true;
}

Common::Error Grandad1Game::initialize(StosPresenter &presenter) {
	if (!loadEmbeddedAssets())
		return Common::Error(Common::kReadingFailed, "Cannot read Grandad's program data.");
	if (!loadPicture("TITLE.MBK", _title) || !loadPicture("TITLEMSK.MBK", _titleMask))
		return Common::Error(Common::kReadingFailed, "Cannot load Grandad's title pictures.");
	_showActiveTarget = ConfMan.getBool("grandad_active_target");
	_presenter = &presenter;
	if (!_launchFromSave)
		beginTitle();
	return Common::kNoError;
}

bool Grandad1Game::loadRoomAssets(int room) {
	const int image = room == kRoomGalleryMiddle || room == kRoomGalleryEast ? kRoomGalleryWest : room;
	const int mask = room == kRoomLanding || room == kRoomSwitchCupboard ? kRoomConservatory : image;

	// A failed load must leave the previous room and its mask together.
	StosPackedPicture picture, overlay;
	if (!loadPicture(Common::String::format("RM%02d.MBK", image), picture))
		return false;
	if (room != kRoomLarder && !loadPicture(Common::String::format("RM%02dMSK.MBK", mask), overlay))
		return false;
	_room = Common::move(picture);
	_roomMask = Common::move(overlay);
	return true;
}

} // namespace Grandad1

} // namespace Stos
