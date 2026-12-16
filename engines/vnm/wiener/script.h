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

#ifndef VNM_WIENER_SCRIPT_H
#define VNM_WIENER_SCRIPT_H

#include "vnm/program.h"

namespace VNM {

namespace Wiener {

class Clock;

class Script {
public:
	enum State {
		kRunning,
		kFinished,
		kUnsupported,
		kInvalidData
	};

	Script(Program &program, ResourceFile &resources, Clock &clock);
	State step();
	uint16 serviceInterval() const { return _serviceInterval; }
	const Common::String &getError() const { return _error; }

private:
	enum Opcode {
		kOpContinue = 0,
		kOpIf = 0x25,
		kOpWhile = 0x26,
		kOpAssign = 0x38,
		kOpAdd = 0x39,
		kOpSubtract = 0x3a,
		kOpMultiply = 0x3b,
		kOpDivide = 0x3c,
		kOpJump = 0x4d,
		kOpCall = 0x4e,
		kOpReturn = 0x4f,
		kOpWait = 0x50,
		kOpQuit = 0x51,
		kOpPreloadResource = 0x8c,
		kOpCheckFirstTime = 0x117,
		kOpServiceInterval = 0x118,
		kOpMarkFirstTime = 0x119
	};

	enum ItemType {
		kItemSystem = 0x0a,
		kItemVariable = 0x0b,
		kItemArray = 0x0c,
		kItemViewProperty = 0x72
	};

	Program &_program;
	ResourceFile &_resources;
	Clock &_clock;
	uint32 _lastResult;
	uint32 _pc;
	uint32 _instruction;
	uint16 _opcode;
	State _state;
	Common::String _error;
	enum ReturnKind {
		kContinue,
		kLoop
	};
	struct ReturnPoint {
		uint32 address;
		ReturnKind kind;
	};
	Common::Array<ReturnPoint> _returns;
	uint16 _serviceInterval;

	bool fail(State state, const char *message);
	bool readItem(Item &item);
	bool readValue(uint32 &value);
	bool evaluateItem(const Item &item, uint32 &value);
	bool variableTarget(const Item &item, uint32 &index, bool &present);
	bool arithmetic();
	bool equation(uint32 &pc, uint32 end, uint16 operation, bool &result, uint depth);
	bool conditional();
	bool preloadResource(uint32 resource);
	bool jump(uint32 target);
	bool pushReturn(uint32 address, ReturnKind kind = kContinue);
	void finishBlock();
};

} // End of namespace Wiener

} // End of namespace VNM

#endif // VNM_WIENER_SCRIPT_H
