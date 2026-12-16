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

// Indexed UMV and Club Dead SCN use the same main track and PCM offsets.
class UMVTrack {
public:
	enum Result { kFrame, kEnd, kError };

	void rewind() { seekGroup(0); }
	void finish() { _next = _end; }
	uint fps() const { return _fps; }
	uint rate() const { return _rate; }

protected:
	struct Packet {
		uint32 kind, begin, end;
	};

	bool openTrack(Common::SeekableReadStream &file, Graphic &frame);
	uint32 trackEnd() const { return _end; }
	void seekGroup(uint32 start);
	bool hasPacket() const { return _next < _end; }
	bool readPacket(Common::SeekableReadStream &file, Packet &packet);
	bool readPictureHeader(Common::SeekableReadStream &chunk, uint32 &audioOffset, uint32 *number = nullptr) const;

private:
	uint32 _group, _groupEnd, _next, _end;
	uint32 _fps, _rate;
};

class UMVReader : public UMVTrack {
public:
	bool open(Common::SeekableReadStream &file, Graphic &frame);
	Result nextFrame(Common::SeekableReadStream &file, Graphic &frame, uint32 &audioOffset, bool strictEscapes);
};

} // End of namespace VNM

#endif // VNM_UMV_H
