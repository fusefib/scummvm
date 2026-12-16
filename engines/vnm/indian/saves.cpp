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
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/system.h"

namespace VNM {

namespace Indian {

static const uint kSlotSize = 0x5000;
static const uint kSlotCount = 9;
static const uint32 kSaveMagic = MKTAG('V', 'N', 'M', 'I');
static const uint16 kSaveVersion = 1;
static const uint32 kSaveHeaderSize = 10;
static const uint32 kRecordHeaderSize = 38;
static const uint32 kMinPayloadSize = 10;

static Common::String saveFilename(uint16 slot) {
	return Common::String::format("%s.%03u", ConfMan.getActiveDomainName().c_str(), unsigned(slot));
}

static Common::SeekableReadStream *openSlotFile(Common::SaveFileManager &saves, const Common::String &filename,
		uint16 slot, uint32 signature) {
	Common::ScopedPtr<Common::InSaveFile> file(saves.openForLoading(filename));
	if (!file || file->size() < kSaveHeaderSize + kRecordHeaderSize + kMinPayloadSize ||
			file->size() > kSaveHeaderSize + kSlotSize ||
			file->readUint32BE() != kSaveMagic || file->readUint16BE() != kSaveVersion ||
			file->readUint32BE() != signature)
		return nullptr;

	const uint32 size = file->size() - file->pos();
	byte *data = (byte *)malloc(size);
	if (!data)
		return nullptr;
	Common::ScopedPtr<Common::SeekableReadStream> record(new Common::MemoryReadStream(data, size, DisposeAfterUse::YES));
	byte extra;
	// Read through the compression trailer before preferring this file to its backup.
	if (file->read(data, size) != size || file->read(&extra, 1) || file->err() || record->readUint16BE() != slot)
		return nullptr;
	if (READ_BE_UINT32(data + kRecordHeaderSize - 4) != size - kRecordHeaderSize)
		return nullptr;
	return record.release();
}

static Common::SeekableReadStream *openSlot(uint32 slot, uint32 programSignature, Common::String &name) {
	name.clear();
	if (slot >= kSlotCount)
		return nullptr;
	Common::SaveFileManager &saves = *g_system->getSavefileManager();
	const Common::String filename = saveFilename(slot);
	Common::ScopedPtr<Common::SeekableReadStream> in(openSlotFile(saves, filename, slot, programSignature));
	if (!in)
		in.reset(openSlotFile(saves, filename + ".bak", slot, programSignature));
	if (!in)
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

static bool writeSlotFile(Common::SaveFileManager &saves, const Common::String &filename, uint32 signature,
		Common::SeekableReadStream &record) {
	Common::ScopedPtr<Common::OutSaveFile> out(saves.openForSaving(filename));
	if (!out)
		return false;
	out->writeUint32BE(kSaveMagic);
	out->writeUint16BE(kSaveVersion);
	out->writeUint32BE(signature);
	record.seek(0);
	const uint32 size = record.size();
	const bool copied = out->writeStream(&record, size) == size && !record.err();
	out->finalize();
	const bool written = copied && !out->err();
	out.reset();
	if (!written)
		saves.removeSavefile(filename);
	return written;
}

static bool storeSlot(uint16 slot, uint32 signature, const byte *data, uint32 size) {
	Common::SaveFileManager &saves = *g_system->getSavefileManager();
	const Common::String filename = saveFilename(slot);
	const Common::String backup = filename + ".bak";
	Common::ScopedPtr<Common::SeekableReadStream> previous(openSlotFile(saves, filename, slot, signature));
	if (previous && !writeSlotFile(saves, backup, signature, *previous))
		return false;
	Common::MemoryReadStream record(data, size);
	const bool written = writeSlotFile(saves, filename, signature, record);
	if (written && saves.exists(backup))
		saves.removeSavefile(backup);
	return written;
}

void clearSaveSlot(uint16 slot, uint32 signature) {
	Common::String name;
	if (!readSaveSlot(slot, signature, name))
		return;
	Common::SaveFileManager &saves = *g_system->getSavefileManager();
	const Common::String filename = saveFilename(slot);
	const Common::String backup = filename + ".bak";
	if (!saves.exists(backup) || saves.removeSavefile(backup))
		saves.removeSavefile(filename);
}

} // End of namespace Indian

uint32 Script::writeIndianSlot(uint32 slot) {
	if (slot >= Indian::kSlotCount ||
			_program.variableCount() > (Indian::kSlotSize - Indian::kRecordHeaderSize - Indian::kMinPayloadSize) / 4)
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
	const uint64 payload = Indian::kMinPayloadSize + uint64(keys.size()) * 4 + uint64(timers.size()) * 10 + variableBytes;
	if (payload > Indian::kSlotSize - Indian::kRecordHeaderSize)
		return 0;

	Common::Array<byte> bytes;
	bytes.resize(Indian::kRecordHeaderSize + uint32(payload));
	Common::MemoryWriteStream record(bytes.data(), bytes.size());
	record.writeUint16BE(slot);
	char label[20] = {};
	Common::strlcpy(label, _saveSlotName.c_str(), sizeof(label));
	record.write(label, sizeof(label));
	record.writeUint32BE(_saveTag);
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
	if (payload < Indian::kMinPayloadSize || payload > Indian::kSlotSize - Indian::kRecordHeaderSize ||
			in->size() - in->pos() < payload)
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
	_leftDown = false;
	_eventLockDepth = _delayUntil = 0;
	_saveTag = tag;
	_saveSlotName = name;
	return enterView(address, 0x01000001, view);
}

} // End of namespace VNM
