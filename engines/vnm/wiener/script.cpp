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

#include "vnm/wiener/script.h"
#include "vnm/wiener/clock.h"
#include "vnm/resource.h"
#include "common/config-manager.h"

namespace VNM {

namespace Wiener {

Script::Script(Program &program, ResourceFile &resources, Clock &clock)
	: _program(program), _resources(resources), _clock(clock), _lastResult(0), _pc(0), _instruction(0),
	_opcode(0), _state(kRunning), _serviceInterval(1) {
}

bool Script::fail(State state, const char *message) {
	if (_state == kRunning) {
		_state = state;
		_error = Common::String::format("%s at script PC 0x%08x (opcode 0x%04x)",
			message, _instruction, _opcode);
	}
	return false;
}

bool Script::readItem(Item &item) {
	return _program.readItem(_pc, item) || fail(kInvalidData, "Truncated item");
}

bool Script::readValue(uint32 &value) {
	Item item;
	return readItem(item) && evaluateItem(item, value);
}

bool Script::evaluateItem(const Item &item, uint32 &value) {
	switch (item.type) {
	case kItemVariable:
		return _program.getVariable(item.value, value) || fail(kInvalidData, "Invalid variable index");
	case kItemSystem:
		switch (item.value) {
		case 0xb0:
			value = _lastResult;
			return true;
		case 0xb6:
			value = _clock.elapsedTime();
			return true;
		default:
			return fail(kUnsupported, "System value is not implemented");
		}
	default:
		value = item.value;
		return true;
	}
}

bool Script::variableTarget(const Item &item, uint32 &index, bool &present) {
	present = true;
	if (item.type == kItemVariable) {
		index = item.value;
		return index < _program.variableCount() || fail(kInvalidData, "Invalid assignment target");
	}
	return fail(kUnsupported, "Assignment target type is not implemented");
}

bool Script::arithmetic() {
	Item target;
	uint32 value = 0;
	uint32 index = 0;
	uint32 oldValue = 0;
	bool present = false;
	if (!readItem(target) || !readValue(value) || !variableTarget(target, index, present))
		return false;
	if (!present)
		return true;
	_program.getVariable(index, oldValue);
	switch (_opcode) {
	case kOpAssign:
		break;
	case kOpAdd:
		value = oldValue + value;
		break;
	case kOpSubtract:
		value = oldValue - value;
		break;
	case kOpMultiply:
		value = oldValue * value;
		break;
	case kOpDivide:
		if (!value || (oldValue == 0x80000000U && value == 0xffffffffU))
			return fail(kInvalidData, "Invalid signed division");
		value = uint32(int32(oldValue) / int32(value));
		break;
	default:
		return fail(kUnsupported, "Arithmetic opcode is not implemented");
	}
	return _program.setVariable(index, value);
}

bool Script::equation(uint32 &pc, uint32 end, uint16 operation, bool &result, uint depth) {
	if (depth > 64 || pc > end)
		return fail(kInvalidData, "Invalid condition nesting or extent");
	while (pc < end && operation != 0x16) {
		uint16 token = 0;
		uint32 probe = pc;
		if (end - pc < 2 || !_program.readUint16(probe, token))
			return fail(kInvalidData, "Truncated condition");
		bool term = result;
		if (token == 0x15) {
			pc = probe;
			if (!equation(pc, end, operation, term, depth + 1))
				return false;
		} else {
			Item left;
			Item right;
			uint32 a = 0;
			uint32 b = 0;
			uint16 comparison = 0;
			if (end - pc < 14 || !_program.readItem(pc, left) ||
				!evaluateItem(left, a) || !_program.readUint16(pc, comparison) ||
				!_program.readItem(pc, right) || !evaluateItem(right, b))
				return fail(kInvalidData, "Invalid condition operands");
			switch (comparison) {
			case 0x28:
				term = a == b;
				break;
			case 0x29:
				term = a != b;
				break;
			case 0x2a:
				term = int32(a) < int32(b);
				break;
			case 0x2b:
				term = int32(a) > int32(b);
				break;
			default:
				return fail(kUnsupported, "Comparison is not implemented");
			}
		}
		// The native evaluator consumes both operands; it does not short-circuit.
		if (operation == 0x2d)
			result = result && term;
		else if (operation == 0x2e)
			result = result || term;
		else
			return fail(kInvalidData, "Invalid boolean operator");
		if (pc < end && (end - pc < 2 || !_program.readUint16(pc, operation)))
			return fail(kInvalidData, "Truncated boolean operator");
	}
	if (depth && operation != 0x16)
		return fail(kInvalidData, "Unclosed condition group");
	if (!depth && operation == 0x16)
		return fail(kInvalidData, "Unmatched condition group");
	return true;
}

bool Script::pushReturn(uint32 address, ReturnKind kind) {
	if (_returns.size() >= 1024)
		return fail(kInvalidData, "Script call nesting limit exceeded");
	ReturnPoint point;
	point.address = address;
	point.kind = kind;
	_returns.push_back(point);
	return true;
}

bool Script::jump(uint32 target) {
	if (!_program.contains(target, 2))
		return fail(kInvalidData, "Invalid script destination");
	_pc = target;
	return true;
}

void Script::finishBlock() {
	while (!_returns.empty()) {
		const ReturnPoint next = _returns.back();
		_returns.pop_back();
		// Zero can be a loop header, but denotes an absent continuation.
		if (next.address || next.kind == kLoop) {
			jump(next.address);
			return;
		}
	}
	_state = kFinished;
}

bool Script::conditional() {
	uint32 yes = 0;
	uint32 no = 0;
	uint32 next = 0;
	if (!_program.readUint32(_pc, yes) || !_program.readUint32(_pc, no) ||
		!_program.readUint32(_pc, next) || yes < _pc || !_program.contains(yes, 2))
		return fail(kInvalidData, "Invalid branch descriptor");
	bool result = true;
	uint32 expressionPC = _pc;
	if (!equation(expressionPC, yes, 0x2d, result, 0))
		return false;
	if (expressionPC != yes)
		return fail(kInvalidData, "Condition does not end at its true branch");
	const uint32 target = result ? yes : no;
	if (target) {
		const bool loop = _opcode == kOpWhile && result;
		return pushReturn(loop ? _instruction : next, loop ? kLoop : kContinue) && jump(target);
	}
	if (next)
		return jump(next);
	finishBlock();
	return true;
}

Script::State Script::step() {
	if (_state != kRunning)
		return _state;
	_instruction = _pc;
	_opcode = 0;
	if (!_program.readUint16(_pc, _opcode)) {
		fail(kInvalidData, "Truncated opcode");
		return _state;
	}
	uint32 target = 0;
	switch (_opcode) {
	case kOpContinue:
		break;
	case 0x49:
	case 0x4a:
	case 0x58:
	case 0x89:
	case 0x93:
		// These native slots evaluate one operand and otherwise do nothing.
		readValue(target);
		break;
	case kOpIf:
	case kOpWhile:
		conditional();
		break;
	case kOpAssign:
	case kOpAdd:
	case kOpSubtract:
	case kOpMultiply:
	case kOpDivide:
		arithmetic();
		break;
	case kOpJump:
		if (readValue(target)) {
			if (target)
				jump(target);
			else
				_state = kFinished;
		}
		break;
	case kOpCall:
	case 0x5b:
	case 0x5c:
		// All three opcodes share the native call handler.
		if (readValue(target) && target && pushReturn(_pc))
			jump(target);
		break;
	case kOpReturn:
		finishBlock();
		break;
	case kOpWait:
		_pc = _instruction;
		break;
	case kOpQuit:
		_returns.clear();
		_state = kFinished;
		break;
	case kOpServiceInterval:
		if (readValue(target))
			_serviceInterval = (target < 1 || target > 1000) ? 1 : target;
		break;
	case kOpPreloadResource:
		if (readValue(target))
			preloadResource(target);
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
		break;
	}
	return _state;
}

bool Script::preloadResource(uint32 resource) {
	if (!resource || resource >= 0x10000)
		return true;
	const uint32 started = _clock.ticks();
	bool loaded = true;
	if (_resources.hasResource(resource)) {
		Common::SeekableReadStream *stream = _resources.readResource(resource);
		loaded = stream != nullptr;
		delete stream;
	}
	_clock.exclude(started);
	return loaded || fail(kInvalidData, _resources.getError().c_str());
}

} // End of namespace Wiener

} // End of namespace VNM
