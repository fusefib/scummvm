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

#include "vnm/script.h"
#include "common/config-manager.h"
#include "common/file.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/util.h"

namespace VNM {

static bool readDimensions(Common::SeekableReadStream &in, uint32 &width, uint32 &height) {
	if (in.size() < 8)
		return false;
	width = in.readUint32BE();
	height = in.readUint32BE();
	return !in.err() && uint64(width) * height <= uint64(in.size() - 8) / 4;
}

// The beadwork activity saves its designs as BYD files. The six CAP
// patterns on the disc use the same two dimensions and big-endian cells.
static bool saveDesign(const Common::String &filename, uint32 width, uint32 height, const Common::Array<uint32> &cells) {
	Common::SaveFileManager &saves = *g_system->getSavefileManager();
	const Common::String backup = filename + ".bak";
	if (saves.exists(filename)) {
		Common::ScopedPtr<Common::InSaveFile> previous(saves.openForLoading(filename));
		if (!previous)
			return false;
		uint32 oldWidth, oldHeight;
		const bool complete = readDimensions(*previous, oldWidth, oldHeight);
		previous.reset();
		// An interrupted write can leave a short primary and an intact backup.
		if (complete && !saves.copySavefile(filename, backup, false))
			return false;
	}
	Common::ScopedPtr<Common::OutSaveFile> out(saves.openForSaving(filename, false));
	if (!out)
		return false;
	out->writeUint32BE(width);
	out->writeUint32BE(height);
	for (uint i = 0; i < cells.size(); ++i)
		out->writeUint32BE(cells[i]);
	out->finalize();
	const bool saved = !out->err();
	out.reset();
	if (!saved)
		saves.removeSavefile(filename);
	else if (saves.exists(backup))
		saves.removeSavefile(backup);
	return saved;
}

void Script::indianTableFile(bool save) {
	uint32 id;
	Item item;
	if (!readValue(id) || !readItem(item))
		return;
	_lastResult = 0;
	if (item.type != 9)
		return;
	Common::String name;
	if (!_program.readInlineString(_pc, item.value, name)) {
		fail(kInvalidData, "Invalid table filename");
		return;
	}
	if (name.size() <= 4 || !(name.hasSuffix(".byd") || (!save && name.hasSuffix(".cap"))))
		return;
	for (uint i = 0; i < name.size() - 4; ++i) {
		if (!Common::isAlnum(name[i]))
			return;
	}
	const Common::String filename = ConfMan.getActiveDomainName() + "-" + name;
	const int index = findTable(id);
	if (save) {
		if (index >= 0) {
			const Table &table = _tables[index];
			if (saveDesign(filename, table.width, table.height, table.cells))
				_lastResult = table.cells.size() + 2; // The writer counts the dimensions too.
		}
		return;
	}

	// A missing pattern leaves this table absent. The GNC then creates
	// its blank design. User artwork takes precedence over installed data.
	if (index >= 0)
		_tables.remove_at(index);
	Common::SaveFileManager &saves = *g_system->getSavefileManager();
	uint32 width, height;
	Common::ScopedPtr<Common::SeekableReadStream> in;
	for (uint i = 0; i < 2; ++i) {
		in.reset(saves.openForLoading(i ? filename + ".bak" : filename));
		if (in && readDimensions(*in, width, height))
			break;
		in.reset();
	}
	if (!in) {
		Common::ScopedPtr<Common::File> disc(new Common::File());
		if (!disc->open(Common::Path(name)) || !readDimensions(*disc, width, height))
			return;
		in.reset(disc.release());
	}
	if (!resizeTable(id, width, height))
		return;
	Table &table = _tables.back();
	for (uint i = 0; i < table.cells.size(); ++i)
		table.cells[i] = in->readUint32BE();
	if (in->err() || in->eos())
		_tables.pop_back();
	else
		_lastResult = table.cells.size();
}

} // End of namespace VNM
