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

#include "stos/shared/grandad/resources.h"

#include "common/file.h"

namespace Stos {

namespace Grandad {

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

bool loadPicture(const Common::String &name, StosPackedPicture &picture) {
	Common::Array<byte> data;
	return readFile(Common::Path(name), data) && picture.decode(data.data(), data.size());
}

bool readProgram(const Common::Path &name, Common::Array<byte> &data) {
	return readFile(name, data) || readFile(Common::Path("AUTO").join(name), data);
}

bool loadRoom(int image, int mask, StosPackedPicture &room, StosPackedPicture &roomMask) {
	StosPackedPicture picture, overlay;
	if (!loadPicture(Common::String::format("RM%02d.MBK", image), picture))
		return false;
	if (mask >= 0 && !loadPicture(Common::String::format("RM%02dMSK.MBK", mask), overlay))
		return false;
	room = Common::move(picture);
	roomMask = Common::move(overlay);
	return true;
}

} // namespace Grandad

} // namespace Stos
