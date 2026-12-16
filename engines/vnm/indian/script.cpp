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
#include "vnm/indian/saves.h"
#include "vnm/wiener/clock.h"
#include "vnm/wiener/graphics.h"
#include "vnm/wiener/sound.h"

namespace VNM {

bool Script::waitingForIndianSound(bool interrupted) {
	const bool pair = _soundWaitOpcode != kOpPlaySoundAndWait;
	if (interrupted) {
		_sound.stop(2);
		if (pair)
			_sound.stop(3);
	}
	if (_sound.isActive(2) || (pair && _sound.isActive(3)))
		return true;
	if (_soundWaitOpcode != kOpWaitSound2)
		_clock.exclude(_soundWaitStarted);
	_soundWaitOpcode = 0;
	return false;
}

bool Script::handleIndianOpcode() {
	// The Windows interpreters assign different services to some opcode
	// numbers. Share only the instructions traced through Indian's startup.
	switch (_opcode) {
	case kOpIf:
	case kOpWhile:
	case kOpAssign:
	case kOpAdd:
	case kOpInitializeArray:
	case kOpRewindArray:
	case kOpNextArray:
	case kOpLocalHotspot:
	case kOpRemoveHotspot:
	case kOpGotoView:
	case kOpReturn:
	case kOpWait:
	case kOpQuit:
	case kOpRetainOffscreen:
	case kOpOffScreen:
	case kOpOnScreen:
	case kOpOpenStill:
	case kOpCloseStill:
	case 0x5b: // Call
	case kOpGlobalKey:
	case kOpOpenGraphic:
	case kOpPlaySound2: // Indian uses channel two at its default full volume.
	case kOpPreloadResource:
		return false; // Use the shared GNC handler.
	case kOpDelay: {
		uint32 milliseconds;
		if (readValue(milliseconds) && milliseconds)
			_delayUntil[_inEvent] = _clock.ticks() + milliseconds / 17;
		break;
	}
	case kOpShowCursor:
	case kOpHideCursor:
		_indianCursor.show(_opcode == kOpShowCursor);
		break;
	case kOpSuspendMouse:
		if (_mouseSuspendDepth++ == 0) {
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
		if (_opcode != kOpPlaySoundAndWait && !_sound.isActive(2) && !_sound.isActive(3))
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
		if (!_scene.drawRegion(int16(args[0]), int16(args[1]), uint16(args[2]), uint16(args[3]), args[4], args[5]))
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
	case kOpQuerySaveSlot: {
		uint32 slot;
		if (readValue(slot)) {
			const uint32 started = _clock.ticks();
			_lastResult = Indian::readSaveSlot(uint16(slot), _program.saveSignature(), _saveSlotName);
			_clock.exclude(started);
		}
		break;
	}
	case kOpWriteSaveSlot: {
		uint32 slot;
		if (!readValue(slot))
			break;
		// The agreement writes slot zero before any global input handlers or
		// timers are installed. Later saves also serialize those live lists.
		if (_instruction != 0x02b0 || slot != 0) {
			fail(kUnsupported, "Saving gameplay is not implemented for Indian");
			break;
		}
		const uint32 started = _clock.ticks();
		_lastResult = Indian::writeStartupSlot(_program, _saveSlotName, _viewPC, _clock.eventTime());
		_clock.exclude(started);
		break;
	}
	default:
		fail(kUnsupported, "Opcode service is not implemented for Indian");
	}
	return true;
}

} // End of namespace VNM
