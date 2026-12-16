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
#include "vnm/indian/saves.h"
#include "vnm/sound.h"

namespace VNM {

bool Script::allowIndianMouseCallback(uint32 handler) const {
	// The six inventory slot releases share the merchant's payment cursor.
	if (handler < 0x88aac || handler > 0x88c14 || (handler - 0x88aac) % 0x48)
		return true;

	uint32 reply;
	if (!_program.getVariable(0x802, reply) || reply != 1)
		return true;

	// Only the merchant's offer unlocks callbacks inside a Trading event.
	// Yes survives the sale, so allow inspections again on room entry.
	for (uint i = 0; i < _returns.size(); ++i) {
		if (_returns[i].kind == kEvent)
			return false;
	}
	return true;
}

bool Script::openIndianMovie(uint32 address, bool afterSetup) {
	uint32 pc = address;
	uint16 flags;
	uint32 callbacks[3] = {0, 0, 0};
	if (!_program.readUint16(pc, flags) || (flags & ~0x0fff))
		return fail(kInvalidData, "Invalid movie descriptor");
	for (uint i = 0; i < ARRAYSIZE(callbacks); ++i) {
		if ((flags & (1 << i)) && !_program.readUint32(pc, callbacks[i]))
			return fail(kInvalidData, "Truncated movie callback");
	}
	// The setup script can change the variables used by the movie fields.
	if (!afterSetup && callbacks[1])
		return pushReturn(address, kOpenMovie) && jump(callbacks[1]);
	uint32 fields[5] = {0, 0, 0, 0, 1};
	for (uint i = 0; i < ARRAYSIZE(fields); ++i) {
		if (flags & (8 << i)) {
			Item item;
			if (!_program.readItem(pc, item))
				return fail(kInvalidData, "Truncated movie field");
			if (!evaluateItem(item, fields[i]))
				return false;
		}
	}
	uint16 unused;
	if ((flags & 0x100) && !_program.readUint16(pc, unused))
		return fail(kInvalidData, "Truncated movie descriptor");
	Indian::MovieSettings settings;
	settings.layer = fields[1];
	settings.x = fields[2];
	settings.y = fields[3];
	settings.repeats = fields[4];
	for (uint i = 0; i < ARRAYSIZE(settings.stops); ++i) {
		settings.stops[i] = 0xffff;
		if ((flags & 0x200) && !_program.readUint16(pc, settings.stops[i]))
			return fail(kInvalidData, "Truncated movie stop list");
	}
	for (uint i = 0; i < ARRAYSIZE(settings.sounds); ++i) {
		settings.sounds[i] = 0;
		if (flags & 0x800) {
			Item item;
			uint32 value;
			if (!_program.readItem(pc, item))
				return fail(kInvalidData, "Truncated movie soundtrack");
			if (!evaluateItem(item, value))
				return false;
			settings.sounds[i] = value;
		}
	}
	// Both disk-streamed and preloaded movies carry the same frame records.
	const uint32 started = _clock.ticks();
	if (!_movies.open(address, uint16(fields[0]), settings, flags & 0x400))
		return fail(kInvalidData, _movies.getError().c_str());
	_clock.exclude(started);
	if (callbacks[2])
		return jump(callbacks[2]);
	finishBlock();
	return _state == kRunning;
}

bool Script::waitingForIndianSound(bool interrupted) {
	const bool pair = _soundWaitOpcode != kOpPlaySoundAndWait;
	const bool playing = pair ? (_sound.isStandaloneActive(2) || _sound.isStandaloneActive(3)) : _sound.isActive(2);
	if (playing) {
		if (!interrupted)
			return true;
		_sound.stop(2);
		if (pair)
			_sound.stop(3);
	}
	if (_soundWaitOpcode != kOpWaitSound2)
		_clock.exclude(_soundWaitStarted);
	_soundWaitOpcode = 0;
	return false;
}

bool Script::handleIndianOpcode() {
	// The Windows interpreters assign different services to some opcode
	// numbers. Only the matching instructions use the shared dispatcher.
	uint32 address;
	switch (_opcode) {
	case kOpContinue:
	case kOpIf:
	case kOpWhile:
	case kOpAssign:
	case kOpAdd:
	case kOpSubtract:
	case kOpMultiply:
	case kOpDivide:
	case kOpAppendArray:
	case kOpRemoveArrayItems:
	case kOpInitializeArray:
	case kOpRewindArray:
	case kOpNextArray:
	case kOpEmptyArray:
	case kOpCreateTable:
	case kOpDeleteTable:
	case kOpWriteTable:
	case kOpReadTable:
	case kOpLockCapture:
	case kOpUnlockCapture:
	case kOpLocalHotspot:
	case kOpGlobalHotspot:
	case kOpRemoveHotspot:
	case kOpGotoView:
	case kOpJump:
	case kOpCall:
	case kOpReturn:
	case kOpWait:
	case kOpQuit:
	case kOpRetainOffscreen:
	case kOpOffScreen:
	case kOpOnScreen:
	case kOpOpenStill:
	case kOpCloseStill:
	case 0x5b: // Call
	case 0x5c: // Call
	case kOpLocalTimer:
	case kOpGlobalTimer:
	case kOpRemoveTimer:
	case kOpRemoveLocalTimers:
	case kOpRemoveAllTimers:
	case kOpLocalKey:
	case kOpGlobalKey:
	case kOpRemoveKey:
	case kOpRemoveAllKeys:
	case kOpOpenGraphic:
	case kOpCloseGraphic:
	case kOpSetInputFlag0:
	case kOpSetInputFlag1:
	case kOpSetInputFlag2:
	case kOpSetInputFlag3:
	case kOpTransitionMode:
	case kOpPlaySound2: // Indian uses channel two at its default full volume.
	case kOpPreloadResource:
		return false; // Use the shared GNC handler.
	case 0xa3:
	case kOpSetVolume0: {
		uint32 volume;
		if (readValue(volume)) {
			if (volume <= 127)
				_sound.setIndianVolume(volume);
			// Both Windows volume slots fall through to the transition-mode
			// operand. The two volume buttons are followed by a block return.
			readValue(_transitionMode);
		}
		break;
	}
	case kOpOpenMovie:
	case kOpOpenMovieAlias:
		if (readValue(address) && address && pushReturn(_pc))
			openIndianMovie(address, false);
		break;
	case kOpWaitMovie:
		if (readValue(address) && _movies.playing(address))
			_waitingMovie = address;
		break;
	case kOpCloseMovie:
		if (readValue(address))
			_movies.remove(address);
		break;
	case kOpPauseMovie:
	case kOpResumeMovie:
		if (readValue(address))
			_movies.pause(address, _opcode == kOpPauseMovie);
		break;
	case kOpCheckWindow:
		if (readValue(address))
			_lastResult = _scene.hasWindow(address);
		break;
	case kOpRandom: {
		Item target;
		uint32 limit;
		uint32 index;
		bool present;
		if (!readItem(target) || !readValue(limit) || !variableTarget(target, index, present) || !present)
			break;
		uint16 choice = 0;
		if (limit) {
			const uint16 range = uint16(limit + 1);
			if (range < 2) {
				fail(kInvalidData, "Invalid random range");
				break;
			}
			// The Windows interpreter starts with the same 16-bit seed on
			// each launch and discards zero before numbering choices from zero.
			do {
				_indianRandomSeed = uint16(_indianRandomSeed * 31821U + 13849U);
				choice = uint16(int32(uint32(range) * _indianRandomSeed) / 65536);
			} while (!choice);
			--choice;
		}
		_program.setVariable(index, choice);
		break;
	}
	case kOpDelay: {
		uint32 milliseconds;
		if (readValue(milliseconds) && milliseconds)
			_delayUntil = _clock.ticks() + milliseconds / 17;
		break;
	}
	case kOpSuspendEvents:
		++_eventLockDepth;
		break;
	case kOpResumeEvents:
		// A room callback can release its own lock to allow further input.
		if (_eventLockDepth)
			--_eventLockDepth;
		break;
	case kOpSetCursor:
		if (readValue(address)) {
			_outsideCursor = uint16(address);
			if (!_indianCursor.set(_outsideCursor ? _outsideCursor : _defaultCursor))
				fail(kInvalidData, _scene.getError().c_str());
		}
		break;
	case kOpCursorHotspot: {
		uint32 x, y;
		if (readValue(x) && readValue(y) && !_indianCursor.setHotspot(int16(x), int16(y)))
			fail(kInvalidData, "Could not set the cursor hotspot");
		break;
	}
	case kOpShowCursor:
	case kOpHideCursor:
		_indianCursor.show(_opcode == kOpShowCursor);
		break;
	case kOpSuspendMouse:
		if (_mouseSuspendDepth++ == 0) {
			// Windows drains pending buttons while the CD panel opens.
			_mouseEvents.clear();
			_leftDown = false;
			if (!_indianCursor.set(_busyCursor))
				fail(kInvalidData, _scene.getError().c_str());
		}
		break;
	case kOpResumeMouse:
		if (_mouseSuspendDepth && --_mouseSuspendDepth == 0) {
			_leftDown = false;
			_refreshHotspots = true;
		}
		break;
	case kOpDefaultCursor:
	case kOpBusyCursor:
	case kOpSoundCursor: {
		uint32 resource;
		if (!readValue(resource))
			break;
		if (_opcode == kOpSoundCursor) {
			_soundCursor = uint16(resource);
		} else if (_opcode == kOpBusyCursor) {
			_busyCursor = uint16(resource);
		} else {
			_defaultCursor = uint16(resource);
			const int index = findHotspot(_selectedHotspot);
			if (resource && (index < 0 || !_hotspots[index].cursor) && !_indianCursor.set(_defaultCursor))
				fail(kInvalidData, _scene.getError().c_str());
		}
		break;
	}
	case kOpPlaySoundAndWait:
	case kOpWaitSoundWithCursor:
	case kOpWaitSound2: {
		uint32 resource = 0;
		if (_opcode == kOpPlaySoundAndWait && !readValue(resource))
			break;
		// The two channel waits ignore cues that belong to a running movie.
		if (_opcode != kOpPlaySoundAndWait && !_sound.isStandaloneActive(2) && !_sound.isStandaloneActive(3))
			break;
		if (_soundCursor && (_opcode == kOpWaitSoundWithCursor || resource) && !_indianCursor.set(_soundCursor)) {
			fail(kInvalidData, _scene.getError().c_str());
			break;
		}
		_soundWaitStarted = _clock.ticks();
		if (_opcode == kOpPlaySoundAndWait && !_sound.play(resource, 2)) {
			fail(_sound.unsupported() ? kUnsupported : kInvalidData, _sound.getError().c_str());
			break;
		}
		// The original pumps the mixer and allows a key to skip narration.
		// Script callbacks resume only after the blocking sound service returns.
		_soundWaitOpcode = _opcode;
		break;
	}
	case kOpDrawRegion: {
		uint32 args[6];
		for (uint i = 0; i < ARRAYSIZE(args); ++i) {
			if (!readValue(args[i]))
				return true;
		}
		const uint32 started = _clock.ticks();
		if (!_scene.drawIndianRegion(int16(args[0]), int16(args[1]), uint16(args[2]), uint16(args[3]), args[4], args[5]))
			fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
		_clock.exclude(started);
		break;
	}
	case kOpDrawGraphic: {
		uint32 resource;
		uint32 x, y;
		uint32 effect;
		if (readValue(resource) && readValue(x) && readValue(y) && readValue(effect) && resource) {
			const uint32 started = _clock.ticks();
			if (!_scene.drawGraphic(uint16(resource), int16(x), int16(y), effect))
				fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
			_clock.exclude(started);
		}
		break;
	}
	case kOpPlaySound0:
	case kOpPlaySound0Alias: {
		uint32 resource;
		if (readValue(resource)) {
			// Only 0xEE also interrupts the other background channel.
			if (_opcode == kOpPlaySound0)
				_sound.stop(1);
			_sound.setVolume(0, 50);
			if (!_sound.play(resource, 0))
				fail(_sound.unsupported() ? kUnsupported : kInvalidData, _sound.getError().c_str());
		}
		break;
	}
	case kOpStopSound2:
	case kOpStopSound0Alias:
	case kOpStopSound0: {
		// Indian stops channel pairs with 0x8D (2, 3) and 0xF2/0xF4 (0, 1).
		const uint channel = _opcode == kOpStopSound2 ? 2 : 0;
		_sound.stop(channel);
		_sound.stop(channel + 1);
		break;
	}
	case kOpClearSlotName:
		_saveSlotName = Common::String(19, ' ');
		break;
	case kOpDrawSlotName:
	case kOpEditSlotName: {
		uint32 x, y;
		if (readValue(x) && readValue(y)) {
			if (_opcode == kOpEditSlotName)
				startSlotName(int16(x), int16(y));
			else
				drawIndianText(_saveSlotName, int16(x), int16(y), 10, 0);
		}
		break;
	}
	case kOpPrint:
	case kOpPrintAt: {
		uint32 x = 40, y = 460;
		if (_opcode == kOpPrintAt && (!readValue(x) || !readValue(y)))
			break;
		Item item;
		Common::String text;
		if (!readItem(item))
			break;
		if (item.type == 9) {
			if (!_program.readInlineString(_pc, item.value, text)) {
				fail(kInvalidData, "Invalid inline text");
				break;
			}
		} else {
			uint32 number;
			if (!evaluateItem(item, number))
				break;
			text = Common::String::format("%d", int32(number));
		}
		drawIndianText(text, int16(x), int16(y), 11, 10);
		break;
	}
	case kOpQuerySaveSlot:
	case kOpClearSaveSlot: {
		uint32 slot;
		if (readValue(slot)) {
			const uint32 started = _clock.ticks();
			if (_opcode == kOpClearSaveSlot)
				Indian::clearSaveSlot(uint16(slot), _program.saveSignature());
			else
				_lastResult = Indian::readSaveSlot(uint16(slot), _program.saveSignature(), _saveSlotName);
			_clock.exclude(started);
		}
		break;
	}
	case kOpWriteSaveSlot:
	case kOpReadSaveSlot: {
		uint32 slot;
		if (!readValue(slot))
			break;
		const uint32 started = _clock.ticks();
		if (_opcode == kOpWriteSaveSlot)
			_lastResult = writeIndianSlot(slot);
		else
			_lastResult = loadIndianSlot(slot);
		_clock.exclude(started);
		break;
	}
	case kOpSetSaveTag:
		readValue(_indianSaveTag);
		break;
	case kOpSaveTable:
	case kOpLoadTable:
		indianTableFile(_opcode == kOpSaveTable);
		break;
	case kOpPrintArtwork:
		_scene.printIndianArtwork();
		break;
	case kOpDissolveTicks: {
		uint32 ticks;
		if (readValue(ticks))
			_scene.setDissolveTicks(ticks);
		break;
	}
	case kOpFindArray: {
		Item array;
		uint32 needle;
		uint32 stride;
		uint32 occurrence;
		uint32 count;
		uint32 cursor;
		_lastResult = 0;
		if (!readItem(array) || !readValue(needle) || !readValue(stride) || !readValue(occurrence) ||
				array.type != kItemArray || !arrayInfo(array.value, count, cursor))
			break;
		if (!stride) {
			fail(kInvalidData, "Invalid array search stride");
			break;
		}
		// Boone's bedroom adventures look up a view in three-word route records.
		// A zero occurrence continues at the existing array cursor.
		if (occurrence)
			cursor = 0;
		else
			occurrence = 1;
		while (cursor < count) {
			uint32 value;
			_program.getVariable(array.value + 3 + cursor, value);
			if (value == needle && --occurrence == 0) {
				_program.setVariable(array.value + 2, cursor);
				_lastResult = cursor + 1;
				break;
			}
			if (stride >= count - cursor)
				break;
			cursor += stride;
		}
		break;
	}
	default:
		// Words beyond the Windows dispatch table end the current block.
		// Some volume callbacks reach that return through adjacent GNC data.
		if (_opcode > 0xf6)
			finishBlock();
		else
			fail(kUnsupported, "Opcode service is not implemented for Indian");
	}
	return true;
}

} // End of namespace VNM
