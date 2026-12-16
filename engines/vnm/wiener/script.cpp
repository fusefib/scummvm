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
#include "vnm/wiener/animation.h"
#include "vnm/wiener/clock.h"
#include "vnm/resource.h"
#include "vnm/wiener/sound.h"
#include "vnm/wiener/text.h"
#include "common/config-manager.h"

namespace VNM {

namespace Wiener {

Script::Script(Program &program, ResourceFile &resources, Clock &clock, Scene &scene, Sound &sound, AnimationPlayer &animations, Text &text)
	: _program(program), _resources(resources), _clock(clock), _scene(scene), _sound(sound),
	_animations(animations), _text(text), _lastResult(0), _pc(0), _instruction(0), _opcode(0),
	_state(kRunning), _serviceInterval(1), _closingView(false), _viewPC(0), _viewExit(0),
	_closeStarted(0), _viewItems(0), _viewItemCount(0), _cachedParameter(0), _transitionMode(1),
	_firstBackground(false) {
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

bool Script::arrayCapacity(uint32 base, uint32 &capacity) {
	if (base >= _program.variableCount() || _program.variableCount() - base < 3 ||
		!_program.getVariable(base, capacity) ||
		capacity > _program.variableCount() - base - 3)
		return fail(kInvalidData, "Invalid array extent");
	return true;
}

bool Script::arrayInfo(uint32 base, uint32 &count, uint32 &cursor) {
	uint32 capacity = 0;
	if (!arrayCapacity(base, capacity) ||
		!_program.getVariable(base + 1, count) ||
		!_program.getVariable(base + 2, cursor) ||
		count > capacity ||
		(count && cursor >= count))
		return fail(kInvalidData, "Invalid array state");
	return true;
}

bool Script::populateArray(bool append) {
	Item target;
	Item item;
	uint32 capacity = 0;
	uint32 count = 0;
	if (!readItem(target))
		return false;
	if (target.type == kItemArray) {
		if (!arrayCapacity(target.value, capacity))
			return false;
		if (append) {
			_program.getVariable(target.value + 1, count);
			if (count > capacity)
				return fail(kInvalidData, "Invalid array count");
		} else {
			_program.setVariable(target.value + 1, 0);
			_program.setVariable(target.value + 2, 0);
		}
	}
	while (readItem(item)) {
		if (item.type == 1)
			return true;
		uint32 value = 0;
		// Excess entries are still evaluated and consumed by the original.
		if (!evaluateItem(item, value))
			return false;
		if (count < capacity) {
			_program.setVariable(target.value + 3 + count++, value);
			_program.setVariable(target.value + 1, count);
		}
	}
	return false;
}

bool Script::removeArrayItems() {
	Item target;
	Item item;
	uint32 capacity = 0;
	uint32 count = 0;
	uint32 value = 0;
	if (!readItem(target))
		return false;
	const bool array = target.type == kItemArray;
	if (array) {
		if (!arrayCapacity(target.value, capacity))
			return false;
		_program.getVariable(target.value + 1, count);
		if (count > capacity)
			return fail(kInvalidData, "Invalid array count");
	}
	// The first removal value is evaluated before the cursor is reset.
	if (!readItem(item) || (item.type != 1 && !evaluateItem(item, value)))
		return false;
	if (array)
		_program.setVariable(target.value + 2, 0);
	while (item.type != 1) {
		for (uint32 i = 0; i < count; ++i) {
			uint32 entry = 0;
			_program.getVariable(target.value + 3 + i, entry);
			if (entry != value)
				continue;
			// Do not read beyond a full list to fill its now-unused tail.
			for (uint32 j = i; j < count && j + 1 < capacity; ++j) {
				_program.getVariable(target.value + 4 + j, entry);
				_program.setVariable(target.value + 3 + j, entry);
			}
			_program.setVariable(target.value + 1, --count);
			break;
		}
		if (!readItem(item) || (item.type != 1 && !evaluateItem(item, value)))
			return false;
	}
	return true;
}

bool Script::nextArray() {
	Item source;
	Item destination;
	uint32 count = 0;
	uint32 cursor = 0;
	uint32 value = 0;
	if (!readItem(source) || !readItem(destination))
		return false;
	if (source.type == kItemArray) {
		if (!arrayInfo(source.value, count, cursor))
			return false;
		if (count) {
			_program.getVariable(source.value + 3 + cursor, value);
			cursor = cursor + 1 == count ? 0 : cursor + 1;
			_program.setVariable(source.value + 2, cursor);
		}
	}
	if (destination.type == kItemVariable && !_program.setVariable(destination.value, value))
		return fail(kInvalidData, "Invalid array result target");
	return true;
}

int Script::findTable(uint32 id) const {
	for (uint i = 0; i < _tables.size(); ++i) {
		if (_tables[i].id == id)
			return i;
	}
	return -1;
}

bool Script::createTable() {
	uint32 id = 0;
	uint32 width = 0;
	uint32 height = 0;
	if (!readValue(id) || !readValue(width) || !readValue(height))
		return false;
	const int index = findTable(id);
	uint64 cells = uint64(width) * height;
	for (uint i = 0; i < _tables.size(); ++i) {
		if (int(i) != index)
			cells += _tables[i].cells.size();
	}
	// Bound script allocations without reproducing native size overflow.
	if (cells > 1048576 || (index < 0 && _tables.size() >= 256))
		return fail(kInvalidData, "Table storage limit exceeded");
	if (index < 0)
		_tables.push_back(Table());
	Table &table = _tables[index < 0 ? _tables.size() - 1 : index];
	table.id = id;
	table.width = width;
	table.height = height;
	table.cells.clear();
	table.cells.resize(width * height);
	_lastResult = width * height;
	return true;
}

bool Script::accessTable(bool write) {
	uint32 id = 0;
	uint32 x = 0;
	uint32 y = 0;
	uint32 value = 0;
	Item destination;
	if (!readValue(id) || !readValue(x) || !readValue(y) ||
		(write ? !readValue(value) : !readItem(destination)))
		return false;
	_lastResult = 0;
	const int index = findTable(id);
	if (index < 0)
		return true;
	Table &table = _tables[index];
	uint32 target = 0;
	if (!write) {
		bool present = false;
		if (destination.type != kItemVariable && destination.type != kItemArray)
			return true;
		if (!variableTarget(destination, target, present))
			return false;
		if (!present)
			return true;
		// A found table clears the destination even when the coordinates miss.
		_program.setVariable(target, 0);
	}
	if (x >= table.width || y >= table.height)
		return true;
	const uint32 cell = y * table.width + x;
	if (write)
		table.cells[cell] = value;
	else
		_program.setVariable(target, table.cells[cell]);
	_lastResult = 1;
	return true;
}

bool Script::evaluateItem(const Item &item, uint32 &value) {
	switch (item.type) {
	case kItemVariable:
		return _program.getVariable(item.value, value) || fail(kInvalidData, "Invalid variable index");
	case kItemArray: {
		uint32 count = 0;
		uint32 cursor = 0;
		if (!arrayInfo(item.value, count, cursor))
			return false;
		value = 0;
		return !count || _program.getVariable(item.value + 3 + cursor, value);
	}
	case kItemSystem:
		switch (item.value) {
		case 0x1c:
			value = _viewPC;
			return true;
		case 0x22:
			value = _cachedParameter;
			return true;
		case 0x96:
			value = _sound.isActive(0) || _sound.isActive(1) ||
				_sound.isActive(2) || _sound.isActive(3);
			return true;
		case 0xb0:
			value = _lastResult;
			return true;
		case 0xb6:
			value = _clock.elapsedTime();
			return true;
		case 0x10a:
			value = _animations.frameTicks();
			return true;
		default:
			return fail(kUnsupported, "System value is not implemented");
		}
	case kItemViewProperty:
		value = 0;
		for (uint i = _viewItemCount; i; --i) {
			uint32 pc = _viewItems + (i - 1) * 6;
			Item entry;
			if (!_program.readItem(pc, entry))
				return fail(kInvalidData, "Truncated view item table");
			if (entry.type == item.value) {
				value = entry.value;
				break;
			}
		}
		return true;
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
	if (item.type == kItemArray) {
		uint32 count = 0;
		uint32 cursor = 0;
		if (!arrayInfo(item.value, count, cursor))
			return false;
		present = count != 0;
		index = item.value + 3 + cursor;
		return true;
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
			case 0x2c: {
				term = false;
				if (left.type == kItemArray) {
					uint32 count = 0;
					uint32 cursor = 0;
					if (!arrayInfo(left.value, count, cursor))
						return false;
					for (uint32 i = 0; i < count; ++i) {
						_program.getVariable(left.value + 3 + i, a);
						if (a == b) {
							term = true;
							break;
						}
					}
				}
				break;
			}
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
		if (next.kind == kViewChange) {
			closeView();
			if (_state == kRunning)
				openView(next.address);
			return;
		}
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

bool Script::changeView() {
	if (_closingView)
		return fail(kUnsupported, "View changes from exit callbacks are not implemented");
	_returns.clear();
	_closeStarted = _clock.ticks();
	if (_viewPC && _viewExit) {
		_closingView = true;
		return pushReturn(_pc, kViewChange) && jump(_viewExit);
	}
	const uint32 operands = _pc;
	closeView();
	return _state == kRunning && openView(operands);
}

void Script::closeView() {
	if (!clearView())
		return;
	_viewPC = _viewExit = 0;
	_viewItemCount = 0;
	_closingView = false;
}

bool Script::openView(uint32 operands) {
	_pc = operands;
	uint32 address = 0;
	uint32 parameter = 0;
	Item item;
	if (!readValue(address))
		return false;
	if (!address) {
		_state = kFinished;
		return true;
	}
	if (!readItem(item))
		return false;
	_viewPC = address;
	if (!evaluateItem(item, parameter))
		return false;
	uint32 pc = address;
	uint16 flags = 0;
	uint16 count = 0;
	uint16 word = 0;
	uint32 ignored = 0;
	uint32 entry = 0;
	if (!_program.readUint16(pc, flags))
		return fail(kInvalidData, "Truncated view descriptor");
	if (flags & ~0x1f)
		return fail(kUnsupported, "View descriptor flags are not implemented");
	if (((flags & 1) && !_program.readUint16(pc, count)) ||
		((flags & 2) && !_program.readUint16(pc, word)) ||
		((flags & 4) && !_program.readUint32(pc, ignored)) ||
		((flags & 8) && !_program.readUint32(pc, entry)) ||
		((flags & 16) && !_program.readUint32(pc, _viewExit)) ||
		(count && !_program.contains(pc, uint32(count) * 6)))
		return fail(kInvalidData, "Truncated view fields");
	_viewItems = pc;
	_viewItemCount = count;
	_cachedParameter = parameter;
	_firstBackground = true;
	if (!entry) {
		_state = kFinished;
		return true;
	}
	return jump(entry);
}

bool Script::still(bool open) {
	uint32 address = 0;
	if (!readValue(address) || !address)
		return _state == kRunning;
	uint32 pc = address;
	uint32 callbacks[3] = {0, 0, 0};
	uint16 flags = 0;
	uint16 transparent = 0;
	Item fields[6];
	if (!_program.readUint16(pc, flags))
		return fail(kInvalidData, "Truncated window descriptor");
	if (flags & ~0x3ff)
		return fail(kUnsupported, "Window descriptor flags are not implemented");
	for (uint i = 0; i < 3; ++i) {
		if ((flags & (1 << i)) && !_program.readUint32(pc, callbacks[i]))
			return fail(kInvalidData, "Truncated window callback");
	}
	for (uint i = 0; i < 6; ++i) {
		fields[i].type = 8;
		fields[i].value = 0;
		if ((flags & (8 << i)) && !_program.readItem(pc, fields[i]))
			return fail(kInvalidData, "Truncated window item");
	}
	if ((flags & 0x200) && !_program.readUint16(pc, transparent))
		return fail(kInvalidData, "Truncated window transparency flag");
	const bool existed = _scene.hasWindow(address);
	uint32 callback = 0;
	if (open) {
		uint32 values[5];
		for (uint i = 0; i < 5; ++i) {
			if (!evaluateItem(fields[i], values[i]))
				return false;
		}
		if (transparent > 1)
			return fail(kUnsupported, "Window transparency values other than zero and one are not implemented");
		const bool background = values[1] == 255 && _firstBackground;
		if (background) {
			// Only the first background uses the cached view argument as its effect.
			values[4] = _cachedParameter | 0x00100000;
			if (!_transitionMode)
				values[4] &= 0xffffff00;
		}
		if (!_scene.openGraphic(address, uint16(values[0]), int16(values[2]), int16(values[3]),
				uint16(values[1]), values[4], !transparent, background))
			return fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
		if (background)
			_firstBackground = false;
		if (!existed)
			callback = callbacks[1];
	} else {
		uint32 effect = 0;
		if (!evaluateItem(fields[5], effect))
			return false;
		if (!_scene.closeGraphic(address, effect))
			return fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
		callback = callbacks[2];
	}
	return !callback || (pushReturn(_pc) && jump(callback));
}

Script::State Script::step() {
	if (_state != kRunning)
		return _state;
	// The native editor services audio/animation but does not dispatch script callbacks.
	if (_text.active())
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
	case kOpAppendArray:
	case kOpInitializeArray:
		populateArray(_opcode == kOpAppendArray);
		break;
	case kOpRemoveArrayItems:
		removeArrayItems();
		break;
	case kOpNextArray:
		nextArray();
		break;
	case kOpCreateTable:
		createTable();
		break;
	case kOpDeleteTable:
		if (readValue(target)) {
			const int index = findTable(target);
			_lastResult = index < 0 ? 0 : _tables[index].cells.size();
			if (index >= 0)
				_tables.remove_at(index);
		}
		break;
	case kOpWriteTable:
	case kOpReadTable:
		accessTable(_opcode == kOpWriteTable);
		break;
	case kOpRewindArray:
	case kOpEmptyArray: {
		Item item;
		uint32 capacity = 0;
		if (readItem(item) && item.type == kItemArray && arrayCapacity(item.value, capacity)) {
			if (_opcode == kOpEmptyArray)
				_program.setVariable(item.value + 1, 0);
			_program.setVariable(item.value + 2, 0);
		}
		break;
	}
	case kOpGotoView:
		changeView();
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
		_closeStarted = _clock.ticks();
		if (clearView())
			_state = kFinished;
		break;
	case kOpServiceInterval:
		if (readValue(target))
			_serviceInterval = (target < 1 || target > 1000) ? 1 : target;
		break;
	case kOpOffScreen:
		if (!_scene.offScreen())
			fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
		break;
	case kOpOnScreen:
		if (readValue(target) && !_scene.onScreen(target))
			fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
		break;
	case kOpOpenStill:
	case kOpCloseStill:
		still(_opcode == kOpOpenStill);
		break;
	case kOpOpenGraphic: {
		uint32 values[6];
		for (uint i = 0; i < 6; ++i) {
			if (!readValue(values[i]))
				return _state;
		}
		if (!_scene.openGraphic(values[0] + 1000000000U, uint16(values[1]), int16(values[2]), int16(values[3]), uint16(values[4]), values[5]))
			fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
		break;
	}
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
				return _state;
			}
		}
		Common::String text;
		byte character = 0;
		do {
			if (!_program.readByte(pc, character)) {
				fail(kInvalidData, "Unterminated text descriptor");
				return _state;
			}
			if (character)
				text += char(character);
		} while (character);
		if (!text.empty() && !_text.open(target, text, font ? uint16(font) : fields[0],
			int16(fields[1]), int16(fields[2]), byte(fields[3]), effect))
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
				return _state;
		}
		_lastResult = 0;
		if (!_text.begin(values[0], uint16(values[1]), int16(values[2]), int16(values[3]), byte(values[4]), uint16(values[5])))
			fail(_text.unsupported() ? kUnsupported : kInvalidData, _text.getError().c_str());
		break;
	}
	case kOpShowGString: {
		uint32 values[6];
		for (uint i = 0; i < 6; ++i) {
			if (!readValue(values[i]))
				return _state;
		}
		if (!_text.show(values[0], uint16(values[1]), int16(values[2]), int16(values[3]), byte(values[4]), values[5]))
			fail(_text.unsupported() ? kUnsupported : kInvalidData, _text.getError().c_str());
		break;
	}
	case kOpShowNumber: {
		uint32 values[7];
		for (uint i = 0; i < 7; ++i) {
			if (!readValue(values[i]))
				return _state;
		}
		if (!_text.showNumber(values[0], uint16(values[3]), int16(values[1]), int16(values[2]), byte(values[5]), int32(values[4]), values[6]))
			fail(_text.unsupported() ? kUnsupported : kInvalidData, _text.getError().c_str());
		break;
	}
	case kOpCloseGraphic: {
		uint32 effect = 0;
		if (readValue(target) && readValue(effect) && !_scene.closeGraphic(target + 1000000000U, effect))
			fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
		break;
	}
	case kOpSetVolume2:
	case kOpSetVolume0:
	case kOpSetVolume1:
	case kOpSetVolume3:
		if (readValue(target))
			_sound.setVolume(_opcode == kOpSetVolume2 ? 2 :
					_opcode == kOpSetVolume0 ? 0 :
					_opcode == kOpSetVolume1 ? 1 : 3, target);
		break;
	case kOpTransitionMode:
		if (readValue(target))
			_transitionMode = target;
		break;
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
	case kOpPlaySound0:
	case kOpPlaySound0Alias:
	case kOpPlaySound1:
	case kOpPlaySound2:
		if (readValue(target) && !_sound.play(target,
			_opcode == kOpPlaySound1 ? 1 : _opcode == kOpPlaySound2 ? 2 : 0))
			fail(_sound.unsupported() ? kUnsupported : kInvalidData, _sound.getError().c_str());
		break;
	case kOpWaitSound1:
	case kOpWaitSound2:
		if (_sound.isActive(_opcode == kOpWaitSound1 ? 1 : 2))
			_pc = _instruction;
		break;
	case kOpStopSound0:
	case kOpStopSound0Alias:
	case kOpStopSound1:
	case kOpStopSound2:
		_sound.stop(_opcode == kOpStopSound1 ? 1 : _opcode == kOpStopSound2 ? 2 : 0);
		break;
	case kOpPreloadResource:
		if (readValue(target))
			preloadResource(target);
		break;
	case kOpCheckAnimation:
		if (readValue(target))
			_lastResult = _animations.isActive(target);
		break;
	case kOpLatenessLimit:
		if (readValue(target))
			_animations.setLatenessLimit(target);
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

bool Script::clearView() {
	if (!_scene.finishBatch())
		return fail(kInvalidData, _scene.getError().c_str());
	if (!_animations.clear())
		return fail(kInvalidData, _animations.getError().c_str());
	_sound.stop(0);
	// Closing records must not erase their already-presented pixels.
	_scene.clear();
	_clock.exclude(_closeStarted);
	return true;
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
