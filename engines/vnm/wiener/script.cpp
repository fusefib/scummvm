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
#include "vnm/indian/saves.h"
#include "vnm/wiener/animation.h"
#include "vnm/wiener/clock.h"
#include "vnm/resource.h"
#include "vnm/wiener/sound.h"
#include "vnm/wiener/text.h"
#include "vnm/wiener/options.h"
#include "common/config-manager.h"

namespace VNM {

namespace Wiener {

Script::Script(GameId game, Program &program, ResourceFile &resources, Clock &clock, Scene &scene,
		Sound &sound, AnimationPlayer &animations, Text &text, uint quizTimeoutPercent)
	: _game(game), _program(program), _resources(resources), _clock(clock), _scene(scene), _sound(sound),
	_animations(animations), _text(text), _lastResult(0), _pc(0), _instruction(0),
	_opcode(0), _state(kRunning),
	_mouse(0, 0), _selectedHotspot(0), _capturedHotspot(0),
	_refreshHotspots(false), _lockCapture(false), _leftDown(false),
	_queuedInputCount(0), _removedInputCount(0), _serviceInterval(1),
	_inEvent(false), _closingView(false), _viewPC(0), _viewExit(0),
	_closeStarted(0), _viewItems(0), _viewItemCount(0), _cachedParameter(0),
	_transitionMode(1), _firstBackground(false), _keySequence(0), _keyboardArray(0),
	_lastKey(0), _keyModifiers(0), _bonusChoiceX(0), _quizTimeoutPercent(quizTimeoutPercent) {
	for (uint i = 0; i < ARRAYSIZE(_inputFlags); ++i)
		_inputFlags[i] = 0;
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
			if (source.value != _keyboardArray)
				cursor = cursor + 1 == count ? 0 : cursor + 1;
			else if (value && cursor + 1 < count)
				++cursor;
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
		case 0x1e:
			value = _selectedHotspot;
			return true;
		case 0x1f:
			value = _capturedHotspot;
			return true;
		case 0x22:
			value = _cachedParameter;
			return true;
		case 0x23:
			value = int32(_mouse.x);
			return true;
		case 0x24:
			value = int32(_mouse.y);
			return true;
		case 0x96:
			value = _sound.isActive(0) || _sound.isActive(1) ||
				_sound.isActive(2) || _sound.isActive(3);
			return true;
		case 0xa7:
			value = _lastKey;
			_lastKey = 0;
			return true;
		case 0xb0:
			value = _lastResult;
			return true;
		case 0xb6:
			value = _clock.elapsedTime();
			return true;
		case 0xbf:
		case 0xc0:
		case 0xc1:
		case 0xc2:
			value = _inputFlags[item.value - 0xbf];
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
		if (_quizTimeoutPercent != 100)
			value = quizTimeoutDuration(value);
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
		if (next.kind == kEvent)
			_inEvent = false;
		// Zero can be a loop header, but denotes an absent continuation.
		if (next.address || next.kind == kLoop || next.kind == kEvent) {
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
	for (uint i = 0; i < _hotspots.size();) {
		if (_hotspots[i].owner == _viewPC)
			removeHotspot(i);
		else
			++i;
	}
	for (uint i = 0; i < _keys.size();) {
		if (_keys[i].owner == _viewPC)
			_keys.remove_at(i);
		else
			++i;
	}
	for (uint i = 0; i < _events.size();) {
		if (_events[i].owner == _viewPC)
			removeEvent(i);
		else
			++i;
	}
	if (!clearView())
		return;
	_viewPC = _viewExit = 0;
	_viewItemCount = 0;
	_closingView = false;
}

bool Script::openView(uint32 operands) {
	_pc = operands;
	_inEvent = false;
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
	_lockCapture = _refreshHotspots = true;
	if (!entry) {
		_state = kFinished;
		return true;
	}
	return jump(entry);
}

int16 Script::graphicX(int16 x) const {
	// Windows draws the 600-pixel warranty at x=0. Center the artwork and
	// both button states together so their window-based hotspots follow.
	return _game == kGameWiener && _viewPC == 0x3ecf0 ? x + (640 - 600) / 2 : x;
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
		if (!_scene.openGraphic(address, uint16(values[0]), graphicX(int16(values[2])), int16(values[3]),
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

bool Script::registerKey() {
	const uint32 descriptor = _pc;
	uint32 handler = 0;
	uint32 next = 0;
	uint32 key = 0;
	Item item;
	if (!_program.readUint32(_pc, handler) || !_program.readUint32(_pc, next) || !readItem(item))
		return fail(kInvalidData, "Truncated key registration");
	if (!evaluateItem(item, key))
		return false;
	uint i = 0;
	for (; i < _keys.size(); ++i) {
		uint32 pc = _keys[i].descriptor + 8;
		uint32 existing = 0;
		if (!_program.readItem(pc, item) || !evaluateItem(item, existing))
			return fail(kInvalidData, "Invalid registered key");
		if (key == existing) {
			_keys[i].descriptor = descriptor;
			_keys[i].owner = _opcode == kOpLocalKey ? _viewPC : 0;
			return jump(next);
		}
		if (key < existing)
			break;
	}
	KeyHandler entry;
	entry.descriptor = descriptor;
	entry.owner = _opcode == kOpLocalKey ? _viewPC : 0;
	_keys.insert_at(i, entry);
	return jump(next);
}

bool Script::removeKey() {
	uint32 target = 0;
	if (!readValue(target))
		return false;
	for (uint i = 0; i < _keys.size(); ++i) {
		uint32 pc = _keys[i].descriptor + 8;
		uint32 key = 0;
		Item item;
		if (!_program.readItem(pc, item) || !evaluateItem(item, key))
			return fail(kInvalidData, "Invalid registered key");
		if (key == target) {
			_keys.remove_at(i);
			break;
		}
	}
	return true;
}

int Script::findHotspot(uint32 address) const {
	for (uint i = 0; i < _hotspots.size(); ++i) {
		if (_hotspots[i].address == address)
			return i;
	}
	return -1;
}

void Script::removeHotspot(uint index) {
	const uint32 address = _hotspots[index].address;
	// Do not retain the original's dangling captured/selected node pointers.
	if (_capturedHotspot == address)
		_capturedHotspot = 0;
	if (_selectedHotspot == address)
		_selectedHotspot = 0;
	_hotspots.remove_at(index);
	_refreshHotspots = true;
}

bool Script::registerHotspot() {
	uint32 address = 0;
	if (!readValue(address) || !address)
		return _state == kRunning;
	uint32 pc = address;
	uint32 callbacks[9] = {0};
	uint16 flags = 0;
	uint16 count = 0;
	if (!_program.readUint16(pc, flags))
		return fail(kInvalidData, "Truncated hotspot descriptor");
	if (flags & ~0x1fff)
		return fail(kUnsupported, "Hotspot descriptor flags are not implemented");
	for (uint i = 0; i < 9; ++i) {
		if ((flags & (1 << i)) && !_program.readUint32(pc, callbacks[i]))
			return fail(kInvalidData, "Truncated hotspot callback");
		if (i && callbacks[i] && !_program.contains(callbacks[i], 2))
			return fail(kInvalidData, "Invalid hotspot callback");
	}
	Item fields[3];
	uint32 values[3] = {0};
	for (uint i = 0; i < 3; ++i) {
		fields[i].type = 8;
		fields[i].value = 0;
		if ((flags & (0x200 << i)) && !_program.readItem(pc, fields[i]))
			return fail(kInvalidData, "Truncated hotspot item");
		if (i < 2 && !evaluateItem(fields[i], values[i]))
			return false;
	}
	// Slot 5 is retained but not dispatched by the original mouse service.
	if (values[1] || callbacks[3] || callbacks[4])
		return fail(kUnsupported, "Custom hotspot cursor or auxiliary callback is not implemented");
	if (((flags & 0x1000) && !_program.readUint16(pc, count)) ||
		(count && !_program.contains(pc, uint32(count) * 24)))
		return fail(kInvalidData, "Truncated hotspot rectangles");
	Hotspot hotspot;
	hotspot.address = address;
	hotspot.owner = _opcode == kOpLocalHotspot ? _viewPC : 0;
	hotspot.priority = uint16(values[0]);
	hotspot.inside = false;
	hotspot.enter = callbacks[1];
	hotspot.leave = callbacks[2];
	hotspot.down = callbacks[6];
	hotspot.up = callbacks[7];
	hotspot.alternate = callbacks[8];
	for (uint i = 0; i < count; ++i) {
		uint32 bounds[4];
		for (uint j = 0; j < 4; ++j) {
			Item item;
			if (!_program.readItem(pc, item))
				return fail(kInvalidData, "Truncated hotspot rectangle");
			if (!evaluateItem(item, bounds[j]))
				return false;
		}
		HotRect rect;
		rect.left = uint16(bounds[0]);
		rect.top = uint16(bounds[1]);
		rect.right = uint16(bounds[0] + bounds[2]);
		rect.bottom = uint16(bounds[1] + bounds[3]);
		hotspot.rects.push_back(rect);
	}
	if (fields[2].type && !evaluateItem(fields[2], values[2]))
		return false;
	int32 left;
	int32 top;
	int32 right;
	int32 bottom;
	if (values[2] && _scene.windowBounds(values[2], left, top, right, bottom)) {
		HotRect rect;
		rect.left = uint16(left);
		rect.top = uint16(top);
		rect.right = uint16(right);
		rect.bottom = uint16(bottom);
		hotspot.rects.insert_at(0, rect);
	}
	const int previous = findHotspot(address);
	if (previous >= 0)
		_hotspots.remove_at(previous);
	uint index = 0;
	while (index < _hotspots.size() && _hotspots[index].priority < values[0])
		++index;
	_hotspots.insert_at(index, hotspot);
	_refreshHotspots = true;
	return true;
}

void Script::queueMouseCallback(uint32 handler, uint32 owner) {
	if (!handler)
		return;
	Event event;
	event.handler = handler;
	event.owner = owner;
	event.time = 0;
	event.kind = 0;
	event.priority = 127;
	addEvent(event);
}

void Script::processMouse() {
	Common::Event input;
	input.type = Common::EVENT_INVALID;
	if (!_mouseEvents.empty()) {
		input = _mouseEvents.pop();
		if (_mouse != input.mouse) {
			_mouse = input.mouse;
			_refreshHotspots = true;
		}
	}
	uint32 owner = 0;
	if (_refreshHotspots) {
		uint32 selected = 0;
		uint priority = 65536;
		for (uint i = 0; i < _hotspots.size(); ++i) {
			Hotspot &hotspot = _hotspots[i];
			bool inside = false;
			for (uint j = 0; j < hotspot.rects.size() && !inside; ++j) {
				const HotRect &rect = hotspot.rects[j];
				inside = rect.left != rect.right && rect.top != rect.bottom &&
					_mouse.x >= rect.left && _mouse.x <= rect.right &&
					_mouse.y >= rect.top && _mouse.y <= rect.bottom;
			}
			// Selection uses inclusive bounds and the last equal-priority match.
			if (inside && hotspot.priority <= priority) {
				selected = hotspot.address;
				owner = hotspot.owner;
				priority = hotspot.priority;
			}
			if (inside != hotspot.inside && (!_lockCapture || !_capturedHotspot || _capturedHotspot == hotspot.address)) {
				hotspot.inside = inside;
				queueMouseCallback(inside ? hotspot.enter : hotspot.leave, hotspot.owner);
			}
		}
		if (_capturedHotspot) {
			if (!_lockCapture)
				selected = _capturedHotspot;
			else if (selected != _capturedHotspot)
				selected = 0;
		}
		_selectedHotspot = selected;
		_refreshHotspots = false;
	}
	int index = -1;
	// Button events use this poll's hit-test owner, not the captured node's owner.
	if (input.type == Common::EVENT_LBUTTONDOWN && !_leftDown) {
		_leftDown = true;
		index = findHotspot(_selectedHotspot);
		if (index >= 0) {
			_capturedHotspot = _selectedHotspot;
			queueMouseCallback(_hotspots[index].down, owner);
		}
	} else if (input.type == Common::EVENT_LBUTTONUP && _leftDown) {
		_leftDown = false;
		index = findHotspot(_capturedHotspot);
		if (index >= 0)
			queueMouseCallback(_hotspots[index].up, owner);
		_capturedHotspot = 0;
		if (_lockCapture)
			_refreshHotspots = true;
	} else if (input.type == Common::EVENT_RBUTTONDOWN || input.type == Common::EVENT_MBUTTONDOWN) {
		index = findHotspot(_selectedHotspot);
		if (index >= 0)
			queueMouseCallback(_hotspots[index].alternate, owner);
	}
}

void Script::addEvent(Event event) {
	if (event.kind == 0)
		event.time = _queuedInputCount++;
	uint i = 0;
	for (; i < _events.size(); ++i) {
		const Event &other = _events[i];
		// The original insertion rule compares all three fields together.
		if (event.kind <= other.kind && event.priority <= other.priority && int32(event.time) < int32(other.time))
			break;
	}
	_events.insert_at(i, event);
}

void Script::removeEvent(uint index) {
	if (_events[index].kind == 0) {
		++_removedInputCount;
		if (--_queuedInputCount == 0)
			_removedInputCount = 0;
	}
	_events.remove_at(index);
}

bool Script::scheduleTimer() {
	uint32 handler = 0;
	uint32 next = 0;
	uint32 delay = 0;
	if (!_program.readUint32(_pc, handler) || !_program.readUint32(_pc, next) || !readValue(delay))
		return fail(kInvalidData, "Truncated timer registration");
	uint32 pc = handler;
	uint16 opcode = 0;
	if (!_program.readUint16(pc, opcode))
		return fail(kInvalidData, "Invalid timer handler");
	if (opcode == kOpCall) {
		Item target;
		if (!_program.readItem(pc, target) || !evaluateItem(target, handler))
			return fail(kInvalidData, "Invalid timer call target");
	}
	const uint32 time = _clock.eventTime() + delay / 17;
	const uint32 owner = _opcode == kOpLocalTimer ? _viewPC : 0;
	for (uint i = 0; i < _events.size(); ++i) {
		if (_events[i].kind == 1 && _events[i].handler == handler) {
			_events[i].time = time;
			_events[i].owner = owner;
			return jump(next);
		}
	}
	Event event;
	event.handler = handler;
	event.owner = owner;
	event.time = time;
	event.kind = 1;
	event.priority = 128;
	addEvent(event);
	return jump(next);
}

void Script::processKey(byte key) {
	static const char sequence[] = "HATMANDIRTNAP";
	if (_keySequence >= sizeof(sequence) - 1)
		return;
	if (key == sequence[_keySequence]) {
		++_keySequence;
		if (_keySequence == 6)
			_inputFlags[3] = 123;
		if (_keySequence == 13)
			_inputFlags[2] = 123;
	} else {
		_keySequence = _keySequence > 6 ? 6 : 0;
		if (key == sequence[_keySequence])
			++_keySequence;
	}
}

bool Script::bufferKey(uint32 key) {
	if (!_keyboardArray)
		return true;
	uint32 capacity = 0;
	uint32 count = 0;
	uint32 cursor = 0;
	if (!arrayCapacity(_keyboardArray, capacity) || !arrayInfo(_keyboardArray, count, cursor))
		return false;
	if (capacity < 2)
		return true;
	if (!count) {
		count = 1;
		cursor = 0;
	} else if (count == capacity) {
		// Keep a bounded count instead of the original overflow's absolute index.
		for (uint32 i = 1; i < count; ++i) {
			uint32 value = 0;
			_program.getVariable(_keyboardArray + 3 + i, value);
			_program.setVariable(_keyboardArray + 2 + i, value);
		}
		--count;
		if (cursor)
			--cursor;
	}
	_program.setVariable(_keyboardArray + 2 + count, key);
	_program.setVariable(_keyboardArray + 3 + count, 0);
	_program.setVariable(_keyboardArray + 1, count + 1);
	_program.setVariable(_keyboardArray + 2, cursor);
	return true;
}

uint32 Script::encodeKey(const Common::Event &event) {
	uint16 modifier = 0;
	switch (event.kbd.keycode) {
	case Common::KEYCODE_LSHIFT:
		modifier = 2;
		break;
	case Common::KEYCODE_RSHIFT:
		modifier = 4;
		break;
	case Common::KEYCODE_LCTRL:
		modifier = 8;
		break;
	case Common::KEYCODE_RCTRL:
		modifier = 16;
		break;
	case Common::KEYCODE_LALT:
		modifier = 32;
		break;
	case Common::KEYCODE_RALT:
		modifier = 64;
		break;
	default:
		break;
	}
	if (event.type == Common::EVENT_KEYUP)
		_keyModifiers &= ~modifier;
	else
		_keyModifiers |= modifier;
	// Aggregate flags recover missing transitions, but cannot identify a side.
	const byte flags[] = {Common::KBD_SHIFT, Common::KBD_CTRL, Common::KBD_ALT};
	for (uint i = 0; i < ARRAYSIZE(flags); ++i) {
		const uint16 left = 2 << (i * 2);
		const uint16 both = left | (left << 1);
		if (!(event.kbd.flags & flags[i]))
			_keyModifiers &= ~both;
		else if (!(_keyModifiers & both))
			_keyModifiers |= left;
	}
	if (event.type != Common::EVENT_KEYDOWN || modifier)
		return 0;
	uint character = event.kbd.ascii;
	switch (event.kbd.keycode) {
	case Common::KEYCODE_BACKSPACE:
		character = 8;
		break;
	case Common::KEYCODE_TAB:
		character = 9;
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		character = 13;
		break;
	case Common::KEYCODE_ESCAPE:
		character = 27;
		break;
	case Common::KEYCODE_PAGEUP:
		character = 11;
		break;
	case Common::KEYCODE_PAGEDOWN:
		character = 12;
		break;
	case Common::KEYCODE_END:
		character = 4;
		break;
	case Common::KEYCODE_HOME:
		character = 1;
		break;
	case Common::KEYCODE_LEFT:
		character = 28;
		break;
	case Common::KEYCODE_UP:
		character = 30;
		break;
	case Common::KEYCODE_RIGHT:
		character = 29;
		break;
	case Common::KEYCODE_DOWN:
		character = 31;
		break;
	case Common::KEYCODE_INSERT:
		character = 5;
		break;
	case Common::KEYCODE_DELETE:
		character = 127;
		break;
	default:
		break;
	}
	// The native translator emits one byte, not Unicode or function-key codes.
	return character && character <= 255 ? (uint32(_keyModifiers) << 16) | character : 0;
}

void Script::handleEvent(const Common::Event &input) {
	if (_state != kRunning)
		return;
	// Native key consumers request fresh key-downs, not repeat events.
	if (input.type == Common::EVENT_KEYDOWN && input.kbdRepeat)
		return;
	uint32 key = 0;
	if (input.type == Common::EVENT_KEYDOWN || input.type == Common::EVENT_KEYUP) {
		key = encodeKey(input);
		// In gameplay only the mapped menu action opens the GNC Space panel.
		// In the name editor Space is an ordinary character.
		if (_game == kGameWiener && key == ' ' && !_text.active())
			return;
	} else if (_game == kGameWiener && input.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START &&
			input.customType == kActionGameMenu && !_text.active()) {
		key = ' ';
	} else if (_game == kGameWiener && input.type == Common::EVENT_LBUTTONDOWN && !_capturedHotspot) {
		const QuizInput phase = quizInput();
		key = quizKeyAt(phase, input.mouse);
		// The solo buzzer loop and the following answer loop read the same
		// queue. Put Q ahead of the clicked digit for the first loop.
		if (phase == kBuzzerInput && key >= '1' && key <= '4' && !bufferKey('q'))
			return;
	}
	// The native recognizer and key latch also see the modal editor's keys.
	if (key) {
		_lastKey = key;
		if (_game == kGameWiener)
			processKey(byte(key));
	}
	if (_text.active()) {
		if (!key)
			return;
		if (!_text.handleKey(byte(key)))
			fail(_text.unsupported() ? kUnsupported : kInvalidData, _text.getError().c_str());
		else if (!_text.active())
			_lastResult = _text.result();
		return;
	}
	switch (input.type) {
	case Common::EVENT_LBUTTONDOWN:
		if (key)
			break;
		// fall through
	case Common::EVENT_MOUSEMOVE:
	case Common::EVENT_LBUTTONUP:
	case Common::EVENT_RBUTTONDOWN:
	case Common::EVENT_RBUTTONUP:
	case Common::EVENT_MBUTTONDOWN:
	case Common::EVENT_MBUTTONUP:
		_mouseEvents.push(input);
		return;
	default:
		break;
	}
	if (!key || (_keys.empty() && !_keyboardArray))
		return;
	if (!bufferKey(key))
		return;
	for (uint i = 0; i < _keys.size(); ++i) {
		uint32 pc = _keys[i].descriptor + 8;
		uint32 registered = 0;
		Item item;
		if (!_program.readItem(pc, item) || !evaluateItem(item, registered)) {
			fail(kInvalidData, "Invalid registered key");
			return;
		}
		if (registered != key)
			continue;
		Event event;
		pc = _keys[i].descriptor;
		if (!_program.readUint32(pc, event.handler)) {
			fail(kInvalidData, "Truncated key handler");
			return;
		}
		if (!event.handler)
			continue;
		event.owner = _keys[i].owner;
		event.kind = 0;
		event.priority = 126;
		event.time = 0;
		addEvent(event);
	}
}

bool Script::dispatchEvent() {
	if (_inEvent)
		return true;
	processMouse();
	for (uint i = 0; i < _events.size(); ++i) {
		const Event event = _events[i];
		const uint32 ready = event.kind == 0 ? _removedInputCount : _clock.eventTime();
		if (int32(event.time) > int32(ready))
			continue;
		removeEvent(i);
		if (!event.handler)
			return true;
		_inEvent = true;
		return pushReturn(_pc, kEvent) && jump(event.handler);
	}
	return true;
}

bool Script::isIndianStartupOpcode() const {
	// The Windows interpreters assign different services to some opcode
	// numbers. Share only the instructions traced through Indian's startup.
	switch (_opcode) {
	case kOpIf:
	case kOpAssign:
	case kOpInitializeArray:
	case kOpRewindArray:
	case kOpNextArray:
	case kOpLocalHotspot:
	case kOpGotoView:
	case kOpReturn:
	case kOpWait:
	case kOpQuit:
	case kOpOffScreen:
	case kOpOnScreen:
	case kOpOpenStill:
	case 0x5b: // Call
	case kOpGlobalKey:
	case kOpOpenGraphic:
	case kOpPreloadResource:
	case kOpStopSound2:
	case kOpStopSound0:
	case kOpQuerySaveSlot:
		return true;
	default:
		return false;
	}
}

Script::State Script::step() {
	if (_state != kRunning)
		return _state;
	// The native editor services audio/animation but does not dispatch script callbacks.
	if (_text.active())
		return _state;
	if (!dispatchEvent())
		return _state;
	_instruction = _pc;
	_opcode = 0;
	if (!_program.readUint16(_pc, _opcode)) {
		fail(kInvalidData, "Truncated opcode");
		return _state;
	}
	if (_game == kGameIndian && !isIndianStartupOpcode()) {
		fail(kUnsupported, "Opcode service is not implemented for Indian");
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
	case kOpSetInputFlag0:
	case kOpSetInputFlag1:
	case kOpSetInputFlag2:
	case kOpSetInputFlag3:
		if (readValue(target))
			_inputFlags[_opcode - kOpSetInputFlag0] = target;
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
		_keys.clear();
		_hotspots.clear();
		_mouseEvents.clear();
		_selectedHotspot = _capturedHotspot = 0;
		_events.clear();
		_queuedInputCount = _removedInputCount = 0;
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
	case kOpLocalKey:
	case kOpGlobalKey:
		registerKey();
		break;
	case kOpRemoveAllKeys:
		_keys.clear();
		break;
	case kOpRemoveKey:
		removeKey();
		break;
	case kOpKeyboardArray: {
		Item item;
		if (readItem(item))
			_keyboardArray = item.type == kItemArray ? item.value : 0;
		break;
	}
	case kOpLockCapture:
		_lockCapture = true;
		break;
	case kOpUnlockCapture:
		_lockCapture = false;
		_refreshHotspots = true;
		break;
	case kOpLocalHotspot:
	case kOpGlobalHotspot:
		registerHotspot();
		break;
	case kOpRemoveHotspot:
		if (readValue(target)) {
			const int index = findHotspot(target);
			if (index >= 0)
				removeHotspot(index);
		}
		break;
	case kOpLocalTimer:
	case kOpGlobalTimer:
		scheduleTimer();
		break;
	case kOpRemoveTimer:
	case kOpRemoveLocalTimers:
	case kOpRemoveAllTimers:
		if (_opcode == kOpRemoveTimer && !readValue(target))
			break;
		for (uint i = 0; i < _events.size();) {
			if (_events[i].kind == 1 &&
				(_opcode == kOpRemoveAllTimers ||
				 (_opcode == kOpRemoveLocalTimers && _events[i].owner == _viewPC) ||
				 (_opcode == kOpRemoveTimer && _events[i].handler == target))) {
				removeEvent(i);
				if (_opcode == kOpRemoveTimer)
					break;
			} else {
				++i;
			}
		}
		break;
	case kOpOpenGraphic: {
		uint32 values[6];
		for (uint i = 0; i < 6; ++i) {
			if (!readValue(values[i]))
				return _state;
		}
		if (!_scene.openGraphic(values[0] + 1000000000U, uint16(values[1]), graphicX(int16(values[2])), int16(values[3]), uint16(values[4]), values[5]))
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
		if (!_program.readString(pc, text)) {
			fail(kInvalidData, "Unterminated text descriptor");
			return _state;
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
		// Indian stops channel pairs with 0x8D (2, 3) and 0xF2 (0, 1).
		if (_game == kGameIndian)
			_sound.stop(_opcode == kOpStopSound2 ? 3 : 1);
		break;
	case kOpPreloadResource:
		if (readValue(target))
			preloadResource(target);
		break;
	case kOpQuerySaveSlot:
		if (readValue(target)) {
			const uint32 started = _clock.ticks();
			// Wiener has the same opcode, but its Windows file query always returns zero.
			_lastResult = _game == kGameIndian &&
					Indian::readSaveSlot(uint16(target), _program.saveSignature(), _saveSlotName);
			_clock.exclude(started);
		}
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
