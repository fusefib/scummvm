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

#ifndef STOS_PERSEE_RESOURCES_H
#define STOS_PERSEE_RESOURCES_H

#include "common/noncopyable.h"

#include "stos/shared/graphics/font.h"
#include "stos/shared/graphics/packed_picture.h"
#include "stos/shared/graphics/sprite_bank.h"

#include "stos/persee/program.h"

namespace Stos {

namespace Persee {

class Resources : Common::NonCopyable {
public:
	bool load(Common::String &error, const Common::String &language = Common::String());
	const Program &program() const { return _program; }
	const Common::String &introNarration() const { return _introNarration; }
	const StosPackedPicture &picture(PictureId id) const { return _pictures[id]; }
	enum IntroPicture { kTitle, kBoat, kLast, kBard, kMyth, kIntroPictureCount };
	const StosPackedPicture &introPicture(IntroPicture picture) const { return _introPictures[picture]; }
	const StosPackedPicture &athenaPicture() const { return _athenaPicture; }
	const StosFont &mainFont() const { return _mainFont; }
	const StosFont &systemFont() const { return _systemFont; }
	const StosSpriteBank &mainSprites() const { return _mainSprites; }
	const StosSpriteBank &systemCursors() const { return _lowCursors; }
	const Common::Array<PictureId> &endingPictures() const { return _endingPictures; }

	Common::Array<byte> mainMusic, introMusic, endingMusic;
	StosSpriteBank boatSprites, mapMarker;

private:
	Program _program;
	Common::String _introNarration;
	StosPackedPicture _introPictures[kIntroPictureCount], _athenaPicture;
	StosPackedPicture _pictures[kPictureCount];
	StosFont _mainFont, _systemFont;
	StosSpriteBank _mainSprites, _lowCursors;
	Common::Array<PictureId> _endingPictures;

	bool loadPrograms(Common::String &error, const Common::String &language);
	bool loadEmbedded(const StosProgramFile &source, uint bank, StosPackedPicture &picture, Common::String &error);
	bool loadSprites(const StosProgramFile &main, const StosProgramFile &intro, Common::String &error);
	bool loadFonts(const StosProgramFile &main, Common::String &error);
	bool readPictureLists(const StosProgramFile &intro, const StosProgramFile &ending, Common::String &error);
};

} // namespace Persee

} // namespace Stos

#endif // STOS_PERSEE_RESOURCES_H
