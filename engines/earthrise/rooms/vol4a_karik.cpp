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
#include "earthrise/random.h"

// ROOM37 Karik encounter and laser defense.

namespace Earthrise {

bool Route::prepareKarik() {
	_state.left = 2;
	_state.right = 149;
	memset(_state.depth, 7, sizeof(_state.depth));
	_karikDelay = 20;
	_karikPhase = 0;
	_images.resize(_state.flags[kFlagKarikAlive] ? 12 : 6);
	for (uint i = 0; i < 6; ++i) {
		if (!loadHeldImage(_images[i], numberedResourceName("TPANEL", i + 1), "VOLUMEX", 22, 9, 1, true))
			return false;
		if (_state.flags[kFlagKarikAlive] && !loadHeldImage(_images[6 + i], numberedResourceName("R37MONC", i + 1),
				roomResourceArchive(37), 56, 47, 1, true))
			return false;
	}
	return true;
}

bool Route::drawKarikPhase() {
	const IconData &frame = _images[6 + (_karikPhase == 7 ? 0 : _karikPhase - 1)].icon;
	return draw(_live, frame, 70, 88) && draw(_work, frame, 70, 88);
}

bool Route::moveKarikHall() {
	const CharacterState &actor = _state.character;
	if (_state.flags[kFlagKarikAlive] && actor.x == 48)
		return faceKarik(false);
	if (_state.flags[kFlagKarikAlive] && _state.moved) {
		if (!_karikPhase && !--_karikDelay)
			_karikPhase = 1;
		if (_karikPhase) {
			if (++_karikPhase == 8) {
				_karikPhase = 0;
				_karikDelay = 10 + turboRandom(_state.randomSeed, 25);
			} else if (!drawKarikPhase()) {
				return false;
			}
		}
	}
	if ((int16)actor.x < (int16)_state.left || (int16)actor.x > (int16)_state.right)
		return changeRoom((int16)actor.x < (int16)_state.left ? 66 : 67);
	return daemon();
}

bool Route::karikCommand(const ParsedCommand &parsed) {
	const bool present = _state.flags[kFlagKarikAlive];
	const bool karik = parsed.matches("KARIK") || parsed.matches("MONSTER");
	if (parsed.matchesExactly("LOOK")) {
		const GameTextId lines[] = {
			kTextRoom37LookPrefixFirst, kTextRoom37LookPrefixSecond,
			present ? kTextRoom37LookPresent : kTextRoom37LookAbsent
		};
		return _host.readRoomLines(lines, ARRAYSIZE(lines)) && waitOverRoomWork(0, false);
	}
	if (parsed.matches("LOOK WALL")) {
		const GameTextId lines[] = {
			kTextRoom37LookWallPrefix,
			present ? kTextRoom37LookWallSuffix : kTextRoom37LookWallResidue,
			kTextRoom37LookWallSuffix
		};
		return _host.readRoomLines(lines, present ? 2 : 3) && waitOverRoomWork(0, false);
	}
	if (!present && parsed.matches("LOOK CHUNKS"))
		return sayOverRoomWork(kTextRoom37LookChunks);
	if (!present && parsed.matches("TAKE CHUNKS"))
		return sayOverRoomWork(kTextRoom37TakeChunksFirst, 2);
	if (!present && parsed.matches("LOOK BLOOD"))
		return sayOverRoomWork(kTextRoom37LookBlood);
	if (karik && present && parsed.matches("TALK"))
		return sayOverRoomWork(kTextRoom37TalkKarik);
	if (karik && parsed.matches("LOOK"))
		return sayOverRoomWork(present ? kTextRoom37LookKarikPresentFirst : kTextRoom37LookKarikAbsentFirst,
				present ? 3 : 2);
	if (karik && parsed.matches("LASER") && parsed.matches("SHOOT")) {
		if (!present)
			return sayOverRoomWork(kTextRoom37ShootGoneFirst, 2);
		if (!_state.inventory[kInventoryLaser])
			return sayOverRoomWork(kTextRoom37ShootMissingLaser);
		if (_state.character.x < 8)
			return sayOverRoomWork(kTextRoom37ShootTooFar);
		return faceKarik(true);
	}
	return commonCommand(parsed);
}

bool Route::faceKarik(bool shooting) {
	// Both routines finish the in-progress jaw cycle before aligning the actor.
	while (_karikPhase && _karikPhase < 7) {
		++_karikPhase;
		if (!drawKarikPhase())
			return false;
	}
	if (!shooting && !sayOverRoomWork(kTextRoom37FatalWarningFirst, 3, 2))
		return false;
	CharacterState &actor = _state.character;
	const int targetY = shooting ? 99 : 102;
	const int dy = targetY - (int16)actor.y;
	if (!walkManually(dy < 0 ? kDirectionUp : kDirectionDown, ABS(dy)))
		return false;
	if (shooting) {
		const int dx = 45 - (int16)actor.x;
		if (!walkManually(dx < 0 ? kDirectionLeft : kDirectionRight, ABS(dx)))
			return false;
	}
	actor.figureCount = shooting ? 7 : 3;
	if (!walkManually(kDirectionRight, 1))
		return false;
	return shooting ? shootKarik() : karikAttack();
}

bool Route::shootKarik() {
	const char *archive = roomResourceArchive(37);
	IconData beam[3];
	IconData hit[14];
	for (uint i = 0; i < ARRAYSIZE(beam); ++i) {
		if (!loadValidatedIcon(beam[i], numberedResourceName("R37LAS", i + 1), archive, 82, 11, 1, true))
			return false;
	}
	for (uint i = 0; i < ARRAYSIZE(hit); ++i) {
		if (!loadValidatedIcon(hit[i], numberedResourceName("R37POW", i + 1), archive,
				i < 6 ? 44 : 84, i < 6 ? 39 : 52, 1, true))
			return false;
	}
	if (!sayOverRoomWork(kTextRoom37LaserInitial, 1, 2))
		return false;
	if (!publishCue(kSoundCueLaser))
		return false;
	for (uint i = 0; i < ARRAYSIZE(beam); ++i) {
		if (!draw(_live, beam[i], 50, 112) || !_host.roomHold(70))
			return false;
	}
	for (uint i = 0; i < ARRAYSIZE(hit); ++i) {
		if (!draw(_live, hit[i], i < 6 ? 72 : 61, i < 6 ? 95 : 84) || !_host.roomHold(100))
			return false;
	}
	_state.flags[kFlagKarikAlive] = false;
	if (!draw(_room.pixels, hit[13], 61, 84))
		return false;
	copy(_work, _live, 50, 112, 20, 11);
	copyPlane(_live, _work);
	if (!sayOverRoomWork(kTextRoom37LaserSuccessFirst, 5, 1))
		return false;
	scoreOnce(20, kScoreDefeatKarik);
	return true;
}

bool Route::karikAttack() {
	const char *archive = roomResourceArchive(37);
	{
		IconData lunge[11];
		IconData bite[12];
		for (uint i = 0; i < ARRAYSIZE(lunge); ++i) {
			if (i == 6 && (!_host.roomHold(1500) || !sayOverRoomWork(kTextRoom37FatalInitialFirst, 2, 2)))
				return false;
			if (!loadValidatedIcon(lunge[i], numberedResourceName("R37MON", i + 1), archive, 46, 44, 1, false) ||
					!validateFigurePixels(lunge[i]))
				return false;
		}
		if (!loadValidatedIcon(bite[0], "R37EAT1", archive, 68, 45, 1, true))
			return false;
		resetWorkFromRoom();
		if (!_host.roomHold(1500) || !sayOverRoomWork(kTextRoom37FatalBlinkFirst, 2, 2))
			return false;
		for (uint i = 0; i < ARRAYSIZE(lunge); ++i) {
			const int x = 68 - i;
			copy(_room.pixels, _work, x - 1, 92, 28, 44);
			if (!draw(_work, lunge[i], x, 92))
				return false;
			copy(_work, _live, x, 92, 28, 44);
			if (!_host.roomHold(50))
				return false;
		}
		if (!draw(_live, bite[0], 48, 90))
			return false;
		for (uint i = 1; i < ARRAYSIZE(bite); ++i) {
			if (!loadValidatedIcon(bite[i], numberedResourceName("R37EAT", i + 1), archive, 68, 45, 1, true))
				return false;
		}
		if (!sayOverRoomWork(kTextRoom37FatalTransition, 1, 1))
			return false;
		for (uint i = 1; i < ARRAYSIZE(bite); ++i) {
			if (!draw(_live, bite[i], 48, 90) || !_host.roomHold(170))
				return false;
		}
		copyPlane(_live, _work);
	}
	return sayOverRoomWork(kTextRoom37FatalFinalFirst, 5, 1) &&
			sayOverRoomWork(kTextRoom37FatalTerminal, 1, 2, true) && _host.postGameMenu();
}

} // End of namespace Earthrise
