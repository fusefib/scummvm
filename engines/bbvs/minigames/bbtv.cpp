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

#include "bbvs/minigames/bbtv.h"

#include "common/util.h"

namespace Bbvs {

// Found only in "MTV's Beavis and Butt-Head: Little Thingies" (1996)

struct TvChannel {
	int animIndex;
	int kind;
	int soundGroup;
};

// Static, nine good/bad pairs, bonus screens.
static const TvChannel kChannels[] = {
	{11, 6, 0},
	{17, 7, 0},
	{18, 8, 0},
	{19, 9, 0},
	{20, 10, 1},
	{21, 11, 2},
	{22, 12, 3},
	{23, 13, 4},
	{24, 14, 0},
	{25, 15, 0},
	{26, 16, 5},
	{27, 17, 6},
	{28, 18, 0},
	{29, 19, 0},
	{30, 20, 0},
	{31, 21, 7},
	{32, 22, 0},
	{33, 23, 0},
	{34, 24, 0},
	{35, 25, 0},
	{36, 26, 0},
	{37, 27, 0},
	{38, 28, 0},
	{39, 29, 0},
	{40, 30, 0},
	{41, 31, 0},
	{42, 32, 0},
	{43, 33, 0},
	{44, 34, 0},
	{45, 35, 0},
	{46, 36, 0},
	{47, 37, 0},
	{48, 38, 0},
	{49, 38, 0},
	{50, 40, 0}
};

static const char * const kSoundFilenames[] = {
	"beavis00.aif", "buzzer.aif", "goodbeep.aif", "bing.aif", "bing2.aif",
	"static.aif", "2950.aif", "break.aif", "tick.aif", "5235.aif",
	"3653.aif", "5302.aif", "12645.aif", "12646.aif", "1.aif",
	"1046a.aif", "11356.aif", "11945a.aif", "12345.aif", "13110.aif",
	"1336.aif", "13525.aif", "15026.aif", "1925a.aif", "2012.aif",
	"2014.aif", "2340.aif", "2753.aif", "3000.aif", "3315.aif",
	"3425a.aif", "45a.aif", "4701.aif", "5126.aif", "5425.aif",
	"5535.aif", "5545.aif", "5644.aif", "5713.aif", "dumbass.aif",
	"disclaim.aif"
};

static const uint kSoundFilenamesCount = ARRAYSIZE(kSoundFilenames);

// Inclusive screen bounds.
static const Rect kScreenRects[] = {
	{33, 31, 89, 71}, {116, 22, 172, 62}, {215, 26, 271, 66},
	{25, 97, 81, 137}, {121, 85, 177, 125}, {203, 97, 259, 137},
	{31, 166, 87, 206}, {114, 157, 170, 197}, {215, 164, 271, 204}
};

static const uint kSpeechSounds[] = {
	11, 12, 13, 14, 34, 10, 21, 27, 28, 15, 20, 29, 23,
	36, 37, 35, 38, 22, 31, 16, 32, 26, 24, 25, 18
};

static const uint kAmbientSounds[] = {
	23, 20, 29, 36, 37, 15
};

static const uint kPraiseSounds[] = {
	11, 12, 13, 14, 34
};

static const uint kCriticismSounds[] = {
	10, 21, 27, 28
};

static const uint kCommentSounds[8][4] = {
	{0, 0, 0, 0}, {35, 0, 0, 0}, {38, 22, 31, 16}, {32, 0, 0, 0},
	{16, 0, 0, 0}, {25, 26, 24, 0}, {16, 0, 0, 0}, {18, 0, 0, 0}
};

static const int kCommentCount[] = {
	0, 1, 4, 1, 1, 3, 1, 1
};

static const int kPairPoints[] = {
	10, 20, 40, 80
};

void MinigameBbTv::drawSprites() {
	DrawList drawList;
	drawList.add(_gameState == kGSTitleScreen ? 532 : 531, 0, 0, 0);
	const int objectCount = _gameState == kGSTitleScreen ? 3 : _gameState == kGSPlaying ? kMaxObjectsCount : 0;
	for (int i = 0; i < objectCount; ++i) {
		const Obj *obj = &_objects[i];
		int sprite = obj->anim->frameIndices[obj->frameIndex];
		// Original final-second warning flashes bad shows to static.
		if (obj->kind > 6 && obj->phase < kPhaseEnterBonus && !(obj->channel & 1) && obj->timer < 60 && !(obj->timer & 8))
			sprite = (obj->timer & 4) ? 40 : 41;
		drawList.add(sprite, obj->x, obj->y, i ? obj->y + 16 : 3000);
	}
	if (_gameState != kGSTitleScreen) {
		drawList.add(21, 36, 18, 2000);
		int right = drawNumber(drawList, _score, 70, 18);
		if (_gameState == kGSGameOver) {
			drawList.add(39, 106, 95, 2000);
			drawList.add(22, 95, 225, 2000);
			drawNumber(drawList, _hiScore, 210, 239);
		} else {
			if (_bonus) {
				drawList.add(525, 12, 239, 2000);
			} else if (!_tally) {
				drawList.add(20, right, 18, 2000);
				drawNumber(drawList, _target, right + 10, 18);
			}
			drawList.add(23, 250, 17, 2000);
			drawNumber(drawList, _timeLeft / 60, 280, 18);
		}
	}
	_vm->_screen->drawDrawList(drawList, _spriteModule);
	_vm->_screen->copyToScreen();
}

void MinigameBbTv::setAnimation(Obj *obj, int animIndex) {
	obj->anim = getAnimation(animIndex);
	obj->frameIndex = 0;
	obj->ticks = obj->anim->frameTicks[0];
	obj->clicked = false;
}

bool MinigameBbTv::stepAnimation(Obj *obj, bool loop) {
	if (--obj->ticks > 0)
		return false;
	const ObjAnimation *anim = obj->anim;
	if (++obj->frameIndex >= anim->frameCount) {
		obj->frameIndex = loop ? 0 : anim->frameCount - 1;
		obj->ticks = anim->frameTicks[obj->frameIndex];
		return true;
	}
	obj->ticks = anim->frameTicks[obj->frameIndex];
	return false;
}

// Televisions showing the same program share its animation phase.
void MinigameBbTv::synchronize(Obj *obj, int index) {
	for (int i = 1; i < kMaxObjectsCount; ++i) {
		if (i != index && _objects[i].kind == obj->kind) {
			obj->frameIndex = _objects[i].frameIndex;
			obj->ticks = _objects[i].ticks;
			if (index < i)
				stepAnimation(obj, true);
			break;
		}
	}
}

void MinigameBbTv::setTiles(int animIndex, int kind, int phase) {
	for (int i = kFirstTv; i < kMaxObjectsCount; ++i) {
		Obj *obj = &_objects[i];
		setAnimation(obj, animIndex);
		obj->kind = kind;
		obj->channel = 0;
		obj->phase = phase;
	}
}

void MinigameBbTv::initTitle() {
	memset(_objects, 0, sizeof(_objects));
	_gameState = kGSTitleScreen;
	setAnimation(&_objects[0], 7);
	_objects[0].kind = 1;
	_objects[0].x = 160;
	_objects[0].y = 100;
	setAnimation(&_objects[1], 8);
	_objects[1].kind = 2;
	_objects[1].x = 40;
	_objects[1].y = 240;
	setAnimation(&_objects[2], 9);
	_objects[2].kind = 2;
	_objects[2].x = 280;
	_objects[2].y = 240;
	// Keep the music playing across the title and game.
	if (!isSoundPlaying(1))
		playSound(1, true);
}

void MinigameBbTv::startGame() {
	stopSound(33);
	if (!isSoundPlaying(1))
		playSound(1, true);
	memset(_objects, 0, sizeof(_objects));
	_gameState = kGSPlaying;
	setAnimation(&_objects[0], 0);
	_objects[0].kind = 1;
	setAnimation(&_objects[1], 12);
	_objects[1].kind = 2;
	_objects[1].x = 152;
	_objects[1].y = 274;
	setTiles(52, 3, kPhaseStarting);
	for (int i = 0; i < kTvCount; ++i) {
		Obj *obj = &_objects[i + kFirstTv];
		obj->x = kScreenRects[i].left;
		obj->y = kScreenRects[i].top;
		obj->timer = 2;
	}
	_score = _round = 0;
	_target = 30;
	_timeLeft = 2400;
	_staticMin = 60;
	_staticMax = 240;
	_goodChance = 20;
	_running = _bonus = _tally = false;
	_bonusPoints = _pairsFound = _selectedCount = _pairDelay = 0;
	_selected[0] = _selected[1] = -1;
	_ambientTicks = _tallyTicks = 0;
	_lastAmbient = _lastPraise = _lastComment = -1;
	_staticSoundPlayed = false;
}

void MinigameBbTv::endGame() {
	_gameState = kGSGameOver;
	_running = _bonus = _tally = false;
	_hiScore = MAX(_hiScore, _score);
	playSound(_vm->getRandom(2) ? 17 : 39);
}

void MinigameBbTv::advanceRound() {
	if (_staticMin > 20)
		_staticMin -= 20;
	if (_staticMax > 40 && _staticMax - 40 > _staticMin)
		_staticMax -= 40;
	_target = _score + 30;
	_goodChance = _round <= 3 ? 20 : _round <= 6 ? 30 : _round <= 9 ? 40 : 50;
}

void MinigameBbTv::startBonus() {
	int characters[4] = {8, 8, 8, 8};
	for (int i = 0; i < 4; ++i) {
		int choice;
		bool duplicate;
		do {
			choice = _vm->getRandom(7);
			duplicate = false;
			for (int j = 0; j < 4; ++j)
				duplicate |= characters[j] == choice;
		} while (duplicate);
		characters[i] = choice;
	}
	// A second half can land in an undisplayed tenth cell.
	// The original leaves it uninitialized; use zero to allow that outcome safely.
	int channels[kTvCount + 1] = {};
	for (int i = 0; i < 4; ++i) {
		int slot;
		do {
			slot = _vm->getRandom(kTvCount);
		} while (channels[slot]);
		channels[slot] = 20 + characters[i] * 2;
		do {
			slot = _vm->getRandom(kTvCount + 1);
		} while (channels[slot]);
		channels[slot] = 21 + characters[i] * 2;
	}
	setTiles(35, 25, kPhaseBonus);
	for (int i = 0; i < kTvCount; ++i)
		_objects[i + kFirstTv].channel = channels[i] ? channels[i] : 34;
	_bonus = _running = true;
	_timeLeft = 1200;
	_pairsFound = _bonusPoints = _selectedCount = _pairDelay = 0;
	_selected[0] = _selected[1] = -1;
}

void MinigameBbTv::endBonus() {
	if (!_bonus)
		return;
	_bonus = false;
	_selectedCount = 0;
	_selected[0] = _selected[1] = -1;
	setTiles(54, 5, kPhaseNextRound);
	if (_bonusPoints)
		_tally = true;
	else
		advanceRound();
}

void MinigameBbTv::resolvePair() {
	if (_selectedCount != 2)
		return;
	Obj *a = &_objects[_selected[0]];
	Obj *b = &_objects[_selected[1]];
	if (((a->channel ^ b->channel) & ~1) == 0) {
		setAnimation(a, 54);
		setAnimation(b, 54);
		a->kind = b->kind = 5;
		_bonusPoints += kPairPoints[_pairsFound++];
		if (_pairsFound == 4)
			endBonus();
	} else {
		hideBonus(a, _selected[0]);
		hideBonus(b, _selected[1]);
	}
	_selectedCount = 0;
	_selected[0] = _selected[1] = -1;
}

void MinigameBbTv::updateStatus(int mouseX, int mouseY, uint mouseButtons) {
	const bool click = (mouseButtons & kLeftButtonClicked) != 0;
	_objects[0].x = mouseX;
	_objects[0].y = mouseY;
	if (_gameState == kGSTitleScreen) {
		if (click) {
			startGame();
			return;
		}
		stepAnimation(&_objects[1], true);
		stepAnimation(&_objects[2], true);
		return;
	}
	if (_gameState == kGSGameOver) {
		if (click)
			startGame();
		return;
	}
	if (_tally && (++_tallyTicks & 3) == 0) {
		if (_bonusPoints) {
			--_bonusPoints;
			++_score;
			playSound(4);
		} else {
			advanceRound();
			_tally = false;
		}
	}
	if (_running) {
		if (_timeLeft) {
			--_timeLeft;
		} else {
			_running = false;
			if (_bonus) {
				endBonus();
			} else {
				++_round;
				if (_round % 3 == 0) {
					setTiles(54, 5, kPhaseEnterBonus);
				} else if (_score >= _target) {
					setTiles(54, 5, kPhaseNextRound);
					advanceRound();
				} else {
					endGame();
					return;
				}
			}
		}
		if (!_bonus && (++_ambientTicks & 63) == 0 && !speechPlaying()) {
			int choice = _vm->getRandom(64);
			if (choice < 6 && choice != _lastAmbient) {
				_lastAmbient = choice;
				playSound(kAmbientSounds[choice]);
			}
		}
	}
	if (click) {
		for (int i = 0; i < kTvCount; ++i) {
			const Rect &r = kScreenRects[i];
			if (mouseX >= r.left && mouseX <= r.right && mouseY >= r.top && mouseY <= r.bottom) {
				_objects[i + kFirstTv].clicked = true;
				_objects[1].clicked = true;
				break;
			}
		}
	}
	updateObjs();
}

void MinigameBbTv::updateObjs() {
	if (_bonus && _selectedCount == 2 &&
		_objects[_selected[0]].channel != 34 && _objects[_selected[1]].channel != 34) {
		if (_pairDelay)
			--_pairDelay;
		else
			resolvePair();
	}
	for (int i = 1; i < kMaxObjectsCount; ++i) {
		Obj *obj = &_objects[i];
		switch (obj->kind) {
		case 2: // Remote control.
			if (obj->clicked && stepAnimation(obj, true))
				obj->clicked = false;
			break;
		case 3: // Switched off.
			if (_tally)
				break;
			if (obj->phase == kPhaseStarting) {
				if (obj->timer)
					--obj->timer;
				else {
					setAnimation(obj, 53);
					obj->kind = 4;
				}
			} else if (obj->phase == kPhaseEnterBonus) {
				setTiles(53, 4, kPhaseBonus);
			}
			break;
		case 4: // Power on.
			if (stepAnimation(obj, false)) {
				if (obj->phase == kPhaseBonus) {
					if (_score >= _target)
						startBonus();
					else {
						endGame();
						return;
					}
				} else {
					setAnimation(obj, 11);
					obj->kind = 6;
					obj->channel = 0;
					obj->phase = kPhaseStatic;
					// Power-on always uses the original 60..239 delay.
					obj->timer = 60 + _vm->getRandom(180);
					if (!_staticSoundPlayed) {
						playSound(6);
						_staticSoundPlayed = true;
					}
				}
			}
			break;
		case 5: // Power off, round transition or matched bonus pair.
			if (stepAnimation(obj, false)) {
				if (obj->phase == kPhaseNextRound) {
					obj->phase = kPhaseStarting;
					obj->timer = 120;
					_timeLeft = 2400;
					_running = false;
				}
				setAnimation(obj, 52);
				obj->kind = 3;
			}
			break;
		case 6: // Static.
			stepAnimation(obj, true);
			if (obj->phase == kPhaseStatic) {
				if (obj->timer)
					--obj->timer;
				else
					randomChannel(obj, i);
				obj->clicked = false;
			}
			break;
		case 40: // Beavis bonus trap plays once, then ends the bonus.
			if (stepAnimation(obj, false))
				endBonus();
			break;
		default:
			if (obj->kind < 7 || obj->kind > 38)
				break;
			stepAnimation(obj, true);
			if (obj->phase == kPhaseProgram || obj->phase == kPhaseChanged) {
				if (obj->timer) {
					--obj->timer;
					if (obj->clicked)
						changeChannel(obj, i);
				} else {
					if (obj->phase == kPhaseProgram && !(obj->channel & 1)) {
						playSound(2);
						_score = MAX(0, _score - 2);
					}
					staticChannel(obj);
				}
			} else if (obj->phase == kPhaseBonus && obj->clicked) {
				obj->clicked = false;
				if (_selectedCount >= 2) {
					playSound(2);
					break;
				}
				_selected[_selectedCount++] = i;
				revealBonus(obj);
				_pairDelay = 60;
				if (_selectedCount == 2 && obj->channel != 34) {
					int first = _objects[_selected[0]].channel;
					playSound(((first ^ obj->channel) & ~1) == 0 ? 3 : 2);
				}
			}
			break;
		}
	}
}

void MinigameBbTv::staticChannel(Obj *obj) {
	obj->channel = 0;
	obj->kind = kChannels[0].kind;
	setAnimation(obj, kChannels[0].animIndex);
	obj->phase = kPhaseStatic;
	obj->timer = _staticMin + _vm->getRandom(_staticMax - _staticMin);
}

void MinigameBbTv::randomChannel(Obj *obj, int index) {
	// Odd channels are good; even channels are bad. The inclusive original
	// comparison gives 21%, 31%, 41%, then 51% good programs.
	obj->channel = _vm->getRandom(9) * 2 + 1;
	if (_vm->getRandom(100) > _goodChance)
		++obj->channel;
	const TvChannel &channel = kChannels[obj->channel];
	setAnimation(obj, channel.animIndex);
	obj->kind = channel.kind;
	obj->phase = kPhaseProgram;
	obj->timer = _round < 3 ? 240 + _vm->getRandom(120) : 180 + _vm->getRandom(180);
	if (channel.soundGroup && !speechPlaying() && _vm->getRandom(4) == 0)
		playSound(channelComment(channel.soundGroup));
	synchronize(obj, index);
	_running = true;
}

void MinigameBbTv::changeChannel(Obj *obj, int index) {
	int speech = 0;
	if (obj->channel & 1) {
		++obj->channel;
		_score = MAX(0, _score - 2);
		playSound(40);
		if (!speechPlaying()) {
			int group = kChannels[obj->channel].soundGroup;
			speech = group ? channelComment(group) : kCriticismSounds[_vm->getRandom(4)];
		}
	} else {
		--obj->channel;
		++_score;
		playSound(4);
		if (!speechPlaying()) {
			int group = kChannels[obj->channel].soundGroup;
			if (group) {
				speech = channelComment(group);
			} else {
				int choice = _vm->getRandom(10);
				if (choice < 5 && choice != _lastPraise) {
					_lastPraise = choice;
					speech = kPraiseSounds[choice];
				}
			}
		}
	}
	const TvChannel &channel = kChannels[obj->channel];
	setAnimation(obj, channel.animIndex);
	obj->kind = channel.kind;
	obj->phase = kPhaseChanged;
	obj->timer = 120;
	playSound(speech);
	synchronize(obj, index);
}

void MinigameBbTv::hideBonus(Obj *obj, int index) {
	setAnimation(obj, 35);
	obj->kind = 25;
	obj->phase = kPhaseBonus;
	synchronize(obj, index);
}

void MinigameBbTv::revealBonus(Obj *obj) {
	const TvChannel &channel = kChannels[obj->channel];
	setAnimation(obj, channel.animIndex);
	obj->kind = channel.kind;
	obj->phase = kPhaseRevealed;
	if (obj->channel == 34)
		playSound(7);
}

bool MinigameBbTv::run(bool fromMainGame) {
	_fromMainGame = fromMainGame;
	_gameDone = _gameResult = false;
	_hiScore = loadHiscore(0);
	_numbersAnim = getAnimation(2);
	_spriteModule = new SpriteModule();
	_spriteModule->load("BBGFX.000");
	Palette palette = _spriteModule->getPalette();
	_vm->_screen->setPalette(palette);
	_vm->_sound->unloadSounds();
	loadSounds();
	initTitle();
	_gameTicks = _vm->_system->getMillis();
	_tickFraction = 0;
	drawSprites();
	while (!_vm->shouldQuit() && !_gameDone) {
		_vm->updateEvents();
		if (_vm->_customAction == kActionEscape)
			_gameDone = true;
		else
			update();
	}
	if (_gameState != kGSTitleScreen)
		_hiScore = MAX(_hiScore, _score);
	saveHiscore(0, _hiScore);
	_vm->_sound->unloadSounds();
	delete _spriteModule;
	_spriteModule = nullptr;
	return false;
}

void MinigameBbTv::update() {
	uint32 now = _vm->_system->getMillis();
	// Keep the fractional tick: truncating 1000 / 60 each frame runs fast.
	// Capping elapsed time at 250 ms limits catch-up to 15 ticks.
	_tickFraction += MIN<uint32>(now - (uint32)_gameTicks, 250) * 60;
	_gameTicks = now;
	int ticks = _tickFraction / 1000;
	_tickFraction %= 1000;
	if (ticks == 0) {
		_vm->_system->delayMillis(1);
		return;
	}
	while (ticks-- && !_gameDone) {
		updateStatus(_vm->_mouseX, _vm->_mouseY, _vm->_mouseButtons);
		_vm->_mouseButtons &= ~kAnyButtonClicked;
	}
	drawSprites();
}

bool MinigameBbTv::speechPlaying() {
	return isAnySoundPlaying(kSpeechSounds, ARRAYSIZE(kSpeechSounds));
}

int MinigameBbTv::channelComment(int group) {
	if (!group)
		return 0;
	int sound = kCommentSounds[group][_vm->getRandom(kCommentCount[group])];
	if (sound == _lastComment)
		return 0;
	_lastComment = sound;
	return sound;
}

void MinigameBbTv::loadSounds() {
	for (uint i = 0; i < kSoundFilenamesCount; ++i)
		_vm->_sound->loadSound(kSoundFilenames[i]);
}

} // End of namespace Bbvs
