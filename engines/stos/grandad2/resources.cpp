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

#include "stos/grandad2/game.h"
#include "stos/grandad2/program.h"
#include "stos/shared/grandad/resources.h"
#include "stos/presenter.h"

#include "common/config-manager.h"
#include "common/textconsole.h"

namespace Stos {

namespace Grandad2 {

bool Grandad2Game::loadEmbeddedAssets() {
	Common::Array<byte> packed, image;
	if (!Grandad::readProgram(Common::Path("GRANDAD2.PRG"), packed) ||
	    !unpackProgram(packed, image) || !_text.load(image))
		return false;

	// Offsets in this program exclude the 28-byte executable header.
	return _font.load(&image[0x73300], StosFont::kDataSize) &&
	       _sprites.loadBank(&image[0x79a78], 0x84b86 - 0x79a78) && _sprites.image(36);
}

Common::Error Grandad2Game::initialize(StosPresenter &presenter) {
	if (!loadEmbeddedAssets())
		return Common::Error(Common::kReadingFailed, "Cannot read Grandad 2's program data.");
	if (!_samples.load(Common::Path("SOUND.MBK")))
		warning("Grandad 2: Cannot load SOUND.MBK");
	_showActiveTarget = ConfMan.getBool("grandad_active_target");

	if (!_launchFromSave) {
		if (!Grandad::loadPicture("TITLE.MBK", _title))
			return Common::Error(Common::kReadingFailed, "Cannot load Grandad 2's title picture.");
		if (!_music.load(Common::Path("GRANDAD.ABK")))
			warning("Grandad 2: Cannot load GRANDAD.ABK");
		presenter.setPalette(_title.paletteWords());
		_screen.blitFrom(_title.surface());
		const Common::String &prompt = _text[kTextTitlePrompt];
		_ui.cellText(prompt, (40 - (int)prompt.size()) / 2, 23, 15);
		presenter.submit(_screen.rawSurface());
	}
	_presenter = &presenter;
	return Common::kNoError;
}

bool Grandad2Game::loadRoomAssets(int room) {
	return Grandad::loadRoom(room, room, _room, _roomMask);
}

} // namespace Grandad2

} // namespace Stos
