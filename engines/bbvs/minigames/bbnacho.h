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

#ifndef BBVS_MINIGAMES_BBNACHO_H
#define BBVS_MINIGAMES_BBNACHO_H

#include "bbvs/minigames/minigame.h"

namespace Bbvs {

class MinigameBbNacho : public Minigame {
public:
	MinigameBbNacho(BbvsEngine *vm);
	bool run(bool fromMainGame) override;
public:

	struct Obj {
		int kind;
		int x, y;
		int32 vx, vy;
		int32 fx, fy;
		int animIndex;
		int frameIndex;
		int ticks;
		int status; // Actor state, pickup flags/damage, or ball phase.
		int subtype;
		int timer;
	};

	enum {
		kMaxObjectsCount = 256,
		kPersistentObjectsCount = 4,
		kMeterMax = 512
	};

	enum {
		kGSTitleScreen = 0,
		kGSPlaying = 1,
		kGSGameOver = 2
	};

	enum {
		kObjUnused = 0,
		kObjBall = 1,
		kObjItem = 2,
		kObjDebris = 3,
		kObjButthead = 4,
		kObjPlayer = 5,
		kObjWorker = 6,
		kObjPopup = 7
	};

	enum {
		kBallRest = 0,
		kBallOutward = 1,
		kBallImpact = 2,
		kBallReturn = 3
	};

	struct ObjInit {
		int animIndex;
		int kind;
		int status;
	};

	struct Pillar {
		int animIndex;
		int x, y;
	};

	Obj _objects[kMaxObjectsCount];
	Obj _collisionPlayer;

	int _score, _hiScore;
	int _health;
	int _sugar;
	int _walkSpeed;
	int _previousX;
	int _missedFood;

	uint16 _ballAngle;
	int _ballTick;
	int _lastWorkerColumn;
	uint16 _paperDelay;

	bool _cornholio;
	bool _paperPending;
	bool _paperRequested;
	bool _duck;
	bool _startVoice;
	bool _endVoice;
	int _lastBeavisSound;
	int _lastButtheadSound;
	int _endTicks;

	byte _white, _red, _green, _black;

	const ObjAnimation *getAnimation(int animIndex);
	const BBRect *getHitFrameRects(int animIndex);

	void drawNumberAt(DrawList &drawList, int value, int x, int y);
	void drawObject(DrawList &drawList, const Obj *obj, int priority);
	void drawSprites();

	void initPalette();
	void initTitle();
	void startGame();
	void setAnimation(Obj *obj, int animIndex, int kind);
	void setState(Obj *obj, int state, int x, int y);
	bool animate(Obj *obj);
	Obj *getFreeObject();
	bool isHit(const Obj *obj1, bool hitRect1, const Obj *obj2, bool hitRect2);

	void updateStatus(int mouseX, int mouseY, uint mouseButtons);
	void updateObjs();
	void updatePlayer(Obj *obj);
	void updateBall(Obj *obj);
	void updateButthead(Obj *obj);
	void updateWorker(Obj *obj);
	void updateItem(Obj *obj);
	void updateDebris(Obj *obj);

	void spawnButtheadItem(int column);
	void spawnWorkerItem(int column);
	void spawnRubble();

	void popup(Obj *obj, int animIndex);
	void addHealth(Obj *obj, int amount);
	void addSugar(Obj *obj, int amount);
	void addScore(Obj *obj, int amount);
	void damage(int amount);
	void activateCornholio(Obj *obj, int state);
	void finishPlayerAnimation(Obj *obj, bool left, bool hurt);
	int sine(uint16 angle, int length) const;

	void beavisVoice(int sound);
	void buttheadVoice(int sound);
	bool beavisSpeaking();
	bool buttheadSpeaking();

	void loadSounds();

};

} // End of namespace Bbvs

#endif // BBVS_MINIGAMES_BBNACHO_H
