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

#ifndef VNM_CLUBDEAD_SCN_H
#define VNM_CLUBDEAD_SCN_H

#include "vnm/umv.h"
#include "common/array.h"

namespace VNM {

namespace ClubDead {

class SCNReader : public UMVTrack {
public:
	bool open(Common::SeekableReadStream &file, Graphic &frame, bool mac);
	void rewind() {
		_resume = 0;
		UMVTrack::rewind();
	}
	uint32 last() const { return _last; }
	uint snapshotCount() const { return _snapshotCount; }
	uint spacing() const { return _spacing; }
	bool snapshot(Common::SeekableReadStream &file, Graphic &frame, uint index, uint32 &number);
	Result nextFrame(Common::SeekableReadStream &file, Graphic &frame, uint32 &audioOffset);

private:
	Common::Array<byte> _planes;
	bool _mac;
	uint32 _last, _resume;
	uint32 _snapshotCount, _spacing;

	bool decodePicture(Common::SeekableReadStream &chunk, Graphic &frame);
};

} // End of namespace ClubDead

} // End of namespace VNM

#endif // VNM_CLUBDEAD_SCN_H
