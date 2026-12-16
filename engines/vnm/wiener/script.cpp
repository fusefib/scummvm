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
#include "vnm/sound.h"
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

bool Script::skipWienerSetup() {
	if (_viewPC == 0x33fea) {
		// Follow the intro's normal exit to setup, which clears its timers.
		_sound.stop(1);
		_sound.stop(2);
		return jump(0x33fda);
	}
	if (_viewPC == 0x350a8 && _pc >= 0x340a0 && _pc < 0x34140) {
		// The backdrop is on screen. Leave the opening loop and keep the
		// player-count prompt and its input setup in the original script.
		_returns.clear();
		_sound.stop(1);
		_animations.remove(0x350b2);
		if (_pc <= 0x3412e) {
			_sound.stop(2);
			return jump(0x3412e);
		}
		return jump(0x34140);
	}
	if (_viewPC == 0x36124 && _pc >= 0x356c8 && _pc <= 0x36118) {
		_skipQuizIntro = true;
		_animations.remove(0x31e9c); // Beach Patrol
		_animations.remove(0x321ba);
		_animations.remove(0x311a2);
		if (_pc < 0x35ebc) // The quiz soundtrack starts here.
			_sound.stop(0);
		_sound.stop(2);
		return true;
	}
	// Release setup waits so the script can finish the current selection.
	switch (_pc) {
	case 0x334c0: case 0x3366e: case 0x3381c: // Game-length speech
	case 0x334d0: case 0x3367e: case 0x3382c: // Game-length animation
		// The GNC records the selected length before entering the quiz.
		_animations.remove(0x350e4);
		_sound.stop(1);
		// fall through
	case 0x3ed46: // Copyright narration
	case 0x32b38: case 0x32ce0: case 0x32e88: // Player count
	case 0x34826: case 0x348d4: // After entering the names
	case 0x34c64: case 0x34db4: case 0x34f04: // Category
		_sound.stop(2);
		return true;
	case 0x34880: // The name reaction uses the second speech channel.
		_sound.stop(1);
		return true;
	default:
		return false;
	}
}

bool Script::advanceWienerQuizIntroSkip() {
	// Skip presentations around the GNC's quiz initialization. Keep the
	// original picture cleanup, table setup and first $50 card routine.
	switch (_pc) {
	case 0x356c8: case 0x356d0: case 0x356d2: case 0x356da:
		return jump(0x356dc); // Close the game-length picture.
	case 0x356e6:
		// Close its offscreen batch before bypassing the Beach Patrol draw.
		if (!_scene.onScreen(0))
			return fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
		// fall through
	case 0x35714: case 0x3571c: case 0x35724: case 0x3572c:
	case 0x35734: case 0x35736: case 0x357a2:
		return jump(0x357aa); // Populate the quiz arrays.
	case 0x35c7c: case 0x35c84: case 0x35c8c:
		return jump(0x35c8e); // Close any intro overlays already drawn.
	case 0x35caa: case 0x35cb2: case 0x35cba:
		return jump(0x35d2e); // Close the TV graphic and prepare questions.
	case 0x36118:
		_sound.stop(2);
		break;
	case 0x3611a:
		_skipQuizIntro = false;
		break;
	default:
		break;
	}
	return true;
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
	} else if (input.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && input.customType == Wiener::kActionSkip) {
		if (skipWienerSetup())
			return false;
		key = Common::ASCII_ESCAPE;
		processKey(byte(key));
	} else if (input.type == Common::EVENT_LBUTTONDOWN && !_capturedHotspot) {
		const QuizInput phase = quizInput();
		key = quizKeyAt(phase, input.mouse);
		// The solo buzzer loop takes Q and the following answer loop takes the digit.
		if (phase == kBuzzerInput && key >= '1' && key <= '4' && !bufferKey('q'))
			return false;
	}
	return true;
}

bool Script::isWienerSecondVoice(uint32 resource) const {
	// Name reactions select a voice from a table. The other spoken setup
	// and bonus lines share channel one with button sounds and quiz stings.
	return _instruction == 0x34870 || (resource >= 1769 && resource <= 1770) ||
			(resource >= 2596 && resource <= 2597) || (resource >= 2705 && resource <= 2730);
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
			!_scene.closeGraphic(Wiener::Text::fieldWindowId(target), effect))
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
