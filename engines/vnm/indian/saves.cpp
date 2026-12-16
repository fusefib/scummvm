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

#include "vnm/indian/saves.h"
#include "vnm/clock.h"
#include "vnm/graphics.h"
#include "vnm/script.h"
#include "common/config-manager.h"
#include "common/file.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/system.h"

namespace VNM {

namespace Indian {

static const uint kSlotSize = 0x5000;
static const uint kSlotCount = 9;
static const uint16 kSaveMagic = 0x0dd0;

static bool matchesProgram(Common::SeekableReadStream &in, uint32 signature) {
	return in.size() >= 10 && in.seek(0) && in.readUint16BE() == kSaveMagic &&
			in.readUint32BE() == signature && !in.err();
}

// A valid target takes precedence over its previous contents and a loose
// Windows save. The latter can seed a target on a read-only installation.
static Common::SeekableReadStream *openContainer(Common::SaveFileManager &saves, const Common::String &filename,
		uint32 signature, bool &fromTarget) {
	Common::ScopedPtr<Common::SeekableReadStream> target(saves.openForLoading(filename));
	fromTarget = target && matchesProgram(*target, signature);
	if (fromTarget)
		return target.release();
	Common::ScopedPtr<Common::SeekableReadStream> previous(saves.openForLoading(filename + ".bak"));
	if (previous && matchesProgram(*previous, signature))
		return previous.release();
	Common::ScopedPtr<Common::File> installed(new Common::File());
	if (installed->open("INDIAN.svg"))
		return installed.release();
	return target.release();
}

static Common::SeekableReadStream *openSlot(uint32 slot, uint32 programSignature, Common::String &name) {
	const Common::String filename = ConfMan.getActiveDomainName() + ".svg";
	bool fromTarget;
	Common::ScopedPtr<Common::SeekableReadStream> in(openContainer(*g_system->getSavefileManager(),
			filename, programSignature, fromTarget));
	if (!in)
		return nullptr;

	name.clear();
	// The first block holds the save header. Blocks 1 through 9 hold slots
	// 0 through 8, each beginning with its own slot number and display name.
	if (slot >= kSlotCount || !matchesProgram(*in, programSignature))
		return nullptr;
	if (!in->seek((slot + 1) * kSlotSize) || in->readUint16BE() != slot)
		return nullptr;

	char label[21] = {};
	if (in->read(label, sizeof(label) - 1) != sizeof(label) - 1 || in->err())
		return nullptr;
	name = label;
	return in.release();
}

bool readSaveSlot(uint16 slot, uint32 programSignature, Common::String &name) {
	Common::ScopedPtr<Common::SeekableReadStream> in(openSlot(slot, programSignature, name));
	return in.get() != nullptr;
}

static bool copyFrom(Common::SeekableReadStream &in, Common::WriteStream &out, uint offset) {
	const int64 size = in.size() - offset;
	return size >= 0 && size <= 0xffffffffU && in.seek(offset) &&
			out.writeStream(&in) == uint32(size) && !in.err() && !out.err();
}

static bool writeContainer(Common::OutSaveFile &out, Common::SeekableReadStream *seed,
		uint32 signature, uint16 slot, const byte *data, uint32 size) {
	// Commit the magic word last. A partial write must not look like an
	// occupied slot just because its number and name made it to disk.
	out.writeUint16BE(0);
	if (seed) {
		if (!copyFrom(*seed, out, 2))
			return false;
	} else {
		out.writeUint32BE(signature);
		out.writeUint32BE(0);
		for (uint i = 0; i < kSlotCount; ++i) {
			if (!out.seek((i + 1) * kSlotSize, SEEK_SET))
				return false;
			out.writeUint16BE(0xffff);
		}
	}

	if (!out.seek((slot + 1) * kSlotSize, SEEK_SET) ||
			out.write(data, size) != size)
		return false;
	if (out.err() || !out.flush() || !out.seek(0, SEEK_SET))
		return false;
	out.writeUint16BE(kSaveMagic);
	out.finalize();
	return !out.err();
}

static bool storeSlot(uint16 slot, uint32 signature, const byte *data, uint32 size) {
	// A target named "indian" would overwrite the installed Windows file
	// if the user selected the game directory as the save directory.
	const Common::String filename = ConfMan.getActiveDomainName() + ".svg";
	const Common::Path savePath = ConfMan.getPath("savepath");
	if (filename.equalsIgnoreCase("INDIAN.svg") && !savePath.empty() &&
			savePath.normalize().equalsIgnoreCase(ConfMan.getPath("path").normalize()))
		return false;
	Common::SaveFileManager &saves = *g_system->getSavefileManager();
	const Common::String backup = filename + ".bak";
	bool fromTarget;
	Common::ScopedPtr<Common::SeekableReadStream> seed(openContainer(saves, filename, signature, fromTarget));
	if (fromTarget) {
		// SaveFileManager replaces a whole file. Keep the other occupied slots
		// readable while rebuilding a target which already contains them.
		Common::ScopedPtr<Common::OutSaveFile> previous(saves.openForSaving(backup, false));
		if (!previous)
			return false;
		const bool copied = copyFrom(*seed, *previous, 0);
		previous->finalize();
		const bool complete = copied && !previous->err();
		previous.reset();
		if (!complete) {
			saves.removeSavefile(backup);
			return false;
		}
		seed.reset(saves.openForLoading(backup));
		if (!seed)
			return false;
	} else if (seed && !matchesProgram(*seed, signature)) {
		seed.reset();
	}
	Common::ScopedPtr<Common::OutSaveFile> out(saves.openForSaving(filename, false));
	if (!out)
		return false;
	const bool written = writeContainer(*out, seed.get(), signature, slot, data, size);
	out.reset();
	seed.reset();
	if (!written)
		saves.removeSavefile(filename);
	else if (saves.exists(backup))
		saves.removeSavefile(backup);
	return written;
}

void clearSaveSlot(uint16 slot, uint32 signature) {
	Common::String name;
	if (readSaveSlot(slot, signature, name)) {
		// Windows clears only the slot number. The other slots, and even
		// the old payload behind this marker, stay intact.
		const byte empty[2] = {0, 0};
		storeSlot(slot, signature, empty, sizeof(empty));
	}
}

} // End of namespace Indian

uint32 Script::writeIndianSlot(uint32 slot) {
	if (slot >= Indian::kSlotCount || _program.variableCount() > (Indian::kSlotSize - 48) / 4)
		return 0;
	// INDIAN.GNC registers its hotspots locally. On load each view rebuilds
	// them, while global key handlers and timers survive the view change.
	for (uint i = 0; i < _hotspots.size(); ++i) {
		if (!_hotspots[i].owner)
			return 0;
	}
	Common::Array<uint32> keys;
	for (uint i = 0; i < _keys.size(); ++i) {
		if (!_keys[i].owner)
			keys.push_back(_keys[i].descriptor);
	}
	Common::Array<Event> timers;
	for (uint i = 0; i < _events.size(); ++i) {
		if (_events[i].kind == 1 && !_events[i].owner)
			timers.push_back(_events[i]);
	}
	const uint32 variableBytes = _program.variableCount() * 4;
	const uint64 payload = 10 + uint64(keys.size()) * 4 + uint64(timers.size()) * 10 + variableBytes;
	if (payload > Indian::kSlotSize - 38)
		return 0;

	Common::Array<byte> bytes;
	bytes.resize(38 + uint32(payload));
	Common::MemoryWriteStream record(bytes.data(), bytes.size());
	record.writeUint16BE(slot);
	char label[20] = {};
	Common::strlcpy(label, _saveSlotName.c_str(), sizeof(label));
	record.write(label, sizeof(label));
	record.writeUint32BE(_indianSaveTag);
	record.writeUint32BE(_viewPC);
	record.writeUint32BE(_clock.eventTime());
	record.writeUint32BE(uint32(payload));
	record.writeUint16BE(0); // Global hotspots
	record.writeUint16BE(keys.size());
	for (uint i = 0; i < keys.size(); ++i)
		record.writeUint32BE(keys[i]);
	record.writeUint16BE(timers.size());
	for (uint i = 0; i < timers.size(); ++i) {
		record.writeUint16BE(timers[i].priority);
		record.writeUint32BE(timers[i].handler);
		record.writeUint32BE(timers[i].time);
	}
	record.writeUint32BE(variableBytes);
	// Windows writes the live variable words directly from x86 memory.
	for (uint i = 0; i < _program.variableCount(); ++i) {
		uint32 value = 0;
		_program.getVariable(i, value);
		record.writeUint32LE(value);
	}
	// The native result counts the bytes following the slot number.
	if (record.err() || !Indian::storeSlot(slot, _program.saveSignature(), bytes.data(), bytes.size()))
		return 0;
	return bytes.size() - 2;
}

bool Script::loadIndianSlot(uint32 slot) {
	Common::String name;
	Common::ScopedPtr<Common::SeekableReadStream> in(Indian::openSlot(slot, _program.saveSignature(), name));
	if (!in || in->size() - in->pos() < 16)
		return false;
	const uint32 tag = in->readUint32BE();
	const uint32 address = in->readUint32BE();
	in->readUint32BE(); // The Windows loader also discards the saved clock.
	const uint32 payload = in->readUint32BE();
	if (payload < 10 || payload > Indian::kSlotSize - 38 || in->size() - in->pos() < payload)
		return false;
	const int64 end = in->pos() + payload;
	View view = {};
	if (readView(address, view) != kRunning || !view.entry)
		return false;
	if (in->readUint16BE() != 0) // Global hotspots
		return false;

	const uint16 keyCount = in->readUint16BE();
	if (end - in->pos() < keyCount * 4 + 6)
		return false;
	Common::Array<KeyHandler> keys;
	for (uint i = 0; i < keyCount; ++i) {
		KeyHandler key;
		key.descriptor = in->readUint32BE();
		key.owner = 0;
		uint32 pc = key.descriptor;
		uint32 handler;
		if (!_program.contains(pc, 14) || !_program.readUint32(pc, handler) || !_program.contains(handler, 2))
			return false;
		keys.push_back(key);
	}
	const uint16 timerCount = in->readUint16BE();
	if (end - in->pos() < timerCount * 10 + 4)
		return false;
	Common::Array<Event> timers;
	for (uint i = 0; i < timerCount; ++i) {
		Event timer;
		timer.kind = 1;
		timer.owner = 0;
		const uint16 priority = in->readUint16BE();
		timer.handler = in->readUint32BE();
		timer.time = in->readUint32BE();
		if (priority > 255 || !_program.contains(timer.handler, 2))
			return false;
		timer.priority = byte(priority);
		timers.push_back(timer);
	}
	const uint32 size = in->readUint32BE();
	if (size != uint64(_program.variableCount()) * 4 || end - in->pos() != size)
		return false;
	Common::Array<byte> variables;
	variables.resize(size);
	if (in->read(variables.data(), size) != size || in->err())
		return false;

	// The original drops the open panel and enters the stored room with a
	// load parameter. Validate the whole slot before replacing the live room.
	_closeStarted = _clock.ticks();
	if (!clearView())
		return false;
	_clock.exclude(0);
	if (!_scene.drawIndianRegion(0, 0, 640, 480, 10, 1))
		return false;
	for (uint i = 0; i < _program.variableCount(); ++i)
		_program.setVariable(i, READ_LE_UINT32(variables.data() + i * 4));
	_keys.swap(keys);
	_events.swap(timers);
	_hotspots.clear();
	_mouseEvents.clear();
	_returns.clear();
	_queuedInputCount = _removedInputCount = 0;
	_selectedHotspot = _capturedHotspot = 0;
	_leftDown = _closingView = false;
	_eventLockDepth = _delayUntil = 0;
	_indianSaveTag = tag;
	_saveSlotName = name;
	return enterView(address, 0x01000001, view);
}

} // End of namespace VNM
