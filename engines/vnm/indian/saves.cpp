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
#include "vnm/saves.h"
#include "vnm/script.h"
#include "vnm/sound.h"
#include "common/config-manager.h"
#include "common/memstream.h"
#include "common/serializer.h"
#include "engines/engine.h"
#include "graphics/thumbnail.h"

namespace VNM {

const SaveFormat kIndianSaveFormat = {MKTAG('V', 'N', 'M', 'I'), 1, 8, false};

namespace Indian {

static Common::InSaveFile *openSlot(uint32 slot, uint32 signature, Common::String &name, bool autosave = false) {
	name.clear();
	if (slot > kLastNamedSlot)
		return nullptr;
	return openGameSlot(slotFilename(ConfMan.getActiveDomainName(), slot, autosave),
			kIndianSaveFormat, Common::kPlatformWindows, slot, signature, name);
}

bool readSaveSlot(uint16 slot, uint32 signature, Common::String &name) {
	if (slot > kIndianSaveFormat.lastPanelSlot)
		return false;
	Common::ScopedPtr<Common::InSaveFile> in(openSlot(slot, signature, name));
	return in.get() != nullptr;
}

void clearSaveSlot(uint16 slot, uint32 signature) {
	Common::String name;
	if (readSaveSlot(slot, signature, name))
		g_system->getSavefileManager()->removeSavefile(slotFilename(ConfMan.getActiveDomainName(), slot));
}

} // End of namespace Indian

bool Script::canSaveIndian(bool autosave) const {
	// The CD panel and the cupboard share a wait. Its modal background
	// intercepts the room hotspots until the player closes the panel.
	if (_viewPC != 0x5e26 || findHotspot(0x3b04) >= 0)
		return false;
	for (uint i = 0; i < _events.size(); ++i) {
		const Event &e = _events[i];
		if (e.kind != 1 || (autosave && e.handler != 0xcdfc))
			return false;
	}
	return true;
}

template<class T>
static bool syncCount(Common::Serializer &s, Common::Array<T> &array, uint limit) {
	uint32 count = array.size();
	s.syncAsUint32BE(count);
	if (count > limit || s.err())
		return false;
	if (s.isLoading())
		array.resize(count);
	return true;
}

bool Script::syncIndianSlot(Common::SeekableReadStream *in, Common::WriteStream *out, IndianSlot &slot) {
	Common::Serializer s(in, out);
	s.syncAsUint32BE(slot.view);
	s.syncAsUint32BE(slot.tag);
	s.syncAsUint32BE(slot.clock);
	s.syncAsUint16BE(slot.seed);
	if (in)
		slot.variables.resize(_program.variableCount());
	for (uint i = 0; i < slot.variables.size(); ++i)
		s.syncAsUint32BE(slot.variables[i]);
	if (!syncCount(s, slot.keys, 65535))
		return false;
	for (uint i = 0; i < slot.keys.size(); ++i) {
		KeyHandler &key = slot.keys[i];
		s.syncAsUint32BE(key.descriptor);
		s.syncAsUint32BE(key.owner);
		uint32 pc = key.descriptor;
		uint32 handler;
		if (in && (!_program.contains(pc, 14) || !_program.readUint32(pc, handler) || !_program.contains(handler, 2)))
			return false;
	}
	if (!syncCount(s, slot.timers, 65535))
		return false;
	for (uint i = 0; i < slot.timers.size(); ++i) {
		Event &timer = slot.timers[i];
		s.syncAsByte(timer.priority);
		s.syncAsUint32BE(timer.handler);
		s.syncAsUint32BE(timer.owner);
		s.syncAsUint32BE(timer.time);
		timer.kind = 1;
		if (in && !_program.contains(timer.handler, 2))
			return false;
	}
	return !s.err() && (!in || (!in->eos() && in->pos() == in->size()));
}

uint32 Script::writeIndianSlot(uint32 number, const Common::String &name, bool autosave) {
	if (number > kLastNamedSlot)
		return 0;
	IndianSlot slot = {};
	slot.view = _viewPC;
	slot.tag = _saveTag;
	slot.clock = _clock.eventTime();
	slot.seed = _indianRandomSeed;
	slot.variables.resize(_program.variableCount());
	for (uint i = 0; i < slot.variables.size(); ++i)
		_program.getVariable(i, slot.variables[i]);
	for (uint i = 0; i < _keys.size(); ++i) {
		if (!_keys[i].owner)
			slot.keys.push_back(_keys[i]);
	}
	for (uint i = 0; i < _events.size(); ++i) {
		if (_events[i].kind == 1 && !_events[i].owner)
			slot.timers.push_back(_events[i]);
	}
	Common::MemoryWriteStreamDynamic data(DisposeAfterUse::YES);
	if (!writeSlotHeader(data, kIndianSaveFormat, _platform, number, _program.saveSignature(), name) ||
			((number || autosave) && !_scene.writeSaveThumbnail(data)))
		return 0;
	const Common::String path = slotFilename(ConfMan.getActiveDomainName(), number, autosave);
	return syncIndianSlot(nullptr, &data, slot) && writeSlotFile(path, data.getData(), data.size()) ? data.size() : 0;
}

bool Script::loadIndianSlot(uint32 number, bool loadAutosave, Engine *autosaver) {
	const uint32 started = _clock.ticks();
	Common::String name;
	Common::ScopedPtr<Common::InSaveFile> in(Indian::openSlot(number, _program.saveSignature(), name, loadAutosave));
	IndianSlot slot = {};
	View view = {};
	byte extra;
	if (!in || ((number || loadAutosave) && !Graphics::skipThumbnail(*in)) ||
			!syncIndianSlot(in.get(), nullptr, slot) || in->read(&extra, 1) || in->err() ||
			readView(slot.view, view) != kRunning || !view.entry) {
		_clock.exclude(started);
		return false;
	}
	if (autosaver)
		autosaver->saveAutosaveIfEnabled();
	_closeStarted = started;
	if (!clearView())
		return false;
	_sound.stop(2);
	_soundWaitOpcode = 0;
	for (uint i = 0; i < slot.variables.size(); ++i)
		_program.setVariable(i, slot.variables[i]);
	_indianRandomSeed = slot.seed;
	_tables.clear();
	_keys.swap(slot.keys);
	_events.swap(slot.timers);
	_hotspots.clear();
	_mouseEvents.clear();
	_transitionEvents.clear();
	_returns.clear();
	_queuedInputCount = _removedInputCount = 0;
	_selectedHotspot = _capturedHotspot = 0;
	_leftDown = false;
	_eventLockDepth = _delayUntil = 0;
	_saveTag = slot.tag;
	_saveSlotName = name;
	if (!_scene.drawIndianRegion(0, 0, 640, 480, 10, 0))
		return false;
	// Both menus resume at the saved tick after reading and repainting.
	_clock.setEventTime(slot.clock);
	return enterView(slot.view, 0x01000001, view);
}

} // End of namespace VNM
