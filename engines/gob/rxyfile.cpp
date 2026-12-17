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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#include "common/stream.h"
#include "common/substream.h"

#include "gob/rxyfile.h"

namespace Gob {

RXYFile::RXYFile(Common::SeekableReadStream &rxy) :
	_realCount(0), _height(0), _maxWidth(0), _maxHeight(0) {
	Common::SeekableReadStreamEndianWrapper sub(&rxy, false, DisposeAfterUse::NO);

	load(sub);
}

RXYFile::RXYFile(Common::SeekableReadStreamEndian &rxy) :
	_realCount(0), _height(0), _maxWidth(0), _maxHeight(0) {
	load(rxy);
}

RXYFile::RXYFile(uint16 width, uint16 height) :
	_realCount(1), _height(height), _maxWidth(width), _maxHeight(height) {
	_coords.resize(1);

	_coords[0].left   = 0;
	_coords[0].top    = 0;
	_coords[0].right  = width  - 1;
	_coords[0].bottom = height - 1;
}

RXYFile::~RXYFile() {
}

uint RXYFile::size() const {
	return _coords.size();
}

void RXYFile::getMaxSize(uint16 &width, uint16 &height) const {
	width = _maxWidth;
	height = _maxHeight;
}

uint16 RXYFile::getHeight() const {
	return _height;
}

uint16 RXYFile::getRealCount() const {
	return _realCount;
}

const RXYFile::Coordinates &RXYFile::operator[](uint i) const {
	assert(i < _coords.size());

	return _coords[i];
}

void RXYFile::load(Common::SeekableReadStreamEndian &rxy) {
	if (rxy.size() < 2)
		return;

	rxy.seek(0);

	_realCount = rxy.readUint16();

	uint16 count = (rxy.size() - 2) / 8;

	_coords.resize(count);
	for (auto &coord : _coords) {
		coord.left   = rxy.readUint16();
		coord.right  = rxy.readUint16();
		coord.top    = rxy.readUint16();
		coord.bottom = rxy.readUint16();

		if (coord.left != 0xFFFF) {
			_height    = MAX<uint16>(_height, coord.bottom + 1);
			_maxWidth  = MAX<uint16>(_maxWidth, coord.right - coord.left + 1);
			_maxHeight = MAX<uint16>(_maxHeight, coord.bottom - coord.top + 1);
		}
	}
}

} // End of namespace Gob
