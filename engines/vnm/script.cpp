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
#include "vnm/sound.h"
#include "vnm/wiener/animation.h"
#include "vnm/wiener/text.h"
#include "common/archive.h"
#include "common/debug.h"

namespace VNM {

// All four retail interpreters offset explicit graphic IDs in the 32-bit window list.
static const uint32 kExplicitGraphicIdBase = 1000000000U;

Script::Script(GameId game, Program &program, ResourceFile &resources, Clock &clock, Scene &scene,
		Sound &sound, Wiener::AnimationPlayer &animations, Wiener::Text &text, uint quizTimeoutPercent,
		OrpheoEdition edition, Orpheo::SoundEvents *soundEvents)
	: _game(game), _orpheoEdition(edition), _soundEvents(soundEvents),
	_orpheoDemoFlag(edition == kOrpheoMac && SearchMan.hasFile("demo")), _orpheoMenuUpdate(0),
	_program(program), _resources(resources), _clock(clock), _scene(scene), _sound(sound),
	_animations(animations), _text(text), _lastResult(0), _saveTag(0), _slotFont(nullptr, DisposeAfterUse::NO),
	_slotCaret(-1), _slotEditStarted(0),
	_pc(0), _instruction(0),
	_opcode(0), _state(kRunning), _pendingOrpheoPacket(-1), _orpheoReadFailed(false),
	_mouse(0, 0), _selectedHotspot(0), _capturedHotspot(0),
	_refreshHotspots(false), _lockCapture(false), _leftDown(false),
	_indianCursor(scene), _orpheoCursor(scene, edition == kOrpheoMac),
	_orpheoMovie(scene, sound, clock), _movieStarted(0), _afterVideo(0), _orpheoRandomSeed(1),
	_movies(resources, scene, sound, clock), _waitingMovie(0), _indianRandomSeed(0x5555),
	_defaultCursor(0), _busyCursor(0), _soundCursor(0), _outsideCursor(0), _mouseSuspendDepth(0),
	_soundWaitOpcode(0), _soundWaitStarted(0), _pendingSpeech(),
	_queuedInputCount(0), _removedInputCount(0), _serviceInterval(1),
	_eventLockDepth(0), _delayUntil(0), _viewPC(0), _view(),
	_closeStarted(0), _cachedParameter(0),
	_transitionMode(1), _firstBackground(false), _navigation(false), _keySequence(0), _keyboardArray(0),
	_lastKey(0), _keyModifiers(0), _bonusChoiceX(0), _skipQuizIntro(false), _quizTimeoutPercent(quizTimeoutPercent) {
	for (uint i = 0; i < ARRAYSIZE(_inputFlags); ++i)
		_inputFlags[i] = 0;
	if (_game == kGameIndian) {
		_indianCursor.set(0);
		_sound.setIndianVolume(80);
	}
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
	if (!resizeTable(id, width, height))
		return fail(kInvalidData, "Table storage limit exceeded");
	_lastResult = width * height;
	return true;
}

bool Script::resizeTable(uint32 id, uint32 width, uint32 height) {
	const int index = findTable(id);
	uint64 cells = uint64(width) * height;
	for (uint i = 0; i < _tables.size(); ++i) {
		if (int(i) != index)
			cells += _tables[i].cells.size();
	}
	// Bound script allocations without reproducing native size overflow.
	if (cells > 1048576 || (index < 0 && _tables.size() >= 256))
		return false;
	if (index < 0)
		_tables.push_back(Table());
	Table &table = _tables[index < 0 ? _tables.size() - 1 : index];
	table.id = id;
	table.width = width;
	table.height = height;
	table.cells.clear();
	table.cells.resize(width * height);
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
		if (_game == kGameOrpheo && item.value == 0x20) {
			// DOS and Mac overflow when they multiply ten hours of ticks by 1000.
			// Convert whole seconds first so the stair and rope deadlines keep advancing.
			value = _clock.eventMillis();
			return true;
		}
		if (_game == kGameOrpheo && item.value == 0xcf && _orpheoEdition != kOrpheoDOS10) {
			value = _orpheoDemoFlag;
			return true;
		}
		if (_game == kGameOrpheo && _soundEvents && (item.value == 0xc3 || item.value == 0xc4)) {
			value = item.value == 0xc3 ? _soundEvents->musicVolume() : _soundEvents->masterVolume();
			return true;
		}
		if (_game == kGameOrpheo && item.value == 0xc5) {
			value = _transitionMode;
			return true;
		}
		if ((_game == kGameIndian || _game == kGameOrpheo) && item.value == 0xb9) {
			value = _saveTag;
			return true;
		}
		if (_game == kGameIndian && (item.value == 0xc3 || item.value == 0xc4)) {
			value = _sound.indianVolume();
			return true;
		}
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
			value = _game == kGameWiener ? _animations.frameTicks() : 0;
			return true;
		default:
			return fail(kUnsupported, "System value is not implemented");
		}
	case kItemViewProperty:
		value = 0;
		for (uint i = _view.itemCount; i; --i) {
			uint32 pc = _view.items + (i - 1) * 6;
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
		if (_game == kGameOrpheo)
			value = orpheoStageDoorCue(value);
		else if (_quizTimeoutPercent != 100)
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
	while (operation != 0x16) {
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
		if (pc == end)
			break;
		if (end - pc < 2 || !_program.readUint16(pc, operation))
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
	point.deadline = _delayUntil;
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
		if (next.kind == kPlayVideo || next.kind == kPlayEnlargedVideo || next.kind == kPlayAnimation) {
			playOrpheoMovie(next.address, next.kind, true);
			return;
		}
		if (next.kind == kOpenMovie) {
			openIndianMovie(next.address, true);
			return;
		}
		if (next.kind == kViewChange) {
			closeView();
			if (_state == kRunning && openView(next.address) && !_returns.empty()) {
				// A leave callback redirected the transition. Its entry PC
				// survives the outer close, which clears the current view.
				_returns.clear();
				_viewPC = 0;
				_view = View();
			}
			return;
		}
		if (next.kind == kEvent || next.kind == kMacMenuUpdate) {
			if (_eventLockDepth)
				--_eventLockDepth;
			_delayUntil = next.deadline;
			if (next.kind == kMacMenuUpdate) {
				jump(next.address);
				showOrpheoMenu();
				return;
			}
		}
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
	_navigation = _game == kGameOrpheo && isOrpheoNavigationGoto();
	_delayUntil = 0;
	// A goto inside a leave callback closes that same view again. Keep
	// the pending close until the inner goto supplies the next entry PC.
	while (!_returns.empty() && _returns.back().kind != kViewChange)
		_returns.pop_back();
	if (_returns.empty())
		_closeStarted = _clock.ticks();
	if (_viewPC && _view.exit) {
		return pushReturn(_pc, kViewChange) && jump(_view.exit);
	}
	const uint32 operands = _pc;
	closeView();
	return _state == kRunning && openView(operands);
}

void Script::closeView() {
	if (!_viewPC)
		return;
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
	// A view change out of a panel abandons its saved screen. In
	// particular, the Quit panel must not set the pace for the credits.
	if (_game == kGameOrpheo)
		_scene.discardOrpheoScreen();
	_viewPC = 0;
	_view = View();
}

bool Script::openView(uint32 operands) {
	_pc = operands;
	_eventLockDepth = 0;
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
	View view = {};
	const State state = readView(address, view);
	if (state != kRunning)
		return fail(state, state == kUnsupported ? "View descriptor flags are not implemented" : "Invalid view descriptor");
	return enterView(address, parameter, view, _navigation);
}

Script::State Script::readView(uint32 pc, View &view) const {
	uint16 flags;
	uint16 word;
	uint32 ignored;
	if (!_program.readUint16(pc, flags))
		return kInvalidData;
	if (flags & ~0x1f)
		return kUnsupported;
	if (((flags & 1) && !_program.readUint16(pc, view.itemCount)) ||
		((flags & 2) && !_program.readUint16(pc, word)) ||
		((flags & 4) && !_program.readUint32(pc, ignored)) ||
		((flags & 8) && !_program.readUint32(pc, view.entry)) ||
		((flags & 16) && !_program.readUint32(pc, view.exit)) ||
		(view.itemCount && !_program.contains(pc, uint32(view.itemCount) * 6)) ||
		(view.entry && !_program.contains(view.entry, 2)) || (view.exit && !_program.contains(view.exit, 2)))
		return kInvalidData;
	view.items = pc;
	return kRunning;
}

bool Script::enterView(uint32 address, uint32 parameter, const View &view, bool navigation) {
	debug("VNM room 0x%06X (GNC entry 0x%06X)", address, view.entry);
	_viewPC = address;
	_view = view;
	_outsideCursor = 0;
	if (_game == kGameIndian) {
		// The Windows view-entry routine drains input before opening the room.
		_mouse = _indianPointer;
		_mouseEvents.clear();
		_scene.setDissolveTicks(0);
		_scene.preserveOrderedDissolves(isIndianSkyStory());
	} else if (_game == kGameOrpheo) {
		// DOS and Mac drain pending clicks before installing the new view's
		// hotspots. Keep the pointer where the player moved it during speech.
		if (!_mouseEvents.empty())
			_mouse = _mouseEvents.back().mouse;
		_mouseEvents.clear();
		_capturedHotspot = 0;
		_leftDown = false;
	}
	if (_mouseSuspendDepth) {
		_mouseSuspendDepth = 0;
		_leftDown = false;
	}
	_cachedParameter = parameter;
	_navigation = navigation;
	_firstBackground = true;
	_lockCapture = _refreshHotspots = true;
	if (!view.entry) {
		_state = kFinished;
		return true;
	}
	return jump(view.entry);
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
			if (!_transitionMode) {
				values[4] &= 0xffffff00;
				// Fast also drops the through-black flag on Orpheo's first draw.
				if (_game == kGameOrpheo && values[4] == 0x01100000)
					values[4] = 0x00100000;
			}
		}
		if (background && _transitionMode &&
				((_game == kGameOrpheo && isOrpheoNavigationBackground(address)) ||
				(_game == kGameIndian && isIndianNavigationBackground(address))))
			_scene.smoothNextSlide();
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

bool Script::readRegisteredKey(const KeyHandler &entry, uint32 &key) {
	uint32 pc = entry.descriptor + 8;
	Item item;
	return (_program.readItem(pc, item) && evaluateItem(item, key)) || fail(kInvalidData, "Invalid registered key");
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
		uint32 existing = 0;
		if (!readRegisteredKey(_keys[i], existing))
			return false;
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
		uint32 key = 0;
		if (!readRegisteredKey(_keys[i], key))
			return false;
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
	if ((_game == kGameWiener && values[1]) || callbacks[3] || callbacks[4])
		return fail(kUnsupported, "Custom hotspot cursor or auxiliary callback is not implemented");
	if (((flags & 0x1000) && !_program.readUint16(pc, count)) ||
		(count && !_program.contains(pc, uint32(count) * 24)))
		return fail(kInvalidData, "Truncated hotspot rectangles");
	Hotspot hotspot;
	hotspot.address = address;
	hotspot.owner = _opcode == kOpLocalHotspot ? _viewPC : 0;
	hotspot.priority = uint16(values[0]);
	hotspot.cursor = uint16(values[1]);
	hotspot.inside = false;
	hotspot.enter = callbacks[1];
	hotspot.leave = callbacks[2];
	// Wiener's knobs sample the pointer on press and captured release.
	hotspot.drag = _game == kGameWiener ? 0 : callbacks[5];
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
	_hotspots.insert_at(index, Hotspot());
	_hotspots[index] = Common::move(hotspot);
	_refreshHotspots = true;
	return true;
}

void Script::queueMouseCallback(uint32 handler, uint32 owner) {
	if (!handler || (_game == kGameIndian && !allowIndianMouseCallback(handler)))
		return;
	Event event;
	event.handler = handler;
	event.owner = owner;
	event.time = 0;
	event.kind = 0;
	event.priority = 127;
	addEvent(event);
}

void Script::setOutsideCursor() {
	uint32 resource;
	if (readValue(resource)) {
		_outsideCursor = uint16(resource);
		const uint16 cursor = _outsideCursor ? _outsideCursor : _defaultCursor;
		if (!(_game == kGameIndian ? _indianCursor.set(cursor) : _orpheoCursor.set(cursor)))
			fail(kInvalidData, _scene.getError().c_str());
	}
}

void Script::suspendMouse(bool suspend) {
	if (suspend) {
		if (_mouseSuspendDepth++ == 0) {
			// Both players drain pending buttons while showing the busy cursor.
			_mouseEvents.clear();
			_leftDown = false;
			if (!(_game == kGameIndian ? _indianCursor.set(_busyCursor) : _orpheoCursor.set(_busyCursor)))
				fail(kInvalidData, _scene.getError().c_str());
		}
	} else if (_mouseSuspendDepth && --_mouseSuspendDepth == 0) {
		_leftDown = false;
		_refreshHotspots = true;
	}
}

void Script::processMouse() {
	const bool refreshCursor = _refreshHotspots;
	Common::Event input;
	input.type = Common::EVENT_INVALID;
	input.mouse = _mouse;
	if (!_mouseEvents.empty())
		input = _mouseEvents.pop();
	if (_game == kGameIndian) {
		// Windows samples the pointer when dispatching a queued button.
		input.mouse = _indianPointer;
		if (input.type == Common::EVENT_LBUTTONUP && !_mouseSuspendDepth)
			_mouseEvents.clear();
	}
	if (_mouse != input.mouse) {
		_mouse = input.mouse;
		_refreshHotspots = true;
		// Drag the captured item before its destination gets the enter callback.
		if (!_mouseSuspendDepth && _capturedHotspot) {
			const int index = findHotspot(_capturedHotspot);
			if (index >= 0)
				queueMouseCallback(_hotspots[index].drag, 0);
		}
	}
	uint32 owner = 0;
	if (_mouseSuspendDepth)
		return;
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
		if (_game != kGameWiener && (selected != _selectedHotspot || refreshCursor)) {
			const int index = findHotspot(selected);
			// Leaving a hotspot restores the shape last selected by the GNC.
			uint16 cursor = _selectedHotspot ? _outsideCursor : 0;
			if (index >= 0)
				cursor = _hotspots[index].cursor;
			if (!cursor)
				cursor = _defaultCursor;
			if (!(_game == kGameIndian ? _indianCursor.set(cursor) : _orpheoCursor.set(cursor)))
				fail(kInvalidData, _scene.getError().c_str());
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

	// DOS and Mac drain queued buttons on release. The callback can expose
	// another hotspot under the pointer, as when picking up the glasses.
	if (_game == kGameOrpheo && !_leftDown && !_mouseEvents.empty() &&
			input.type != Common::EVENT_INVALID && input.type != Common::EVENT_MOUSEMOVE) {
		input.mouse = _mouseEvents.back().mouse;
		_mouseEvents.clear();
		if (input.mouse != _mouse) {
			input.type = Common::EVENT_MOUSEMOVE;
			_mouseEvents.push(input);
		}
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
		// Indian installs each inline timer separately. A call descriptor
		// can reschedule an existing timer for the same routine.
		if ((_game == kGameWiener || opcode == kOpCall) && _events[i].kind == 1 && _events[i].handler == handler) {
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
	uint16 modifiers = _keyModifiers;
	if (_game == kGameOrpheo) {
		if (_orpheoEdition == kOrpheoMac && (event.kbd.flags & Common::KBD_META) && _slotCaret < 0)
			return 0;
		// The DOS and Mac players discard the Shift bit after translating
		// the character. Ctrl+letter is the ASCII control byte on both.
		modifiers = 0;
		if (event.kbd.flags & Common::KBD_CTRL) {
			modifiers |= 2;
			if (event.kbd.keycode >= Common::KEYCODE_a && event.kbd.keycode <= Common::KEYCODE_z)
				character = event.kbd.keycode - Common::KEYCODE_a + 1;
		}
		if (event.kbd.flags & (_orpheoEdition == kOrpheoMac ? Common::KBD_META : Common::KBD_ALT))
			modifiers |= 4;
	}
	// The native translator emits one byte, not Unicode or function-key codes.
	return character && character <= 255 ? (uint32(modifiers) << 16) | character : 0;
}

void Script::processKey(byte key) {
	const bool indian = _game == kGameIndian;
	const char *sequence = indian ? "hatmanhodojo" : "HATMANDIRTNAP";
	if (!sequence[_keySequence])
		return;
	if (key != sequence[_keySequence]) {
		// Both games let the player retry the suffix. Wiener only keeps
		// the prefix after the first letter of its suffix has matched.
		_keySequence = _keySequence >= (indian ? 6 : 7) ? 6 : 0;
	}
	if (key == sequence[_keySequence]) {
		++_keySequence;
		if (_keySequence == 6)
			_inputFlags[3] = 123;
		if (!sequence[_keySequence])
			_inputFlags[2] = 123;
	}
}

static void queueInput(Common::Queue<Common::Event> &queue, const Common::Event &input) {
	if (input.type == Common::EVENT_MOUSEMOVE && !queue.empty() && queue.back().type == Common::EVENT_MOUSEMOVE)
		queue.back().mouse = input.mouse;
	else
		queue.push(input);
}

void Script::handleEvent(const Common::Event &input) {
	if (_state != kRunning)
		return;
	if (_pendingOrpheoPacket >= 0) {
		// The native view opener drains input. The restored controls only
		// need the pointer's position at the end of the blackout.
		if (Common::isMouseEvent(input))
			_mouse = input.mouse;
		return;
	}
	if (_scene.transitioning() || startingSpeech() || !_transitionEvents.empty()) {
		// The backend moves the cursor now. Defer clicks and keys until the
		// draw or speech handoff has completed.
		queueInput(_transitionEvents, input);
		return;
	}
	deliverInput(input);
}

void Script::deliverInput(const Common::Event &input) {
	if (_game == kGameOrpheo && _delayUntil && isOrpheoCopyrightDraw() &&
			input.type == Common::EVENT_KEYDOWN && input.kbd.keycode == Common::KEYCODE_SPACE && !input.kbdRepeat) {
		_delayUntil = 0;
		return;
	}
	if (_orpheoMovie.playing()) {
		if (input.type == Common::EVENT_MOUSEMOVE) {
			// Both players sample the current pointer when playback returns.
			queueInput(_mouseEvents, input);
		} else if (input.type == Common::EVENT_LBUTTONDOWN) {
			_orpheoMovie.click(input.mouse);
		}
		return;
	}
	// Native key consumers request fresh key-downs, not repeat events.
	if (input.type == Common::EVENT_KEYDOWN && input.kbdRepeat)
		return;
	if (_orpheoMenu && _slotCaret < 0 && handleOrpheoMenuEvent(input))
		return;
	uint32 key = 0;
	if (input.type == Common::EVENT_KEYDOWN || input.type == Common::EVENT_KEYUP) {
		key = encodeKey(input);
		if (_game == kGameWiener && _text.active() &&
				(input.kbd.flags & (Common::KBD_CTRL | Common::KBD_ALT | Common::KBD_META)))
			return;
		// Orpheo handles typed codes in its script and uses input flag 2
		// to remember the last ending for its clickable clue.
		if (key && (_game == kGameWiener || _game == kGameIndian))
			processKey(byte(key));
	}
	if (_game == kGameWiener && !wienerInput(input, key))
		return;
	if (key)
		_lastKey = key;
	if (_slotCaret >= 0) {
		if (key)
			editSlotName(byte(key));
		return;
	}
	if (_waitingMovie && key) {
		bufferKey(key);
		_movies.skip(_waitingMovie);
		_waitingMovie = 0;
		return;
	}
	if (_game == kGameIndian && _soundWaitOpcode && key) {
		bufferKey(key);
		waitingForSound(true);
		return;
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
		if (_game == kGameIndian)
			_indianPointer = input.mouse;
		// Keep the latest Orpheo pointer position between button events so
		// a held slider cannot build up a queue of stale positions.
		if (_mouseSuspendDepth)
			_mouse = input.mouse;
		else if (_game == kGameOrpheo && _soundWaitOpcode) {
			_mouse = input.mouse;
			if (_leftDown && input.type == Common::EVENT_LBUTTONUP && _mouseEvents.empty())
				_mouseEvents.push(input);
		} else if (_game == kGameOrpheo)
			queueInput(_mouseEvents, input);
		else if (_game != kGameIndian || input.type != Common::EVENT_MOUSEMOVE)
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
		uint32 registered = 0;
		if (!readRegisteredKey(_keys[i], registered))
			return;
		if (registered != key)
			continue;
		Event event;
		uint32 pc = _keys[i].descriptor;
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
	if (_eventLockDepth)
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
		if (!pushReturn(_pc, kEvent))
			return false;
		++_eventLockDepth;
		_delayUntil = 0;
		return jump(event.handler);
	}
	return true;
}

bool Script::playSpeech(uint32 resource, uint32 callback) {
	if (resource && resource <= 65535 && _sound.isActive(2)) {
		// The originals leave 15 ticks of silence when replacing an active
		// voice. Yield the instruction so the backend can move the cursor.
		_sound.stop(2);
		_pendingSpeech.resource = resource;
		_pendingSpeech.started = _clock.ticks();
		_pendingSpeech.callback = callback;
		return true;
	}
	// The Indian logo and CD button share the narrator's channel. Orpheo's
	// two sound descriptors play mechanical effects on that channel too.
	const bool effect = (_game == kGameIndian && (resource == 42 || resource == 2338)) ||
			(_game == kGameOrpheo && _opcode == 0x5a);
	if (!_sound.play(resource, 2, 0, effect ? Audio::Mixer::kSFXSoundType : Audio::Mixer::kSpeechSoundType))
		return fail(_sound.unsupported() ? kUnsupported : kInvalidData, _sound.getError().c_str());
	return !callback || (pushReturn(_pc) && jump(callback));
}

bool Script::waitingForSound(bool interrupted) {
	// Orpheo waits for a single speech voice. Indian's channel waits
	// also cover the second standalone sound and allow a key to skip.
	const bool pair = _game == kGameIndian && _soundWaitOpcode != kOpPlaySoundAndWait;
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
	if (_game == kGameOrpheo) {
		if (!_mouseEvents.empty() && _mouseEvents.back().mouse != _mouse) {
			Common::Event move;
			move.type = Common::EVENT_MOUSEMOVE;
			move.mouse = _mouse;
			_mouseEvents.push(move);
		}
		_refreshHotspots = true;
	}
	_soundWaitOpcode = 0;
	return false;
}

Script::State Script::step() {
	if (_state != kRunning)
		return _state;
	if (_scene.transitioning()) {
		_scene.advanceTransition();
		return _state;
	}
	if (_pendingOrpheoPacket >= 0) {
		_lastResult = finishOrpheoPacketLoad();
		return _state;
	}
	if (startingSpeech()) {
		if (_clock.ticks() - _pendingSpeech.started >= 15) {
			const uint32 resource = _pendingSpeech.resource;
			_pendingSpeech.resource = 0;
			playSpeech(resource, _pendingSpeech.callback);
		}
		return _state;
	}
	while (!_transitionEvents.empty() && _state == kRunning && !_scene.transitioning())
		deliverInput(_transitionEvents.pop());
	if (_state != kRunning || _scene.transitioning())
		return _state;
	if (_orpheoMenu && trackingOrpheoMenu())
		return _state;
	if (_orpheoMovie.playing()) {
		const bool animation = _orpheoMovie.isAnimation();
		if (!_orpheoMovie.update()) {
			fail(kInvalidData, animation ? "Invalid DTA animation frame" : "Invalid UMV frame");
		} else if (!_orpheoMovie.playing()) {
			_clock.exclude(_movieStarted);
			_lastResult = 1;
			if (!_orpheoMovie.enlarged())
				_orpheoCursor.show(true);
			if (_afterVideo)
				jump(_afterVideo);
			else
				finishBlock();
		}
		return _state;
	}
	if (_game == kGameIndian) {
		if (!_movies.update())
			fail(kInvalidData, _movies.getError().c_str());
		if (_state != kRunning || (_waitingMovie && _movies.playing(_waitingMovie)))
			return _state;
		_waitingMovie = 0;
	}
	// The native editor services audio/animation but does not dispatch script callbacks.
	if (_text.active() || _slotCaret >= 0)
		return _state;
	if (_soundWaitOpcode && waitingForSound(false))
		return _state;
	if (!dispatchEvent() || _state != kRunning)
		return _state;
	// Windows keeps a delay local to each interpreter invocation. An input
	// callback can run and wait while its caller's deadline keeps counting.
	if (_delayUntil) {
		if (_clock.ticks() >= _delayUntil)
			_delayUntil = 0;
		return _state;
	}
	if (_game == kGameOrpheo && waitingForOrpheoPictureCue())
		return _state;
	if (_skipQuizIntro && !advanceWienerQuizIntroSkip())
		return _state;
	_instruction = _pc;
	_opcode = 0;
	if (!_program.readUint16(_pc, _opcode)) {
		fail(kInvalidData, "Truncated opcode");
		return _state;
	}
	if (_game == kGameIndian && handleIndianOpcode())
		return _state;
	if (_game == kGameOrpheo && handleOrpheoOpcode())
		return _state;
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
	case kOpSuspendEvents:
		++_eventLockDepth;
		break;
	case kOpResumeEvents:
		// A callback can release its own lock to allow further input.
		if (_eventLockDepth)
			--_eventLockDepth;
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
	case kOpRetainOffscreen:
		// Windows keeps the offscreen surface between drawing batches.
		// Scene already owns that surface for the lifetime of the game.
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
		if (!_scene.openGraphic(values[0] + kExplicitGraphicIdBase, uint16(values[1]), graphicX(int16(values[2])),
				int16(values[3]), uint16(values[4]), values[5]))
			fail(_scene.unsupported() ? kUnsupported : kInvalidData, _scene.getError().c_str());
		break;
	}
	case kOpCloseGraphic: {
		uint32 effect = 0;
		if (readValue(target) && readValue(effect) && !_scene.closeGraphic(target + kExplicitGraphicIdBase, effect))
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
	case kOpPlaySound0:
	case kOpPlaySound0Alias:
	case kOpPlaySound1:
		if (readValue(target)) {
			const uint channel = _opcode == kOpPlaySound1 ? 1 : 0;
			const bool speech = channel == 1 && _game == kGameWiener && isWienerSecondVoice(target);
			if (!_sound.play(target, channel, 0, speech ? Audio::Mixer::kSpeechSoundType : Audio::Mixer::kSFXSoundType))
				fail(_sound.unsupported() ? kUnsupported : kInvalidData, _sound.getError().c_str());
		}
		break;
	case kOpPlaySound2:
		if (readValue(target))
			playSpeech(target);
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
	default:
		if (_game == kGameWiener)
			executeWienerOpcode();
		else
			fail(kUnsupported, "Opcode service is not implemented for this game");
		break;
	}
	return _state;
}

bool Script::clearView() {
	if (!_scene.finishBatch())
		return fail(kInvalidData, _scene.getError().c_str());
	if (_game == kGameWiener) {
		_skipQuizIntro = false;
		if (!_animations.clear())
			return fail(kInvalidData, _animations.getError().c_str());
		_sound.stop(0);
	} else {
		// Indian carries its background music into the next view.
		_movies.clear();
	}
	// Closing records must not erase their already-presented pixels.
	_scene.clear();
	_clock.exclude(_closeStarted);
	return true;
}

bool Script::preloadResource(uint32 resource) {
	if (!resource || resource >= 0x10000)
		return true;
	const uint32 started = _clock.ticks();
	const bool loaded = !_resources.hasResource(resource) || _resources.preloadResource(resource);
	_clock.exclude(started);
	return loaded || fail(kInvalidData, _resources.getError().c_str());
}

} // End of namespace VNM
