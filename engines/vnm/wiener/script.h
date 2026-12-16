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

class AnimationPlayer;
class Clock;
class Scene;
class Sound;
class Text;

class Script {
public:
	enum State {
		kRunning,
		kFinished,
		kUnsupported,
		kInvalidData
	};

	Script(Program &program, ResourceFile &resources, Clock &clock, Scene &scene, Sound &sound, AnimationPlayer &animations, Text &text);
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
		kOpAppendArray = 0x3d,
		kOpRemoveArrayItems = 0x3e,
		kOpInitializeArray = 0x3f,
		kOpRewindArray = 0x40,
		kOpNextArray = 0x41,
		kOpGotoView = 0x4c,
		kOpJump = 0x4d,
		kOpCall = 0x4e,
		kOpReturn = 0x4f,
		kOpWait = 0x50,
		kOpQuit = 0x51,
		kOpOffScreen = 0x54,
		kOpOnScreen = 0x55,
		kOpOpenStill = 0x56,
		kOpCloseStill = 0x57,
		kOpOpenGraphic = 0x7d,
		kOpCloseGraphic = 0x7e,
		kOpPlaySound2 = 0x7f,
		kOpWaitSound2 = 0x8a,
		kOpPreloadResource = 0x8c,
		kOpStopSound2 = 0x8d,
		kOpSetVolume2 = 0xa4,
		kOpSetVolume0 = 0xa5,
		kOpTransitionMode = 0xa6,
		kOpEmptyArray = 0xb2,
		kOpCreateTable = 0xe2,
		kOpDeleteTable = 0xe3,
		kOpWriteTable = 0xe4,
		kOpReadTable = 0xe5,
		kOpPlaySound0 = 0xee,
		kOpStopSound0 = 0xf2,
		kOpPlaySound0Alias = 0xf3,
		kOpStopSound0Alias = 0xf4,
		kOpOpenGString = 0xf9,
		kOpCloseGString = 0xfa,
		kOpInputGString = 0xfb,
		kOpShowGString = 0xfc,
		kOpShowNumber = 0x108,
		kOpReplaceAnimation = 0x104,
		kOpKillAnimation = 0x105,
		kOpWaitAnimation = 0x106,
		kOpFrameTicks = 0x109,
		kOpPlaySound1 = 0x10b,
		kOpWaitSound1 = 0x10e,
		kOpSetVolume1 = 0x10c,
		kOpSetVolume3 = 0x10d,
		kOpStopSound1 = 0x111,
		kOpCheckAnimation = 0x112,
		kOpLatenessLimit = 0x116,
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
	Scene &_scene;
	Sound &_sound;
	AnimationPlayer &_animations;
	Text &_text;
	uint32 _lastResult;
	uint32 _pc;
	uint32 _instruction;
	uint16 _opcode;
	State _state;
	Common::String _error;
	enum ReturnKind {
		kContinue,
		kLoop,
		kViewChange
	};
	struct ReturnPoint {
		uint32 address;
		ReturnKind kind;
	};
	Common::Array<ReturnPoint> _returns;
	struct Table {
		uint32 id;
		uint32 width;
		uint32 height;
		Common::Array<uint32> cells;
	};
	Common::Array<Table> _tables;
	uint16 _serviceInterval;
	bool _closingView;
	uint32 _viewPC;
	uint32 _viewExit;
	uint32 _closeStarted;
	uint32 _viewItems;
	uint16 _viewItemCount;
	uint32 _cachedParameter;
	uint32 _transitionMode;
	bool _firstBackground;

	bool fail(State state, const char *message);
	bool readItem(Item &item);
	bool readValue(uint32 &value);
	bool evaluateItem(const Item &item, uint32 &value);
	bool arrayCapacity(uint32 base, uint32 &capacity);
	bool arrayInfo(uint32 base, uint32 &count, uint32 &cursor);
	bool populateArray(bool append);
	bool removeArrayItems();
	bool nextArray();
	int findTable(uint32 id) const;
	bool createTable();
	bool accessTable(bool write);
	bool variableTarget(const Item &item, uint32 &index, bool &present);
	bool arithmetic();
	bool equation(uint32 &pc, uint32 end, uint16 operation, bool &result, uint depth);
	bool conditional();
	bool changeView();
	bool openView(uint32 operands);
	void closeView();
	bool clearView();
	bool preloadResource(uint32 resource);
	bool still(bool open);
	bool jump(uint32 target);
	bool pushReturn(uint32 address, ReturnKind kind = kContinue);
	void finishBlock();
};

} // End of namespace Wiener

} // End of namespace VNM

#endif // VNM_WIENER_SCRIPT_H
