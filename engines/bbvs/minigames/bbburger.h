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

#ifndef BBVS_MINIGAMES_BBBURGER_H
#define BBVS_MINIGAMES_BBBURGER_H

#include "bbvs/minigames/minigame.h"

namespace Bbvs {

class MinigameBbBurger : public Minigame {
public:
	MinigameBbBurger(BbvsEngine *vm);
	bool run(bool fromMainGame) override;
public:

	struct Obj {
		int kind;
		int x, y;
		int animIndex;
		int frameIndex;
		int ticks;
		int state;
		int status;
		int counter;
		int exitPreset;
		int identity;
		int slot; // Queue position, or points after serving.
	};

	enum {
		kMaxObjectsCount = 256,
		kQueueLength = 6,
		kStockLimit = 3,
		kCustomerTypes = 11
	};

	enum {
		kGSTitleScreen,
		kGSPlaying,
		kGSGameOver
	};

	// Values stored in the original object preset table.
	enum {
		kUnused = 0,
		kCursor = 1,
		kLoopingAnimation = 2,
		kFood = 3,
		kProjectile = 4,
		kFanOrDriveThrow = 5,
		kRat = 6,
		kManager = 7,
		kCustomer = 8,
		kBeavis = 9,
		kButthead = 10,
		kCar1 = 11,
		kCar2 = 12,
		kCar3 = 13,
		kAngryDriver = 14
	};

	enum {
		kCursorObject,
		kFanObject,
		kBeavisObject,
		kButtheadObject,
		kManagerObject,
		kFirstFreeObject
	};

	Obj _objects[kMaxObjectsCount];
	Obj *_queue[2][kQueueLength];
	Obj *_bags[kStockLimit];
	Obj *_specials[kStockLimit];
	Obj *_cookingBag;
	Obj *_ratPlate;
	Obj *_rat;
	Obj *_car;
	Obj *_impatient[2];

	uint32 _score, _hiScore;
	int _warnings;
	int _bagCount;
	int _specialCount;
	int _spawnDelay[2];
	int _lastCar;
	int _lastSpeech;
	int _actionRegion;
	int _actionButton;

	bool _playing;
	bool _ending;
	bool _preparingRat;
	bool _fanUsed;
	bool _fanPending;
	bool _throwActive;
	bool _firing[2];

	byte _meterColors[3];

	const ObjAnimation *getAnimation(int animIndex) const;

	void drawSprites();

	Obj *getFreeObject();
	void setAnimation(Obj *obj, int animIndex);
	void setPreset(Obj *obj, int preset);
	bool animate(Obj *obj);
	bool intersectsCustomer(const Obj *food, const Obj *customer) const;
	bool contains(const Obj *obj, int x, int y) const;

	void initPalette();
	void initTitle();
	void initGame();

	void updateStatus(int mouseX, int mouseY, uint mouseButtons);
	void click(int x, int y, int button);
	void gameOver();

	void spawn();
	void spawnCustomer(int side);
	void spawnRat();
	void spawnCar();
	int customerCount() const;

	void updateObjs();
	void updateFood(Obj *obj);
	void updateProjectile(Obj *obj);
	void updateThrow(Obj *obj);
	void updateRat(Obj *obj);
	void updateManager(Obj *obj);
	void updateCustomer(Obj *obj);
	void updateBeavis(Obj *obj);
	void updateButthead(Obj *obj);
	void updateCar(Obj *obj);
	void updateAngryDriver(Obj *obj);

	bool chooseThrow(Obj *obj, bool special);
	void makeFood();
	void serve(Obj *obj, int side, int points);
	void serveQueue(int side, int points);
	void removeCustomer(Obj *obj, int side);
	void changeScore(int delta);

	void speech(const uint *sounds, uint count);
	void customerSpeech(const Obj *obj, bool special);
	void idleSpeech();

	void loadSounds();

};

} // End of namespace Bbvs

#endif // BBVS_MINIGAMES_BBBURGER_H
