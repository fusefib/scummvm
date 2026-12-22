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
#include "stos/shared/grandad/resources.h"

#include "common/config-manager.h"

namespace Stos {

namespace Grandad1 {

bool Grandad1Game::loadEmbeddedAssets() {
	Common::Array<byte> packed, image;
	if (!Grandad::readProgram(Common::Path("GRANDAD.PRG"), packed))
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
	if (!Grandad::loadPicture("TITLE.MBK", _title) || !Grandad::loadPicture("TITLEMSK.MBK", _titleMask))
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

	return Grandad::loadRoom(image, room == kRoomLarder ? -1 : mask, _room, _roomMask);
}

} // namespace Grandad1

} // namespace Stos
