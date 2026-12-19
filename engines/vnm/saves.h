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

#ifndef VNM_SAVES_H
#define VNM_SAVES_H

#include "common/savefile.h"
#include "vnm/game.h"

namespace VNM {

const int kLastNamedSlot = 99;

struct SaveFormat {
	uint32 tag;
	uint16 version;
	uint16 lastPanelSlot;
	bool hasEdition;
};

const SaveFormat &clubDeadSaveFormat(bool mac);
extern const SaveFormat kIndianSaveFormat;
extern const SaveFormat kOrpheoSaveFormat;

Common::String slotFilename(const Common::String &target, uint16 slot, bool autosave = false);
Common::InSaveFile *openGameSlot(const Common::String &filename, const SaveFormat &format, uint16 slot,
		uint32 signature, Common::String &name, OrpheoEdition edition = kOrpheoDOS10);
bool writeSlotHeader(Common::WriteStream &out, const SaveFormat &format, uint16 slot,
		uint32 signature, const Common::String &name, OrpheoEdition edition = kOrpheoDOS10);
bool writeSlotFile(const Common::String &filename, const byte *data, uint32 size, bool compress = true);
bool deleteSlotFile(const Common::String &filename);
void showSaveError();
void showLoadError();

} // End of namespace VNM

#endif // VNM_SAVES_H
