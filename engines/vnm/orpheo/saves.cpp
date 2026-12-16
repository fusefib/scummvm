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
#include "vnm/orpheo/resource.h"
#include "vnm/orpheo/sound.h"
#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/macresman.h"
#include "common/memstream.h"
#include "common/savefile.h"
#include "common/serializer.h"
#include "common/substream.h"
#include "common/system.h"

namespace VNM {

namespace {

struct GameSlot {
	uint16 id;
	uint32 begin, end;
	bool operator<(const GameSlot &other) const { return id < other.id; }
};

// AFRAID.SVG is a list of named games. Each entry contains the complete
// working checkpoint file, including the earlier retries on a losing panel.
static bool readDirectory(Common::SeekableReadStream &in, uint32 signature, Common::Array<GameSlot> &slots) {
	if (in.size() < 12 || in.size() > UINT32_MAX || !in.seek(0) ||
			in.readUint16BE() != 0x0dd0 || in.readUint32BE() != signature)
		return false;
	in.skip(4);
	slots.clear();
	while (in.size() - in.pos() >= 2) {
		GameSlot slot;
		slot.begin = in.pos();
		slot.id = in.readUint16BE();
		if (slot.id == 0xffff)
			return !in.err();
		if (in.size() - in.pos() < 26)
			return false;
		in.skip(24); // Reserved word pair and twenty-byte name.
		for (;;) {
			if (in.size() - in.pos() < 2)
				return false;
			if (in.readUint16BE() == 0xffff)
				break;
			if (in.size() - in.pos() < 4)
				return false;
			const uint32 size = in.readUint32BE();
			if (size > in.size() - in.pos() || !in.seek(in.pos() + size))
				return false;
		}
		slot.end = in.pos();
		slots.push_back(slot);
	}
	return false;
}

static bool writePacked(Common::WriteStream &out, const byte *data, uint32 size, bool sound) {
	Common::MemoryWriteStreamDynamic packed(DisposeAfterUse::YES);
	if (size)
		Orpheo::packSaveBlock(packed, data, size);
	out.writeUint32BE(packed.size());
	if (sound)
		out.writeUint32BE(size);
	if (packed.size())
		out.write(packed.getData(), packed.size());
	return !out.err();
}

template<class T>
static bool syncCount(Common::Serializer &s, Common::SeekableReadStream *in, Common::Array<T> &items, uint size) {
	if (!in && items.size() > 0xffff)
		return false;
	uint16 count = items.size();
	s.syncAsUint16BE(count);
	if (in) {
		if (in->err() || in->eos() || in->size() - in->pos() < count * size)
			return false;
		items.resize(count);
	}
	return true;
}

} // End of anonymous namespace

bool Script::syncOrpheoPacket(Common::SeekableReadStream *in, Common::WriteStream *out, OrpheoPacket &packet) {
	Common::Serializer s(in, out);
	s.syncAsUint32BE(packet.tag);
	s.syncAsUint32BE(packet.view);
	s.syncAsUint32BE(packet.clock);
	if (in) {
		View view = {};
		if (readView(packet.view, view) != kRunning || !view.entry)
			return false;
	}
	if (!syncCount(s, in, packet.hotspots, 44))
		return false;
	for (uint i = 0; i < packet.hotspots.size(); ++i) {
		Hotspot &hot = packet.hotspots[i];
		s.syncAsUint16BE(hot.priority);
		s.syncAsUint32BE(hot.address);
		uint32 cursor = in ? 0 : hot.cursor;
		s.syncAsUint32BE(cursor);
		s.syncAsUint32BE(hot.enter);
		s.syncAsUint32BE(hot.leave);
		uint32 aux1 = 0, aux2 = 0;
		s.syncAsUint32BE(aux1);
		s.syncAsUint32BE(aux2);
		s.syncAsUint32BE(hot.drag);
		s.syncAsUint32BE(hot.down);
		s.syncAsUint32BE(hot.up);
		s.syncAsUint32BE(hot.alternate);
		if (in) {
			if (cursor > 0xffff || aux1 || aux2 || !_program.contains(hot.address, 2))
				return false;
			const uint32 handlers[] = {hot.enter, hot.leave, hot.drag, hot.down, hot.up, hot.alternate};
			for (uint j = 0; j < ARRAYSIZE(handlers); ++j) {
				if (handlers[j] && !_program.contains(handlers[j], 2))
					return false;
			}
			hot.owner = 0;
			hot.inside = false;
			hot.cursor = cursor;
		}
		if (!syncCount(s, in, hot.rects, 8))
			return false;
		for (uint j = 0; j < hot.rects.size(); ++j) {
			s.syncAsUint16BE(hot.rects[j].left);
			s.syncAsUint16BE(hot.rects[j].top);
			s.syncAsUint16BE(hot.rects[j].right);
			s.syncAsUint16BE(hot.rects[j].bottom);
		}
	}
	if (!syncCount(s, in, packet.keys, 4))
		return false;
	for (uint i = 0; i < packet.keys.size(); ++i) {
		KeyHandler &key = packet.keys[i];
		s.syncAsUint32BE(key.descriptor);
		if (in) {
			uint32 pc = key.descriptor;
			uint32 handler;
			if (!_program.contains(pc, 14) || !_program.readUint32(pc, handler) || !_program.contains(handler, 2))
				return false;
			key.owner = 0;
		}
	}
	if (!syncCount(s, in, packet.timers, 10))
		return false;
	for (uint i = 0; i < packet.timers.size(); ++i) {
		Event &timer = packet.timers[i];
		uint16 priority = in ? 0 : timer.priority;
		s.syncAsUint16BE(priority);
		s.syncAsUint32BE(timer.handler);
		s.syncAsUint32BE(timer.time);
		if (in) {
			if (priority > 255 || !_program.contains(timer.handler, 2))
				return false;
			timer.owner = 0;
			timer.kind = 1;
			timer.priority = priority;
		}
	}

	// The envelope is big endian on both discs. The variable block is
	// a compressed copy of the running x86 or 68K program's native words.
	const bool mac = _platform == Common::kPlatformMacintosh;
	Common::Array<byte> raw;
	raw.resize(_program.variableCount() * 4);
	if (in) {
		const uint32 bytes = in->readUint32BE();
		if (in->size() - in->pos() < int64(bytes) + 8 || !bytes)
			return false;
		const int64 end = in->pos() + bytes;
		Common::SeekableSubReadStream packed(in, in->pos(), end);
		if (!Orpheo::unpackBlock(packed, raw.data(), raw.size()) || !in->seek(end))
			return false;
		packet.variables.resize(_program.variableCount());
		for (uint i = 0; i < packet.variables.size(); ++i)
			packet.variables[i] = mac ? READ_BE_UINT32(&raw[i * 4]) : READ_LE_UINT32(&raw[i * 4]);
		const uint32 packedSize = in->readUint32BE();
		const uint32 size = in->readUint32BE();
		if (in->err() || in->eos() || in->size() - in->pos() != packedSize)
			return false;
		if (!size)
			return packedSize == 0;
		Common::SeekableSubReadStream bank(in, in->pos(), in->size());
		return _soundEvents && _soundEvents->readSavedBank(bank, size, packet.sound);
	}
	if (packet.variables.size() != _program.variableCount())
		return false;
	for (uint i = 0; i < packet.variables.size(); ++i) {
		if (mac)
			WRITE_BE_UINT32(&raw[i * 4], packet.variables[i]);
		else
			WRITE_LE_UINT32(&raw[i * 4], packet.variables[i]);
	}
	Common::MemoryWriteStreamDynamic bank(DisposeAfterUse::YES);
	return writePacked(*out, raw.data(), raw.size(), false) &&
			(!packet.sound || (_soundEvents && _soundEvents->writeSavedBank(bank, packet.sound))) &&
			writePacked(*out, bank.getData(), bank.size(), true);
}

bool Script::writeOrpheoGame(Common::WriteStream &out, uint16 slot) {
	out.writeUint16BE(slot);
	out.writeUint32BE(0);
	char label[20] = {};
	Common::strlcpy(label, _saveSlotName.c_str(), sizeof(label));
	out.write(label, sizeof(label));
	// Both native writers insert or replace at the first equal or higher
	// ID. Keep their ordering for the next save made by either player.
	Common::Array<uint16> ids;
	for (Common::HashMap<uint16, OrpheoPacket>::const_iterator it = _orpheoPackets.begin(); it != _orpheoPackets.end(); ++it)
		ids.push_back(it->_key);
	Common::sort(ids.begin(), ids.end());
	for (uint i = 0; i < ids.size(); ++i) {
		Common::MemoryWriteStreamDynamic packet(DisposeAfterUse::YES);
		if (!syncOrpheoPacket(nullptr, &packet, _orpheoPackets[ids[i]]))
			return false;
		out.writeUint16BE(ids[i]);
		out.writeUint32BE(packet.size());
		out.write(packet.getData(), packet.size());
	}
	out.writeUint16BE(0xffff);
	return !out.err();
}

bool Script::accessOrpheoSlot(uint16 slot) {
	const bool query = _opcode == kOpQuerySaveSlot;
	if (query)
		_saveSlotName.clear();
	if (!slot || slot > 10)
		return false;
	Common::SaveFileManager &saves = *g_system->getSavefileManager();
	Common::String filename = ConfMan.getActiveDomainName() + ".svg";
	if (filename.equalsIgnoreCase("AFRAID.SVG"))
		filename = ConfMan.getActiveDomainName() + ".orpheo.svg";
	Common::Array<GameSlot> directory;
	Common::ScopedPtr<Common::SeekableReadStream> in(saves.openForLoading(filename));
	const bool existing = in && readDirectory(*in, _program.saveSignature(), directory);
	if (!existing) {
		in.reset(saves.openForLoading(filename + ".bak"));
		if (!in)
			in.reset(Common::MacResManager::openFileOrDataFork("AFRAID.SVG"));
		if (in && !readDirectory(*in, _program.saveSignature(), directory))
			return false;
		if (!in && saves.exists(filename))
			return false;
	}
	const GameSlot *found = nullptr;
	for (uint i = 0; i < directory.size(); ++i) {
		if (directory[i].id == slot) {
			found = &directory[i];
			break;
		}
	}
	if (query || _opcode == kOpReadSaveSlot) {
		if (!found || !in->seek(found->begin + 6))
			return false;
		char name[21] = {};
		if (in->read(name, 20) != 20)
			return false;
		if (query) {
			_saveSlotName = name;
			return true;
		}
		// Parse every retry point before replacing the player's current game.
		Common::HashMap<uint16, OrpheoPacket> packets;
		while (in->pos() < found->end - 2) {
			const uint16 id = in->readUint16BE();
			const uint32 size = in->readUint32BE();
			const int64 end = in->pos() + size;
			Common::SeekableSubReadStream data(in.get(), in->pos(), end);
			if (packets.contains(id) || !syncOrpheoPacket(&data, nullptr, packets[id]) || !in->seek(end))
				return false;
		}
		_orpheoPackets = packets;
		_saveSlotName = name;
		return true;
	}

	if (_opcode == 0xb1 && !found)
		return false;
	const Common::String temp = filename + ".new";
	Common::ScopedPtr<Common::OutSaveFile> out(saves.openForSaving(temp, false));
	if (!out)
		return false;
	out->writeUint16BE(0x0dd0);
	out->writeUint32BE(_program.saveSignature());
	out->writeUint32BE(0);
	Common::sort(directory.begin(), directory.end());
	bool insert = _opcode == kOpWriteSaveSlot;
	for (uint i = 0; i < directory.size(); ++i) {
		const GameSlot &other = directory[i];
		if (insert && other.id >= slot) {
			if (!writeOrpheoGame(*out, slot))
				return false;
			insert = false;
		}
		if (other.id != slot && (!in->seek(other.begin) ||
				out->writeStream(in.get(), other.end - other.begin) != other.end - other.begin))
			return false;
	}
	in.reset();
	if (insert && !writeOrpheoGame(*out, slot))
		return false;
	out->writeUint16BE(0xffff); // End of named games.
	out->finalize();
	if (out->err())
		return false;
	out.reset();
	const Common::String backup = filename + ".bak";
	if (existing && !saves.copySavefile(filename, backup, false))
		return false;
	if (!saves.renameSavefile(temp, filename, false))
		return false;
	if (saves.exists(backup))
		saves.removeSavefile(backup);
	return true;
}

} // End of namespace VNM
