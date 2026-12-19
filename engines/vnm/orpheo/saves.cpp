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
#include "vnm/clock.h"
#include "vnm/graphics.h"
#include "vnm/saves.h"
#include "vnm/orpheo/sound.h"
#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/memstream.h"
#include "common/savefile.h"
#include "common/serializer.h"
#include "common/substream.h"
#include "engines/engine.h"
#include "graphics/thumbnail.h"

namespace VNM {

const SaveFormat kOrpheoSaveFormat = {MKTAG('V', 'N', 'M', 'O'), 1, 10, true};

namespace {

static const uint kMaxSaveSize = 4 * 1024 * 1024;
static const uint16 kEndOfPackets = 0xffff;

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
	if (!syncCount(s, in, packet.hotspots, 34))
		return false;
	for (uint i = 0; i < packet.hotspots.size(); ++i) {
		Hotspot &hot = packet.hotspots[i];
		s.syncAsUint16BE(hot.priority);
		s.syncAsUint32BE(hot.address);
		s.syncAsUint16BE(hot.cursor);
		s.syncAsUint32BE(hot.enter);
		s.syncAsUint32BE(hot.leave);
		s.syncAsUint32BE(hot.drag);
		s.syncAsUint32BE(hot.down);
		s.syncAsUint32BE(hot.up);
		s.syncAsUint32BE(hot.alternate);
		if (in) {
			if (!_program.contains(hot.address, 2))
				return false;
			const uint32 handlers[] = {hot.enter, hot.leave, hot.drag, hot.down, hot.up, hot.alternate};
			for (uint j = 0; j < ARRAYSIZE(handlers); ++j) {
				if (handlers[j] && !_program.contains(handlers[j], 2))
					return false;
			}
			hot.owner = 0;
			hot.inside = false;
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
	if (!syncCount(s, in, packet.timers, 9))
		return false;
	for (uint i = 0; i < packet.timers.size(); ++i) {
		Event &timer = packet.timers[i];
		s.syncAsByte(timer.priority);
		s.syncAsUint32BE(timer.handler);
		s.syncAsUint32BE(timer.time);
		if (in) {
			if (!_program.contains(timer.handler, 2))
				return false;
			timer.owner = 0;
			timer.kind = 1;
		}
	}

	if (in) {
		if (in->size() - in->pos() < 4 * _program.variableCount())
			return false;
		packet.variables.resize(_program.variableCount());
	} else if (packet.variables.size() != _program.variableCount()) {
		return false;
	}
	for (uint i = 0; i < packet.variables.size(); ++i)
		s.syncAsUint32BE(packet.variables[i]);

	// The first checkpoint can precede the first music cue. In that case
	// the packet ends after the variables and restore keeps the live score.
	if (in) {
		if (in->err() || in->eos())
			return false;
		if (in->pos() == in->size())
			return true;
		Common::ScopedPtr<Orpheo::SoundState> sound(new Orpheo::SoundState);
		const uint count = in->readUint16BE();
		if (in->size() - in->pos() < count * 3 + 4)
			return false;
		for (uint i = 0; i < count; ++i) {
			const uint16 cue = in->readUint16BE();
			const byte enabled = in->readByte();
			if (enabled > 1 || sound->enabled.contains(cue))
				return false;
			sound->enabled[cue] = enabled != 0;
		}
		const uint32 size = in->size() - in->pos();
		sound->recovery.resize(size);
		if (in->read(sound->recovery.data(), size) != size || in->err() ||
				!sound->validRecovery(_orpheoEdition == kOrpheoMac))
			return false;
		packet.sound.reset(sound.release());
	} else if (packet.sound) {
		const Orpheo::SoundState &sound = *packet.sound;
		if (sound.enabled.size() > 0xffff)
			return false;
		out->writeUint16BE(sound.enabled.size());
		for (Common::HashMap<uint16, bool>::const_iterator it = sound.enabled.begin(); it != sound.enabled.end(); ++it) {
			out->writeUint16BE(it->_key);
			out->writeByte(it->_value);
		}
		out->write(sound.recovery.data(), sound.recovery.size());
	}
	return !s.err();
}

bool Script::writeOrpheoSlot(uint16 slot, const Common::String &name, OrpheoPacket *current) {
	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
	if (!writeSlotHeader(out, kOrpheoSaveFormat, slot, _program.saveSignature(), name, _orpheoEdition) ||
			!_scene.writeSaveThumbnail(out))
		return false;
	// Keep the checkpoint order stable, including earlier retries.
	Common::Array<uint16> ids;
	for (Common::HashMap<uint16, OrpheoPacket>::const_iterator it = _orpheoPackets.begin(); it != _orpheoPackets.end(); ++it)
		ids.push_back(it->_key);
	if (current && !_orpheoPackets.contains(0))
		ids.push_back(0);
	Common::sort(ids.begin(), ids.end());
	for (uint i = 0; i < ids.size(); ++i) {
		out.writeUint16BE(ids[i]);
		const uint32 lengthPos = out.pos();
		out.writeUint32BE(0);
		OrpheoPacket &entry = !ids[i] && current ? *current : _orpheoPackets[ids[i]];
		if (!syncOrpheoPacket(nullptr, &out, entry))
			return false;
		WRITE_BE_UINT32(out.getData() + lengthPos, out.pos() - lengthPos - 4);
	}
	out.writeUint16BE(kEndOfPackets);
	const Common::String filename = slotFilename(ConfMan.getActiveDomainName(), slot, !slot);
	return !out.err() && out.size() <= kMaxSaveSize && writeSlotFile(filename, out.getData(), out.size());
}

bool Script::readOrpheoSlot(uint16 slot, uint16 operation, bool fromGMM) {
	const bool query = operation == kOpQuerySaveSlot;
	if (query)
		_saveSlotName.clear();
	const Common::String filename = slotFilename(ConfMan.getActiveDomainName(), slot, !slot);

	Common::String name;
	Common::ScopedPtr<Common::InSaveFile> in(openGameSlot(filename, kOrpheoSaveFormat, slot,
			_program.saveSignature(), name, _orpheoEdition));
	if (!in || in->size() > kMaxSaveSize)
		return false;
	if (query) {
		_saveSlotName = name;
		return true;
	}
	if (operation == 0xb1) { // Delete a named save.
		in.reset();
		return deleteSlotFile(filename);
	}

	// Read the complete set of retries before changing the current game.
	Common::HashMap<uint16, OrpheoPacket> packets;
	if (!Graphics::skipThumbnail(*in) || !readOrpheoPackets(*in, packets)) {
		if (!fromGMM)
			showLoadError();
		return false;
	}
	if (fromGMM && slot && g_engine)
		g_engine->saveAutosaveIfEnabled();
	_orpheoPackets = packets;
	_saveSlotName = name;
	return true;
}

bool Script::readOrpheoPackets(Common::SeekableReadStream &in, Common::HashMap<uint16, OrpheoPacket> &packets) {
	while (in.size() - in.pos() >= 2) {
		const uint16 id = in.readUint16BE();
		if (id == kEndOfPackets) {
			byte extra;
			return in.pos() == in.size() && !in.read(&extra, 1) && !in.err() && packets.contains(0);
		}
		const uint32 size = in.readUint32BE();
		if (!size || size > in.size() - in.pos() || packets.contains(id))
			return false;
		const uint32 start = in.pos();
		Common::SeekableSubReadStream data(&in, start, start + size);
		if (!syncOrpheoPacket(&data, nullptr, packets[id]) || data.pos() != size)
			return false;
	}
	return false;
}

bool Script::atOrpheoChoice() const {
	// These paired waits follow the last reveal in the theatre, orchestra
	// and passage. The campfire installs two hotspots too, but times out
	// into its next view before ever reaching its wait instruction.
	return _pc == orpheoSite(0x1026a, 0x10910, 0x11054) ||
			_pc == orpheoSite(0x107e0, 0x10ec0, 0x11604) ||
			_pc == orpheoSite(0x355a2, 0x35d70, 0x364da) ||
			_pc == orpheoSite(0x3580c, 0x35fda, 0x36744) ||
			_pc == orpheoSite(0x5f716, 0x5ffaa, 0x60714) ||
			_pc == orpheoSite(0x5fc1c, 0x604b0, 0x60c1a);
}

bool Script::hasOrpheoDisc() const {
	uint32 disabled;
	return _program.getVariable(_orpheoEdition == kOrpheoDOS10 ? 259 : 270, disabled) && !disabled &&
			findHotspot(orpheoSite(0xa98, 0xbbe, 0xe0a)) >= 0;
}

bool Script::atOrpheoStaircase() const {
	// All twelve stairs poll the same deadline in an empty while loop.
	// The disc can save here and the room entry resumes the saved deadline.
	const uint32 loop = orpheoSite(0x20bf6, 0x21338, 0x21aa2);
	if (_pc != loop && _pc != loop + 0x20)
		return false;
	uint32 deadline;
	return _program.getVariable(_orpheoEdition == kOrpheoDOS10 ? 206 : 217, deadline) && deadline > _clock.eventMillis() &&
			_orpheoSavedHotspots.empty() && hasOrpheoDisc();
}

bool Script::canSaveOrpheo(bool autosave) const {
	if (!_orpheoSavedHotspots.empty() || (!atOrpheoChoice() && !hasOrpheoDisc()))
		return false;
	for (uint i = 0; i < _events.size(); ++i) {
		const Event &event = _events[i];
		// Packets carry global timers. The picture-cue callback just marks
		// the narration ready. Other deadlines can take the decision away.
		if (event.kind != 1 || event.owner || (autosave && event.handler != orpheoSite(0xa3e4, 0xaa0a, 0xb14e)))
			return false;
	}
	return true;
}

bool Script::saveOrpheoDecision(uint16 slot, const Common::String &name) {
	OrpheoPacket current;
	captureOrpheoPacket(current);
	const bool dos10 = _orpheoEdition == kOrpheoDOS10;
	Common::Array<uint32> &v = current.variables;
	// The Save panel chooses a gallery chapter just before recording packet 0.
	// DOS 1.1 shares the Mac story flags but lacks its seven menu variables.
	const uint gallery = orpheoSite(566, 585, 592);
	if (v.size() <= gallery + 2)
		return false;
	const uint shift = dos10 ? 0 : 11;
	if (v[356 + shift] && v[350 + shift] && v[366 + shift] && v[359 + shift] && v[352 + shift]) {
		current.tag = 1;
	} else if (v[gallery] == v[gallery + 1]) {
		current.tag = 2;
	} else {
		// Only DOS 1.0 nests the tag-zero overrides inside the tag-3 test.
		current.tag = v[267 + shift] ? 3 : 4;
		if ((!dos10 || current.tag == 3) && (!v[14] || (v[354 + shift] && v[gallery] == v[gallery + 2])))
			current.tag = 0;
	}
	// The native Next arrow redraws a completed page with its pictures lit.
	// Set its skip flag only in the packet so loading bypasses narration.
	if (atOrpheoChoice())
		v[381 + shift] = 1;
	if (_orpheoEdition == kOrpheoMac)
		v[417] = 1; // The Mac panel sets this menu flag only in the saved copy.
	return writeOrpheoSlot(slot, name, &current);
}

} // End of namespace VNM
