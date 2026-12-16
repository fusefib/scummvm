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

#ifndef EARTHRISE_INPUT_H
#define EARTHRISE_INPUT_H

#include "earthrise/game_state.h"

#include "common/array.h"
#include "common/events.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Earthrise {

/** Native command editor with separate Pascal length and signed input cursor. */
class CommandLineEditor {
public:
	explicit CommandLineEditor(GameState &state);

	// Only a successful submission may replace a command pending in MOVE.
	void feed(byte ascii, Common::String &submitted);
	void submitPendingCaret(Common::String &submitted);
	// INITIALIZE has already cleared COMSTR's length before loading LASTCOM.
	void initializeRecall(Common::Array<byte> command);
	void replace(const Common::Array<byte> &command, bool hideTrailingCaret = false);
	void recall();
	void clear();
	// A loaded COMSTR is displayed in full; retain session-owned LASTCOM.
	void restoreDisplay() { _hideTrailingCaret = false; }
	const byte *bufferData() const { return _commandString + 1; }
	uint displayLength() const { return _commandString[0] - (_hideTrailingCaret && _commandString[0] ? 1 : 0); }

private:
	CommandLineEditor(const CommandLineEditor &);
	CommandLineEditor &operator=(const CommandLineEditor &);

	byte *_commandString;
	int16 &_cursor;
	Common::Array<byte> _lastCommand;
	bool _hideTrailingCaret;
};

// MOVE admits this contiguous range. Directions and Alt keys are ordered by slot.
enum InputAction {
	kInputActionMoveUp = 1,
	kInputActionMoveDown,
	kInputActionMoveLeft,
	kInputActionMoveRight,
	kInputActionMoveUpRight,
	kInputActionMoveDownRight,
	kInputActionMoveDownLeft,
	kInputActionMoveUpLeft,
	kInputActionClearCommand,
	kInputActionSubmitCommand,
	kInputActionEraseCharacter,
	kInputActionHelp,
	kInputActionInventory,
	kInputActionRecallCommand,
	kInputActionPause,
	kInputActionSaveGame,
	kInputActionRestoreGame,
	kInputActionDefineKeys,
	kInputActionLookWatch,
	kInputActionWearHelmet,
	kInputActionRemoveHelmet,
	kInputActionRestartGame,
	kInputActionQuitGame,
	kInputActionMacroAltA,
	kInputActionMacroAltB,
	kInputActionMacroAltC,
	kInputActionMacroAltD,
	kInputActionMacroAltE,
	kInputActionMacroAltF,
	kInputActionMacroAltG,
	kInputActionMacroAltH,
	kInputActionMacroAltI,
	kInputActionMacroAltJ
};

bool isMovementInput(const Common::Event &event);
bool readModalKey(const Common::Event &event, byte &ascii, uint16 &scanCode);
bool acceptsSayItInput(byte ascii, uint16 scanCode);

} // End of namespace Earthrise

#endif // EARTHRISE_INPUT_H
