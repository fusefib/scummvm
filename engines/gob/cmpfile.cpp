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
#include "common/str.h"

#include "gob/gob.h"
#include "gob/util.h"
#include "gob/surface.h"
#include "gob/video.h"
#include "gob/dataio.h"
#include "gob/rxyfile.h"
#include "gob/cmpfile.h"

namespace Gob {

CMPFile::CMPFile(GobEngine *vm, const Common::String &baseName,
				 uint16 width, uint16 height, uint8 bpp) :
	_maxWidth(0), _maxHeight(0), _surface(nullptr), _coordinates(nullptr) {

	if (baseName.empty())
		return;

	const Common::String cmpFile = Util::setExtension(baseName, ".CMP");
	if (!vm->_dataIO->hasFile(cmpFile))
		return;

	if (Common::SeekableReadStream *rxy = vm->_dataIO->getFile(Util::setExtension(baseName, ".RXY"))) {
		const bool bigEndian = vm->getEndiannessMethod() == kEndiannessMethodBE ||
		                       (vm->getEndiannessMethod() == kEndiannessMethodSystem &&
		                        vm->getEndianness() == kEndiannessBE);
		Common::SeekableReadStreamEndianWrapper sub(rxy, bigEndian, DisposeAfterUse::YES);
		_coordinates = new RXYFile(sub);
		height = _coordinates->getHeight();

		for (uint i = 0; i < _coordinates->size(); ++i) {
			const RXYFile::Coordinates &c = (*_coordinates)[i];
			if (c.left != 0xFFFF) {
				_maxWidth  = MAX<uint16>(_maxWidth, c.right - c.left + 1);
				_maxHeight = MAX<uint16>(_maxHeight, c.bottom - c.top + 1);
			}
		}
	} else {
		_coordinates = new RXYFile(width, height);
		_maxWidth = width;
		_maxHeight = height;
	}

	_surface = new Surface(width ? width : 320, height ? height : 200, bpp);

	Common::ScopedPtr<Common::SeekableReadStream> cmp(vm->_dataIO->getFile(cmpFile));
	if (!cmp)
		return;

	const uint32 size = cmp->size();
	byte *data = new byte[size];
	if (cmp->read(data, size) == size)
		vm->_video->drawPackedSprite(data, _surface->getWidth(), _surface->getHeight(), 0, 0, 0, *_surface);
	delete[] data;
}

CMPFile::CMPFile(const CMPFile &source, const byte colors[256]) :
	_maxWidth(source._maxWidth), _maxHeight(source._maxHeight), _surface(nullptr), _coordinates(nullptr) {
	if (source._coordinates)
		_coordinates = new RXYFile(*source._coordinates);
	if (source._surface) {
		assert(source._surface->getBPP() == 1);
		_surface = new Surface(source._surface->getWidth(), source._surface->getHeight(), 1);
		const uint32 pixels = (uint32)_surface->getWidth() * _surface->getHeight();
		const byte *from = source._surface->getData();
		byte *to = _surface->getData();
		for (uint32 i = 0; i < pixels; ++i)
			to[i] = colors[from[i]];
	}
}

CMPFile *CMPFile::cloneRecolored(const byte colors[256]) const {
	return new CMPFile(*this, colors);
}

CMPFile::~CMPFile() {
	delete _surface;
	delete _coordinates;
}

bool CMPFile::empty() const {
	return (_surface == nullptr) || (_coordinates == nullptr);
}

bool CMPFile::getCoordinates(uint16 sprite, uint16 &left, uint16 &top, uint16 &right, uint16 &bottom) const {
	if (empty() || (sprite >= _coordinates->size()))
		return false;

	left   = (*_coordinates)[sprite].left;
	top    = (*_coordinates)[sprite].top;
	right  = (*_coordinates)[sprite].right;
	bottom = (*_coordinates)[sprite].bottom;

	return left != 0xFFFF;
}

uint16 CMPFile::getWidth(uint16 sprite) const {
	if (empty() || (sprite >= _coordinates->size()))
		return 0;

	return (*_coordinates)[sprite].right  - (*_coordinates)[sprite].left + 1;
}

uint16 CMPFile::getHeight(uint16 sprite) const {
	if (empty() || (sprite >= _coordinates->size()))
		return 0;

	return (*_coordinates)[sprite].bottom - (*_coordinates)[sprite].top  + 1;
}

void CMPFile::getMaxSize(uint16 &width, uint16 &height) const {
	width  = _maxWidth;
	height = _maxHeight;
}

void CMPFile::draw(Surface &dest, uint16 sprite, uint16 x, uint16 y, int32 transp) const {
	if (empty())
		return;

	if (sprite >= _coordinates->size())
		return;

	const RXYFile::Coordinates &coords = (*_coordinates)[sprite];

	draw(dest, coords.left, coords.top, coords.right, coords.bottom, x, y, transp);
}

void CMPFile::draw(Surface &dest, uint16 left, uint16 top, uint16 right, uint16 bottom,
				   uint16 x, uint16 y, int32 transp) const {

	if (!_surface)
		return;

	if (left == 0xFFFF)
		return;

	dest.blit(*_surface, left, top, right, bottom, x, y, transp);
}

} // End of namespace Gob
