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
#include "vnm/orpheo/sound.h"
#include "vnm/sound.h"

namespace VNM {

// AFRAID.GM0 holds the current game's checkpoints. Both players clear it
// at startup. The ending panels can return here without a named disk save.
void Script::captureOrpheoPacket(OrpheoPacket &packet) {
	const uint32 started = _clock.ticks();
	packet.view = _viewPC;
	packet.clock = _clock.eventTime();
	packet.tag = _saveTag;
	packet.variables.resize(_program.variableCount());
	for (uint i = 0; i < packet.variables.size(); ++i)
		_program.getVariable(i, packet.variables[i]);

	// View entry reinstalls local handlers. Only global bindings and
	// timer deadlines survive a checkpoint, in their original order.
	packet.hotspots.clear();
	const Common::Array<Hotspot> &hotspots = _orpheoSavedHotspots.empty() ? _hotspots : _orpheoSavedHotspots;
	for (uint i = 0; i < hotspots.size(); ++i) {
		if (!hotspots[i].owner)
			packet.hotspots.push_back(hotspots[i]);
	}
	packet.keys.clear();
	const Common::Array<KeyHandler> &keys = _orpheoSavedKeys.empty() ? _keys : _orpheoSavedKeys;
	for (uint i = 0; i < keys.size(); ++i) {
		if (!keys[i].owner)
			packet.keys.push_back(keys[i]);
	}
	packet.timers.clear();
	for (uint i = 0; i < _events.size(); ++i) {
		if (_events[i].kind == 1 && !_events[i].owner)
			packet.timers.push_back(_events[i]);
	}
	if (_soundEvents)
		packet.sound = _soundEvents->checkpoint();
	_clock.exclude(started);
}

bool Script::loadOrpheoPacket(uint16 id) {
	if (!_orpheoPackets.contains(id))
		return false;
	const OrpheoPacket &packet = _orpheoPackets[id];
	View view = {};
	if (readView(packet.view, view) != kRunning || !view.entry)
		return false;

	// A load replaces the ending panel directly. Running its leave code
	// here could redirect the return to a different view.
	_closeStarted = _clock.ticks();
	if (!clearView())
		return false;
	_scene.discardOrpheoScreen();
	_orpheoSavedHotspots.clear();
	_orpheoSavedKeys.clear();
	_scene.paintArea(0, 0, 640, 480, 255);
	if (!_scene.present(1))
		return fail(kInvalidData, _scene.getError().c_str());

	// Restore the clock, sound and callbacks only after the blackout.
	_pendingOrpheoPacket = id;
	return _scene.transitioning() || finishOrpheoPacketLoad();
}

bool Script::finishOrpheoPacketLoad() {
	const OrpheoPacket &packet = _orpheoPackets[uint16(_pendingOrpheoPacket)];
	_pendingOrpheoPacket = -1;
	View view = {};
	if (readView(packet.view, view) != kRunning || !view.entry)
		return false;
	if (!_orpheoCursor.set(_defaultCursor))
		return fail(kInvalidData, _scene.getError().c_str());
	if (_soundEvents && !_soundEvents->restoreCheckpoint(packet.sound))
		return fail(kInvalidData, "Invalid checkpoint sound bank");

	for (uint i = 0; i < packet.variables.size(); ++i)
		_program.setVariable(i, packet.variables[i]);
	// The load blackout erases both illustrated-page arrows. DOS skips
	// painting them if its "already drawn" flag survives. Mac always draws them.
	if (_platform == Common::kPlatformDOS)
		_program.setVariable(382, 0);
	_hotspots = packet.hotspots;
	_keys = packet.keys;
	_events = packet.timers;
	_mouseEvents.clear();
	_transitionEvents.clear();
	_returns.clear();
	_selectedHotspot = _capturedHotspot = 0;
	_queuedInputCount = _removedInputCount = 0;
	_eventLockDepth = _delayUntil = 0;
	_leftDown = false;
	_saveTag = packet.tag;
	_sound.stop(2);
	_soundWaitOpcode = 0;
	_clock.setEventTime(packet.clock);
	return enterView(packet.view, 0x01000001, view);
}

} // End of namespace VNM
