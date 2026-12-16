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
#include "vnm/wiener/animation.h"
#include "vnm/wiener/options.h"
#include "vnm/wiener/text.h"
#include "common/config-manager.h"

namespace VNM {

int16 Script::graphicX(int16 x) const {
	// Windows draws the 600-pixel warranty at x=0. Center the artwork and
	// both button states together so their window-based hotspots follow.
	return _game == kGameWiener && _viewPC == 0x3ecf0 ? x + (640 - 600) / 2 : x;
}

bool Script::wienerInput(const Common::Event &input, uint32 &key) {
	// Consume the entire tap/click before normal script hotspot dispatch.
	if (_text.nameControlsAvailable() && (input.type == Common::EVENT_MOUSEMOVE ||
			input.type == Common::EVENT_LBUTTONDOWN || input.type == Common::EVENT_LBUTTONUP)) {
		bool confirm = false;
		if (!_text.handleNameControlPointer(input, confirm)) {
			fail(_text.unsupported() ? kUnsupported : kInvalidData, _text.getError().c_str());
			return false;
		}
		if (!confirm)
			return false;
		// Confirm through the same path as a typed Enter.
		key = 13;
		processKey(byte(key));
		return true;
	}
	// Only the mapped action opens the Space panel. The name editor uses literal spaces.
	if (key == ' ' && !_text.active())
		return false;
	if (input.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START &&
			input.customType == Wiener::kActionGameMenu && !_text.active()) {
		key = ' ';
		processKey(' ');
	} else if (input.type == Common::EVENT_LBUTTONDOWN && !_capturedHotspot) {
		const QuizInput phase = quizInput();
		key = quizKeyAt(phase, input.mouse);
		// The solo buzzer loop takes Q and the following answer loop takes the digit.
		if (phase == kBuzzerInput && key >= '1' && key <= '4' && !bufferKey('q'))
			return false;
	}
	return true;
}

void Script::executeWienerOpcode() {
	uint32 target = 0;
	switch (_opcode) {
	case kOpOpenGString: {
		uint32 font = 0;
		uint32 effect = 0;
		if (!readValue(target) || !readValue(font) || !readValue(effect) || !target)
			break;
		uint32 pc = target;
		uint16 fields[4];
		for (uint i = 0; i < 4; ++i) {
			if (!_program.readUint16(pc, fields[i])) {
				fail(kInvalidData, "Truncated text descriptor");
				return;
			}
		}
		Common::String text;
		if (!_program.readString(pc, text)) {
			fail(kInvalidData, "Unterminated text descriptor");
			return;
		}
		int16 x = int16(fields[1]), y = int16(fields[2]);
		if (_instruction == 0x3c5de && !positionBonusChoice(x, y))
			break;
		if (!text.empty() && !_text.open(target, text, font ? uint16(font) : fields[0],
			x, y, byte(fields[3]), effect))
			fail(_text.unsupported() ? kUnsupported : kInvalidData, _text.getError().c_str());
		break;
	}
	case kOpCloseGString: {
		uint32 effect = 0;
		if (readValue(target) && readValue(effect) &&
			!_scene.closeGraphic(target ? target : 1234567890U, effect))
			fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
		break;
	}
	case kOpInputGString: {
		uint32 values[6];
		for (uint i = 0; i < 6; ++i) {
			if (!readValue(values[i]))
				return;
		}
		_lastResult = 0;
		// These are the seven-character player-name fields in the name-entry room.
		const bool nameControls = _viewPC == 0x350a8 && values[0] <= 2 && values[1] == 121 && values[5] == 7;
		if (!_text.begin(values[0], uint16(values[1]), int16(values[2]), int16(values[3]), byte(values[4]), uint16(values[5]), nameControls))
			fail(_text.unsupported() ? kUnsupported : kInvalidData, _text.getError().c_str());
		break;
	}
	case kOpShowGString: {
		uint32 values[6];
		for (uint i = 0; i < 6; ++i) {
			if (!readValue(values[i]))
				return;
		}
		if (!_text.show(values[0], uint16(values[1]), int16(values[2]), int16(values[3]), byte(values[4]), values[5]))
			fail(_text.unsupported() ? kUnsupported : kInvalidData, _text.getError().c_str());
		break;
	}
	case kOpShowNumber: {
		uint32 values[7];
		for (uint i = 0; i < 7; ++i) {
			if (!readValue(values[i]))
				return;
		}
		if (!_text.showNumber(values[0], uint16(values[3]), int16(values[1]), int16(values[2]), byte(values[5]), int32(values[4]), values[6]))
			fail(_text.unsupported() ? kUnsupported : kInvalidData, _text.getError().c_str());
		break;
	}
	case kOpReplaceAnimation:
		if (readValue(target) && !_animations.replace(target))
			fail(_animations.unsupported() ? kUnsupported : kInvalidData, _animations.getError().c_str());
		break;
	case kOpKillAnimation:
		if (readValue(target))
			_animations.remove(target);
		break;
	case kOpWaitAnimation:
		if (readValue(target) && _animations.isActive(target))
			_pc = _instruction;
		break;
	case kOpFrameTicks:
		if (readValue(target))
			_animations.setFrameTicks(target);
		break;
	case kOpCheckAnimation:
		if (readValue(target))
			_lastResult = _animations.isActive(target);
		break;
	case kOpLatenessLimit:
		if (readValue(target))
			_animations.setLatenessLimit(target);
		break;
	case kOpQuerySaveSlot:
		if (readValue(target)) {
			const uint32 started = _clock.ticks();
			// Wiener's Windows interpreter implements the file query as a stub.
			_lastResult = 0;
			_clock.exclude(started);
		}
		break;
	case kOpCheckFirstTime:
		_lastResult = !ConfMan.hasKey("wiener_intro_seen", ConfMan.getActiveDomainName());
		break;
	case kOpMarkFirstTime:
		if (!ConfMan.hasKey("wiener_intro_seen", ConfMan.getActiveDomainName())) {
			ConfMan.setBool("wiener_intro_seen", true);
			ConfMan.flushToDisk();
		}
		break;
	default:
		fail(kUnsupported, "Opcode service is not implemented");
	}
}

} // End of namespace VNM
