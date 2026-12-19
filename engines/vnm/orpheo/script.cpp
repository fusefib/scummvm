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
#include "vnm/resource.h"
#include "vnm/saves.h"
#include "vnm/sound.h"
#include "common/config-manager.h"
#include "common/textconsole.h"

namespace VNM {

uint32 Script::orpheoSite(uint32 dos10, uint32 dos11, uint32 mac) const {
	switch (_orpheoEdition) {
	case kOrpheoDOS10:
		return dos10;
	case kOrpheoDOS11:
		return dos11;
	case kOrpheoMac:
		return mac;
	default:
		error("Invalid Orpheo edition %d", _orpheoEdition);
	}
}

bool Script::isOrpheoNavigationGoto() const {
	// The direction hands go straight from a button release to a new view.
	// Story sequences also change views, including some with the same still.
	const int index = findHotspot(_selectedHotspot);
	if (index < 0 || !_eventLockDepth)
		return false;
	const Hotspot &hotspot = _hotspots[index];
	return hotspot.up == _instruction && hotspot.cursor >= 13 && hotspot.cursor <= 20;
}

bool Script::isOrpheoNavigationBackground(uint32 descriptor) const {
	return _navigation && descriptor == orpheoSite(0xb0, 0xd4, 0xec);
}

bool Script::readOrpheoMediaHeader(uint32 &pc, uint16 &flags, uint32 (&callbacks)[3]) {
	if (!_program.readUint16(pc, flags))
		return fail(kInvalidData, "Missing media descriptor");
	for (uint i = 0; i < ARRAYSIZE(callbacks); ++i) {
		if ((flags & (1 << i)) && !_program.readUint32(pc, callbacks[i]))
			return fail(kInvalidData, "Truncated media callback");
	}
	return true;
}

bool Script::playOrpheoMovie(uint32 descriptor, ReturnKind kind, bool afterSetup) {
	const bool enlarged = kind == kPlayEnlargedVideo;
	uint32 pc = descriptor;
	uint16 flags;
	uint32 callbacks[3] = {0, 0, 0};
	if (!readOrpheoMediaHeader(pc, flags, callbacks))
		return false;
	if (!afterSetup && callbacks[1])
		return pushReturn(descriptor, kind) && jump(callbacks[1]);
	uint32 fields[3] = {0, 0, 0};
	for (uint i = 0; i < ARRAYSIZE(fields); ++i) {
		if (flags & (8 << i)) {
			Item item;
			if (!_program.readItem(pc, item) || !evaluateItem(item, fields[i]))
				return fail(kInvalidData, "Invalid video field");
		}
	}
	// All retail movie panels have a replay button, an exit button and a
	// hold time for the last frame after a replay. Unscaled clips have none.
	Common::Rect controls[2];
	uint32 holdTicks = 0;
	if (enlarged) {
		if ((flags & 0x7c0) != 0x640)
			return fail(kUnsupported, "Unknown video controls");
		for (uint i = 0; i < ARRAYSIZE(controls); ++i) {
			uint16 rect[4];
			for (uint j = 0; j < ARRAYSIZE(rect); ++j) {
				if (!_program.readUint16(pc, rect[j]))
					return fail(kInvalidData, "Truncated video button");
			}
			controls[i] = Common::Rect(rect[0], rect[1], rect[0] + rect[2], rect[1] + rect[3]);
		}
		if (!_program.readUint32(pc, holdTicks))
			return fail(kInvalidData, "Truncated video hold time");
	}
	if (fields[0] > 0xffff)
		return fail(kInvalidData, "Invalid movie resource");
	_movieStarted = _clock.ticks();
	if (kind == kPlayAnimation) {
		if (!_orpheoMovie.openAnimation(_resources.readResource(fields[0]), int16(fields[1]), int16(fields[2])))
			return fail(kInvalidData, "Cannot open DTA animation");
	} else {
		Common::ScopedPtr<Common::SeekableReadStream> name(_resources.readResource(fields[0]));
		if (!name)
			return fail(kInvalidData, "Missing video filename");
		Common::String filename = name->readString();
		filename.replace('\\', '/');
		const Common::Path path(filename, '/');
		if (!_orpheoMovie.open(path, int16(fields[1]), int16(fields[2]), enlarged, _orpheoEdition == kOrpheoMac)) {
			// The extended credits request ten clips. Only two shipped.
			// GNRPlayVideo returns to the script if preparation fails.
			warning("Could not play movie '%s'", filename.c_str());
			_orpheoMovie.close();
			_clock.exclude(_movieStarted);
			_lastResult = 1;
			if (callbacks[2])
				return jump(callbacks[2]);
			finishBlock();
			return true;
		}
	}
	if (enlarged)
		_orpheoMovie.setControls(controls[0], controls[1], holdTicks);
	else
		_orpheoCursor.show(false);
	_afterVideo = callbacks[2];
	return true;
}

bool Script::isOrpheoCopyrightDraw() const {
	return _instruction == orpheoSite(0x00a518, 0x00ab4c, 0x00b290);
}

bool Script::waitingForOrpheoPictureCue() const {
	// These two sequences moved independently relative to the DOS 1.0 script.
	const uint32 introOffset = orpheoSite(0, 0x0642, 0x0d86);
	const uint32 stageDoorOffset = orpheoSite(0, 0x06ee, 0x0e32);
	uint32 offset;
	if (_viewPC == 0x00b3bc + introOffset)
		offset = introOffset;
	else if (_viewPC == 0x01180a + stageDoorOffset)
		offset = stageDoorOffset;
	else
		return false;

	uint32 cueMillis;
	switch (_pc - offset) {
	// The campfire script draws the window at 42 s and the next panel at 51.5 s.
	case 0x00b09a:
		cueMillis = 44500; // The window close-up as Josh's street is described.
		break;
	case 0x00b114:
	case 0x00b11e:
		cueMillis = 46400; // The marquee as the theatre is named.
		break;
	case 0x00b128:
		cueMillis = 48200; // The wide view as the theatre's history begins.
		break;
	// The GNC draws all three fog pictures back to back. Let the fog
	// thin and clear as the roar at the start of speech 509 dies down.
	case 0x011462:
		cueMillis = 1000;
		break;
	case 0x01147c:
		cueMillis = 3000;
		break;
	default:
		return false;
	}

	uint32 skip;
	uint32 speechStart;
	return _program.getVariable(_orpheoEdition == kOrpheoDOS10 ? 381 : 392, skip) && !skip &&
			_program.getVariable(orpheoSite(538, 551, 558), speechStart) &&
			_clock.elapsedTime() - speechStart < cueMillis;
}

uint32 Script::orpheoStageDoorCue(uint32 millis) const {
	// Time the close-ups to speech 509. Let Terry's fade settle as she
	// starts speaking, then show the magician as he answers.
	if (_instruction == orpheoSite(0x0114ae, 0x011b9c, 0x0122e0))
		return 16650;
	if (_instruction == orpheoSite(0x011602, 0x011cf0, 0x012434))
		return 21250;
	return millis;
}

bool Script::handleOrpheoOpcode() {
	uint32 value;
	switch (_opcode) {
	case 0x5e:
		// Alex's moving boxes repeat the following block until a drop
		// changes the view. Its return goes back to this instruction.
		pushReturn(_instruction, kLoop);
		break;
	case 0x5a: {
		uint32 pc;
		if (!readValue(pc) || !pc)
			break;
		uint16 flags;
		uint32 callbacks[3] = {0, 0, 0};
		if (!readOrpheoMediaHeader(pc, flags, callbacks))
			break;
		Item resource;
		value = 0;
		if (flags & ~0x0f || ((flags & 8) && !_program.readItem(pc, resource))) {
			fail(kInvalidData, "Invalid sound descriptor");
			break;
		}
		if ((flags & 8) && !evaluateItem(resource, value))
			break;
		// Start the sound before the animation returns to its frame loop.
		// GNRPlaySound uses the same asynchronous channel as GNC speech.
		playSpeech(value, callbacks[1]);
		break;
	}
	case kOpRandom: {
		Item target;
		uint32 index;
		uint32 limit;
		bool present;
		if (!readItem(target) || !readValue(limit) || !variableTarget(target, index, present) || !present)
			break;
		if (limit == UINT32_MAX) {
			fail(kInvalidData, "Invalid random range");
			break;
		}
		uint32 choice = 0;
		if (limit) {
			// Both releases use the same 15-bit draw. The boxes move one
			// pixel left, right or neither by asking for three choices.
			do {
				_orpheoRandomSeed = _orpheoRandomSeed * 1103515245U + 12345U;
				const uint32 draw = (_orpheoRandomSeed >> 16) & 0x7fff;
				choice = (draw * (limit + 1)) >> 15;
			} while (!choice);
			--choice;
		}
		_program.setVariable(index, choice);
		break;
	}
	case kOpSuspendMouse:
	case kOpResumeMouse:
		suspendMouse(_opcode == kOpSuspendMouse);
		break;
	case 0x9b:
		if (!_scene.saveOrpheoScreen(_orpheoEdition == kOrpheoMac))
			fail(kInvalidData, _scene.getError().c_str());
		break;
	case 0x9c:
		if (readValue(value) && !_scene.restoreOrpheoScreen(value))
			fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
		break;
	case 0xa1:
	case 0xa2:
		// The panel installs its own controls. Returning to the game
		// tests the mouse position again against the restored hotspots.
		if (_opcode == 0xa1)
			_orpheoSavedHotspots.clear();
		else
			_hotspots.clear();
		_hotspots.swap(_orpheoSavedHotspots);
		_selectedHotspot = _capturedHotspot = 0;
		if (_opcode == 0xa2) {
			for (uint i = 0; i < _hotspots.size(); ++i)
				_hotspots[i].inside = false;
			_refreshHotspots = true;
		}
		break;
	case 0xc6:
	case 0xc7:
		if (_opcode == 0xc6)
			_orpheoSavedKeys.clear();
		else
			_keys.clear();
		_keys.swap(_orpheoSavedKeys);
		break;
	case kOpPrint:
	case kOpPrintAt:
		printText(2, 255);
		break;
	case kOpDrawSlotName:
	case kOpEditSlotName:
		slotName();
		break;
	case 0x9f:
	case 0xa0:
		// The illustrated sequence resumes this clock even on a fresh
		// entry. Speech, movie playback and the elapsed-time item run on.
		_clock.pauseEventClock(_opcode == 0x9f);
		break;
	case 0x93:
		if (readValue(value) && (!_soundEvents || !_soundEvents->play(value)))
			fail(kUnsupported, Common::String::format("Cannot play MUSIC.BIN event %u", value).c_str());
		break;
	case 0xa3:
	case kOpSetVolume0:
		if (readValue(value) && value <= 100 && _soundEvents) {
			if (_opcode == 0xa3)
				_soundEvents->setMasterVolume(value);
			else
				_soundEvents->setMusicVolume(value);
		}
		break;
	case 0x58:
	case 0x89:
	case kOpOpenMovie:
		if (readValue(value) && value && pushReturn(_pc)) {
			const ReturnKind kind = _opcode == kOpOpenMovie ? kPlayAnimation :
					_opcode == 0x58 ? kPlayEnlargedVideo : kPlayVideo;
			playOrpheoMovie(value, kind, false);
		}
		break;
	case 0x7b: {
		// Both ProcessView implementations read three typed items verbatim.
		// The title's six, 444 and zero are never passed to a drawing routine.
		Item item;
		for (uint i = 0; i < 3; ++i) {
			if (!readItem(item))
				break;
		}
		break;
	}
	case 0xd5:
	case 0xd6:
		if (_orpheoEdition != kOrpheoMac)
			return false;
		// ScummVM hides the Macintosh menu bar by default so clicks at the
		// top of the screen reach the game's hover strip. With the menu bar
		// enabled, Command-S can save during the fifth-symbol warning even
		// though the strip's disc icon is disabled.
		if (readValue(value) && ConfMan.getBool("original_mac_menus")) {
			if (_opcode == 0xd5)
				declareOrpheoMenu(value);
			else
				_orpheoMenuUpdate = value;
		}
		break;
	case 0xce:
		// DOS 1.1 starts with the user flag clear. The Mac player also
		// checks for a "demo" file. Both let the script set the flag.
		if (_orpheoEdition == kOrpheoDOS10)
			return false;
		readValue(_orpheoDemoFlag);
		break;
	case kOpQuerySaveSlot:
	case kOpWriteSaveSlot:
	case kOpReadSaveSlot:
	case 0xb1: // Delete a named save.
		if (readValue(value)) {
			const uint32 started = _clock.ticks();
			const bool success = value >= 1 && value <= kOrpheoSaveFormat.lastPanelSlot && (_opcode == kOpWriteSaveSlot ?
					writeOrpheoSlot(value, _saveSlotName) : readOrpheoSlot(value, _opcode));
			// The panel checks FindPacket(0) for the read result. Keep the
			// current game's checkpoints if the selected slot failed to load.
			if (_opcode == kOpReadSaveSlot)
				_orpheoReadFailed = !success;
			if (_opcode == kOpQuerySaveSlot || (_opcode == kOpWriteSaveSlot && _orpheoEdition == kOrpheoMac))
				_lastResult = success;
			if (_opcode == kOpWriteSaveSlot && !success)
				showSaveError();
			_clock.exclude(started);
		}
		break;
	case 0x99:
		if (readValue(value))
			captureOrpheoPacket(_orpheoPackets[uint16(value)]);
		break;
	case 0x9a:
		if (readValue(value))
			_lastResult = loadOrpheoPacket(uint16(value));
		break;
	case 0xb3:
		if (readValue(value)) {
			// FindPacket returns a file offset. Both GNCs test it for
			// presence and use the tag to select the saved chapter.
			_lastResult = _orpheoPackets.contains(uint16(value));
			if (!value && _orpheoReadFailed) {
				_lastResult = 0;
				_orpheoReadFailed = false;
			}
			if (_lastResult)
				_saveTag = _orpheoPackets[uint16(value)].tag;
		}
		break;
	case kOpSetSaveTag:
		readValue(_saveTag);
		break;
	case 0xcb: {
		Item item;
		while (readItem(item) && item.type != 1) {
			if (!evaluateItem(item, value))
				break;
			_orpheoPackets.erase(uint16(value));
		}
		break;
	}
	case kOpDrawRegion: {
		uint32 args[6];
		for (uint i = 0; i < ARRAYSIZE(args); ++i) {
			if (!readValue(args[i]))
				return true;
		}
		if (args[4] >= 256) {
			// The Mac viewer blanks the palette before playing its movie.
			// DOS ignores all fill commands outside the indexed colour range.
			if (_orpheoEdition == kOrpheoMac && args[4] <= 257)
				_scene.setOrpheoMacPalette(args[4] == 257);
		} else if (_scene.paintArea(int16(args[0]), int16(args[1]), uint16(args[2]), uint16(args[3]), args[4]) &&
				!_scene.present(args[5])) {
			fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
		}
		break;
	}
	case kOpDrawGraphic: {
		uint32 x, y;
		uint32 effect;
		if (readValue(value) && readValue(x) && readValue(y) && readValue(effect) && value) {
			if (!_scene.drawGraphic(uint16(value), int16(x), int16(y), effect)) {
				fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
			} else if (value == 298 && isOrpheoCopyrightDraw()) {
				// The script clears the copyright image on the next draw.
				// Leave it readable for three seconds, or until Space.
				_delayUntil = _clock.ticks() + 180;
			}
		}
		break;
	}
	case 0x91:
		if (readValue(value))
			preloadResource(value);
		break;
	case 0x92:
		// The group cache can discard preloaded artwork after a scene change.
		readValue(value);
		break;
	case kOpDelay:
		if (readValue(value) && value)
			_delayUntil = _clock.ticks() + value / 17;
		break;
	case kOpSetCursor:
		setOutsideCursor();
		break;
	case kOpShowCursor:
	case kOpHideCursor:
		_orpheoCursor.show(_opcode == kOpShowCursor);
		break;
	case kOpDefaultCursor:
	case kOpBusyCursor:
	case kOpSoundCursor:
		if (!readValue(value))
			break;
		if (_opcode == kOpDefaultCursor) {
			_defaultCursor = uint16(value);
			if (!_orpheoCursor.set(_defaultCursor))
				fail(kInvalidData, _scene.getError().c_str());
		} else if (_opcode == kOpBusyCursor) {
			_busyCursor = uint16(value);
		} else {
			_soundCursor = uint16(value);
		}
		break;
	case kOpPlaySoundAndWait:
	case kOpWaitSoundWithCursor: {
		uint32 speech = 0;
		if (_opcode == kOpPlaySoundAndWait) {
			if (!readValue(speech))
				break;
			if (!speech) {
				_sound.stop(2);
				_refreshHotspots = true;
				break;
			}
		} else if (!_sound.isActive(2)) {
			break;
		}
		if (_soundCursor && !_orpheoCursor.set(_soundCursor)) {
			fail(kInvalidData, _scene.getError().c_str());
			break;
		}
		_soundWaitStarted = _clock.ticks();
		if (speech && !playSpeech(speech))
			break;
		// A burst can already be waiting behind the click that started the
		// story. Keep only the end of a gesture captured before the wait.
		if (!_mouseEvents.empty()) {
			const Common::Point last = _mouseEvents.back().mouse;
			while (!_mouseEvents.empty()) {
				const Common::Event event = _mouseEvents.pop();
				if (_leftDown && event.type == Common::EVENT_LBUTTONUP) {
					_mouseEvents.clear();
					_mouseEvents.push(event);
					break;
				}
			}
			_mouse = last;
		}
		_soundWaitOpcode = _opcode;
		break;
	}
	default:
		return false;
	}
	return true;
}

} // End of namespace VNM
