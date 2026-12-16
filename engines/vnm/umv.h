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

#ifndef VNM_UMV_H
#define VNM_UMV_H

#include "common/scummsys.h"

namespace Common {
class SeekableReadStream;
}

namespace VNM {

struct Graphic;

// Main track only. The caller owns the stream, frame and playback clock.
class UMVReader {
public:
	enum Result { kFrame, kEnd, kError };

	bool open(Common::SeekableReadStream &file, Graphic &frame);
	void rewind();
	void finish() { _next = _end; }
	uint fps() const { return _fps; }
	uint rate() const { return _rate; }
	Result nextFrame(Common::SeekableReadStream &file, Graphic &frame, uint32 &audioOffset, bool strictEscapes);

private:
	uint32 _group, _groupEnd, _next, _end;
	uint32 _fps, _rate;
};

} // End of namespace VNM

#endif // VNM_UMV_H
