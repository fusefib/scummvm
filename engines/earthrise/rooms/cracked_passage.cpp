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

#include "earthrise/earthrise.h"

// ROOM115 cracked floor and ladder crossing. ROOM139 landing on the pipes below.

namespace Earthrise {

namespace {

// Room/routine-specific values of the native special attribute.
enum {
	kCrackFallCode = 1
};

} // End of anonymous namespace

bool Route::prepareCrackedPassage() {
	if (!loadHeldImages("TPANEL", kTunnelPanelFrames, 22, 9, 1, true, "VOLUMEX") || !loadHeldImages("R115OP1", 1, 46, 10, 1, false) ||
			!loadHeldImages("R115ATR1", 1, 42, 21, 1, false))
		return false;
	_state.left = 2;
	_state.right = 149;
	memset(_state.depth, 7, sizeof(_state.depth));
	return true;
}

bool Route::drawCrackedPassageEntry() {
	const IconData &mask = _images[7].icon;
	if (_state.flags[kFlagCrackBridged] && (!draw(_room.pixels, _images[6].icon, 68, 120) || !drawAttributes(mask, mask.x / 2, mask.y)))
		return false;
	return draw(_room.pixels, _images[0].icon, 110, 90);
}

bool Route::moveCrackedPassage() {
	CharacterState &actor = _state.character;
	if ((int16)actor.x < (int16)_state.left)
		actor.room = 114;
	if ((int16)actor.x > (int16)_state.right)
		actor.room = 116;
	if (actor.room != 115)
		return changeRoom();
	if (!daemon())
		return false;
	if (decompressing() || actorSpecial() != kCrackFallCode)
		return true;
	const int y = (int16)actor.y;
	if (!sayOverRoomWork(kTextRoom115FallPrelude, 1, 0, true) || !fall((int16)actor.x + 1, y, 147, y > 93 ? 7 : 10, 1))
		return false;
	return changeRoom(139);
}

bool Route::bridgeOrJumpCrack(bool ladder) {
	CharacterState &actor = _state.character;
	const char *archive = roomResourceArchive(115);
	IconData start[6];
	IconData action[15];
	const uint firstCount = ladder ? 1 : 6;
	if (!loadFrames(archive, ladder ? "R115EL" : "R115C", start, firstCount))
		return false;
	if (ladder)
		resetWorkFromRoom();
	const int tx = ladder ? 58 : 57, ty = ladder ? 96 : 95;
	if (!walkManually(actor.y > ty ? kDirectionUp : kDirectionDown, ABS((int)actor.y - ty)) ||
			!walkManually(actor.x > tx ? kDirectionLeft : kDirectionRight, ABS((int)actor.x - tx)))
		return false;

	if (!ladder) {
		actor.figureCount = 3;
		if (!walkManually(kDirectionRight, 1))
			return false;
		if (!loadFrames(archive, "R115J", action, 6))
			return false;
		for (uint i = 0; i < 6; ++i)
			if (!draw(_live, start[i], 58, 92) || !_host.roomHold(100))
				return false;
		for (uint i = 0; i < 5; ++i)
			if (!draw(_live, action[i], 60, 65) || !_host.roomHold(50))
				return false;
		if (!sayOverRoomWork(kTextRoom115JumpOpening, 1, 2) || !_host.readRoomPassage(kTextRoom115JumpAftermathFirst, 6) ||
				!draw(_room.pixels, action[5], 60, 65))
			return false;
		resetWorkFromRoom();
		if (!waitOverRoomWork(0, false) || !fall(71, 66, 147, 7, 1))
			return false;
		return changeRoom(139);
	}

	if (!draw(_live, start[0], 58, 86))
		return false;
	_host.present();
	for (uint i = 0; i < 15; ++i) {
		if (!_resources.loadIcon(archive, numberedResourceName(i < 9 ? "R115EL" : "R115PL", i < 9 ? i + 2 : i - 8), action[i]))
			return false;
	}
	for (uint i = 0; i < 15; ++i)
		if (!draw(_live, action[i], i < 9 ? 58 : 61, i < 9 ? 86 : 87) || !_host.roomHold(130))
			return false;
	if (!draw(_room.pixels, _images[6].icon, 68, 120))
		return false;
	copy(_room.pixels, _work, 68, 120, 23, 10);
	const IconData &mask = _images[7].icon;
	if (!drawAttributes(mask, mask.x / 2, mask.y))
		return false;
	if (!_host.roomMove())
		return false;
	copy(_work, _live, 61, 87, 20, 33);
	_state.flags[kFlagCrackBridged] = true;
	_state.inventory[kInventoryLadder] = false;
	return scoreAndPublish(10, kScoreBridgeCrack);
}

bool Route::crackCommand(const ParsedCommand &parsed) {
	const bool bridged = _state.flags[kFlagCrackBridged];
	if (parsed.matchesExactly("LOOK")) {
		if (bridged)
			return sayOverRoomWork(kTextRoom115LookPrefixFirst, 4);
		const GameTextId lines[] = {
			kTextRoom115LookPrefixFirst, kTextRoom115LookPrefixSecond, kTextRoom115LookPrefixThird,
			kTextRoom115LookUnbridgedFourth, kTextRoom115LookUnbridgedFifth
		};
		return _host.readRoomLines(lines, ARRAYSIZE(lines)) && waitOverRoomWork(0, false);
	}
	if (parsed.matches("LOOK CRACK"))
		return sayOverRoomWork(kTextRoom115LookCrackFirst, bridged ? 3 : 2);
	if (bridged && parsed.matches("LOOK LADDER"))
		return sayOverRoomWork(kTextRoom115LookLadderFirst, 3);
	if (bridged && parsed.matches("TAKE LADDER"))
		return sayOverRoomWork(kTextRoom115TakeLadderFirst, 3);
	if (parsed.matches("LOOK WALL"))
		return sayOverRoomWork(kTextRoom115LookWallFirst, 2);
	if (parsed.matches("LOOK PANEL"))
		return atPosition(110, 90, 8) ? sayOverRoomWork(kTextRoom115LookPanelFirst, 3) : sayOverRoomWork(farText());
	if (parsed.matches("LADDER DOWN CRACK"))
		return sayOverRoomWork(kTextRoom115LadderDownFirst, 3);
	if (_state.inventory[kInventoryLadder] && (parsed.matches("PUT LADDER CRACK") ||
			parsed.matches("COVER CRACK LADDER") || parsed.matches("EXTEND LADDER")))
		return bridged ? sayOverRoomWork(kTextRoom115LadderPlaced) : bridgeOrJumpCrack(true);
	if (parsed.matches("JUMP CRACK"))
		return bridged ? sayOverRoomWork(kTextRoom115BridgedJumpFirst, 3) : bridgeOrJumpCrack(false);
	if (parsed.matches("HOLE"))
		return sayOverRoomWork(kTextRoom115HoleFirst, 2);
	if (parsed.matchesExactly("JUMP"))
		return sayOverRoomWork(kTextRoom115Jump);
	return commonCommand(parsed);
}

bool Route::fallOntoPipes() {
	if (!loadHeldImages("R139D", 3, 26, 33, 1, false) || !loadHeldImages("R139B", 3, 30, 35, 1, false) ||
			!sayOverRoomWork(kTextRoom139PreludeFirst, 3) || !fall(69, 3, 97, 7, 8))
		return false;
	for (uint i = 0; i < 6; ++i) {
		const int x = i < 3 ? 68 : 71, y = i < 3 ? 99 : 118;
		const IconData &frame = _images[i].icon;
		if (!draw(_work, frame, x, y))
			return false;
		copy(_work, _live, x, y, frame.width / 2, frame.height);
		if (!_host.roomHold(i < 3 ? 50 : 80))
			return false;
	}
	if (!loadHeldImages("R139DR", 8, 10, 24, 1, false))
		return false;
	uint drip = 0;
	for (uint page = 0; page < 2; ++page) {
		if (!_host.readRoomPassage(page ? kTextRoom139Final : kTextRoom139TerminalFirst, page ? 1 : 5))
			return false;
		if (page) {
			if (!publishCue(kSoundCueTaps) || !_host.collectRoomKeys())
				return false;
			_host._movementKeys.clear();
		}
		const int row = page ? 3 : 1;
		const Common::Rect window = _host.present(row, page != 0);
		uint32 deadline = _host.gameTime() + 60;
		for (;;) {
			bool acknowledged;
			if (!_host.waitDialogFrame(deadline, acknowledged))
				return false;
			if (acknowledged)
				break;
			if (!draw(_work, _images[6 + drip].icon, 73, 126))
				return false;
			drip = (drip + 1) % 8;
			copy(_work, _live, 73, 126, 5, 24);
			_host.present(row, page != 0);
			deadline += 60;
		}
		_host._lines.clear();
		restoreLiveFromWork(window);
		_host.present();
	}
	return _host.postGameMenu();
}

} // End of namespace Earthrise
