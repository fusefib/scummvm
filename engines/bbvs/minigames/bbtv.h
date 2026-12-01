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

#ifndef BBVS_MINIGAMES_BBTV_H
#define BBVS_MINIGAMES_BBTV_H

#include "bbvs/minigames/minigame.h"

namespace Bbvs {

class MinigameBbTv : public Minigame {
public:
	MinigameBbTv(BbvsEngine *vm) : Minigame(vm) {};
	bool run(bool fromMainGame) override;
public:

	struct Obj {
		int kind;
		int x, y;
		const ObjAnimation *anim;
		int frameIndex;
		int ticks;
		bool clicked;
		int channel;
		int phase;
		int timer;
	};

	enum {
		kMaxObjectsCount = 11,
		kTvCount = 9,
		kFirstTv = 2
	};

	enum {
		kGSTitleScreen = 0,
		kGSPlaying = 1,
		kGSGameOver = 2
	};

	enum {
		kPhaseStarting = 0,
		kPhaseStatic = 1,
		kPhaseProgram = 2,
		kPhaseChanged = 3,
		kPhaseEnterBonus = 4,
		kPhaseBonus = 5,
		kPhaseRevealed = 6,
		kPhaseNextRound = 7
	};

	Obj _objects[kMaxObjectsCount];

	int _score, _hiScore;
	int _target;
	int _round;
	int _timeLeft;
	int _staticMin, _staticMax;
	int _goodChance;
	bool _running;
	bool _bonus;
	bool _tally;
	int _bonusPoints;
	int _pairsFound;
	int _selectedCount;
	int _selected[2];
	int _pairDelay;
	int _ambientTicks;
	int _tallyTicks;
	int _lastAmbient;
	int _lastPraise;
	int _lastComment;
	int _tickFraction;
	bool _staticSoundPlayed;

	const ObjAnimation *getAnimation(int animIndex);

	void drawSprites();

	void setAnimation(Obj *obj, int animIndex);
	bool stepAnimation(Obj *obj, bool loop);
	void synchronize(Obj *obj, int index);
	void setTiles(int animIndex, int kind, int phase);
	void initTitle();
	void startGame();
	void endGame();
	void advanceRound();
	void startBonus();
	void endBonus();
	void resolvePair();

	void updateStatus(int mouseX, int mouseY, uint mouseButtons);

	void updateObjs();
	void staticChannel(Obj *obj);
	void randomChannel(Obj *obj, int index);
	void changeChannel(Obj *obj, int index);
	void hideBonus(Obj *obj, int index);
	void revealBonus(Obj *obj);

	void update();

	bool speechPlaying();
	int channelComment(int group);
	void loadSounds();

};

} // End of namespace Bbvs

#endif // BBVS_MINIGAMES_BBTV_H
