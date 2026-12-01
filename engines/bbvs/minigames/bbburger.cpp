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

#include "bbvs/minigames/bbburger.h"

#include "common/rect.h"
#include "graphics/palette.h"

namespace Bbvs {

// Found only in "MTV's Beavis and Butt-Head: Little Thingies" (1996)

static const int kPresets[][2] = {
	{0, 0},
	{42, 3},
	{43, 3},
	{44, 3},
	{45, 3},
	{45, 3},
	{46, 3},
	{47, 3},
	{48, 4},
	{49, 4},
	{50, 4},
	{51, 4},
	{40, 5},
	{39, 5},
	{41, 5},
	{52, 6},
	{53, 6},
	{54, 6},
	{55, 6},
	{56, 6},
	{57, 6},
	{58, 6},
	{59, 6},
	{10, 7},
	{11, 7},
	{12, 7},
	{13, 7},
	{14, 7},
	{32, 9},
	{33, 9},
	{34, 9},
	{35, 9},
	{36, 9},
	{37, 9},
	{38, 9},
	{15, 10},
	{16, 10},
	{17, 10},
	{18, 10},
	{19, 10},
	{20, 10},
	{21, 10},
	{22, 10},
	{23, 10},
	{24, 10},
	{25, 10},
	{26, 10},
	{27, 10},
	{28, 10},
	{29, 10},
	{30, 10},
	{31, 10},
	{60, 11},
	{63, 12},
	{66, 13},
	{61, 11},
	{64, 12},
	{67, 13},
	{62, 11},
	{65, 12},
	{68, 13},
	{69, 14},
	{70, 14},
	{71, 14},
	{72, 14},
	{73, 14},
	{74, 14},
	{75, 14},
	{76, 14},
	{77, 14},
	{96, 8},
	{97, 8},
	{98, 8},
	{99, 8},
	{100, 8},
	{101, 8},
	{78, 8},
	{79, 8},
	{80, 8},
	{81, 8},
	{82, 8},
	{83, 8},
	{84, 8},
	{85, 8},
	{86, 8},
	{87, 8},
	{88, 8},
	{89, 8},
	{90, 8},
	{91, 8},
	{92, 8},
	{93, 8},
	{94, 8},
	{95, 8},
	{102, 8},
	{103, 8},
	{104, 8},
	{105, 8},
	{106, 8},
	{107, 8},
	{108, 8},
	{109, 8},
	{110, 8},
	{111, 8},
	{112, 8},
	{113, 8},
	{114, 8},
	{115, 8},
	{116, 8},
	{117, 8},
	{118, 8},
	{119, 8},
	{120, 8},
	{121, 8},
	{122, 8},
	{123, 8},
	{124, 8},
	{125, 8},
	{126, 8},
	{127, 8},
	{128, 8},
	{129, 8},
	{130, 8},
	{131, 8},
	{132, 8},
	{133, 8},
	{134, 8},
	{135, 8},
	{136, 8},
	{137, 8},
	{138, 8},
	{139, 8},
	{140, 8},
	{141, 8},
	{142, 8},
	{143, 8}
};

// Secondary interaction rectangles for food presets 8, 9, 10 and 11.
static const BBRect kFoodRects[] = {
	{-9, -8, 20, 17},
	{-10, -8, 21, 18},
	{-10, -8, 22, 17},
	{-10, -9, 22, 19}
};

static const char * const kSoundFilenames[] = {
	"disclaim.aif", "buzzer.aif", "bing.aif", "beavism9.aif", "befodsir.aif",
	"bestupid.aif", "boohbaby.aif", "burgopen.aif", "custsuck.aif", "dillhole.aif",
	"drivethr.aif", "dubhorn1.aif", "dubhorn2.aif", "dubhorn3.aif", "dudehere.aif",
	"dudfreak.aif", "engrev1.aif", "fanhit.aif", "fanhung.aif", "fanpig.aif",
	"faster.aif", "foodcool.aif", "hamredy.aif", "hehungry.aif", "helpsir.aif",
	"heybabyb.aif", "horn1.aif", "horn2.aif", "horn3.aif", "howwasit.aif",
	"jobssuck.aif", "justkid.aif", "laugh1.aif", "leftover.aif", "lookpiss.aif",
	"losers.aif", "meatflor.aif", "meatno.aif", "nopay.aif", "opening.aif",
	"pulaway1.aif", "rat.aif", "ratbust.aif", "roadkill.aif", "roadkil1.aif",
	"screech.aif", "sidebutt.aif", "sorrysir.aif", "spatula.aif", "special.aif",
	"thankyou.aif", "thatcool.aif", "thruplea.aif", "toddscar.aif", "turd.aif",
	"verymuch.aif", "weredead.aif", "whoa.aif", "yourdumb.aif", "h4362.aif",
	"1yourout.aif"
};

static const uint kSoundFilenamesCount = ARRAYSIZE(kSoundFilenames);

static const int16 kSpawnRanges[] = {
	78, 260, 52, 260, 52, 234, 52, 208, 52, 182, 26, 182,
	26, 156, 26, 130
};

static const int16 kCapacity[] = {
	1, 2, 3, 3, 3, 4, 4, 4, 5, 5, 5, 6,
	6, 6, 7, 7, 7, 7, 8, 8, 8, 8, 9, 9,
	9, 9, 10, 10, 10, 10, 10, 11
};

static const int16 kLeftTypes[] = {
	70, 76, 94, 100, 82, 88, 112, 118, 124, 130, 106
};

static const int16 kRightTypes[] = {
	73, 79, 97, 103, 85, 91, 115, 121, 127, 133, 109
};

static const int kRightPositions[] = {
	216, 242, 268, 294, 320, 346
};

static const int kLeftPositions[] = {
	110, 84, 58, 32, 6, -20
};

static const uint kSpeech[] = {
	5, 6, 7, 8, 9, 10, 11, 15, 16, 19, 20, 22,
	23, 24, 25, 26, 30, 32, 33, 34, 35, 36, 37, 38,
	39, 40, 42, 43, 44, 45, 47, 48, 49, 50, 51, 52,
	53, 54, 56, 58, 59
};

static const uint kServeSpeech[] = {
	5, 15, 16, 22, 24, 30, 35, 36, 37, 38, 48, 51,
	56
};

static const uint kServeSpecialSpeech[] = {
	9, 50
};

static const uint kOpeningSpeech[] = {
	8, 40
};

static const uint kRatSpeech[] = {
	42, 49
};

static const uint kMissedRatSpeech[] = {
	6, 59
};

static const uint kCookRatSpeech[] = {
	43, 10, 58
};

static const uint kFanSpeech[] = {
	19, 20, 52, 34, 33
};

static const uint kHungrySpeech[] = {
	21, 23, 21
};

static const uint kCarSpeech[] = {
	39, 53
};

static const uint kMissedSpecialSpeech[] = {
	44, 45
};

MinigameBbBurger::MinigameBbBurger(BbvsEngine *vm) : Minigame(vm) {
	memset(_objects, 0, sizeof(_objects));
	memset(_queue, 0, sizeof(_queue));
	memset(_bags, 0, sizeof(_bags));
	memset(_specials, 0, sizeof(_specials));
	_cookingBag = _ratPlate = _rat = _car = nullptr;
	_impatient[0] = _impatient[1] = nullptr;
	_score = _hiScore = _warnings = _bagCount = _specialCount = 0;
	_spawnDelay[0] = _spawnDelay[1] = 0;
	_lastCar = _lastSpeech = _actionRegion = _actionButton = 0;
	_playing = _ending = _preparingRat = _fanUsed = false;
	_fanPending = _throwActive = _firing[0] = _firing[1] = false;
	memset(_meterColors, 0, sizeof(_meterColors));
}

MinigameBbBurger::Obj *MinigameBbBurger::getFreeObject() {
	for (int i = kFirstFreeObject; i < kMaxObjectsCount; ++i) {
		if (!_objects[i].kind) {
			memset(&_objects[i], 0, sizeof(Obj));
			return &_objects[i];
		}
	}
	return nullptr;
}

void MinigameBbBurger::setAnimation(Obj *obj, int animIndex) {
	const ObjAnimation *anim = getAnimation(animIndex);
	obj->animIndex = animIndex;
	obj->frameIndex = 0;
	obj->ticks = anim->frameTicks[0];
}

// Customer movement states use different numbers from animation presets.
void MinigameBbBurger::setPreset(Obj *obj, int preset) {
	assert(preset > 0 && preset < ARRAYSIZE(kPresets));
	setAnimation(obj, kPresets[preset][0]);
	obj->kind = kPresets[preset][1];
	obj->state = preset;
}

bool MinigameBbBurger::animate(Obj *obj) {
	if (--obj->ticks > 0)
		return false;
	const ObjAnimation *anim = getAnimation(obj->animIndex);
	bool wrapped = ++obj->frameIndex >= anim->frameCount;
	if (wrapped)
		obj->frameIndex = 0;
	obj->ticks = anim->frameTicks[obj->frameIndex];
	return wrapped;
}

void MinigameBbBurger::initPalette() {
	Palette palette = _spriteModule->getPalette();
	_vm->_screen->setPalette(palette);
	Graphics::Palette colors(palette.data, palette.count);
	_meterColors[0] = palette.start + colors.findBestColor(255, 255, 255, Graphics::kColorDistanceEuclidean);
	_meterColors[1] = palette.start + colors.findBestColor(255, 0, 0, Graphics::kColorDistanceEuclidean);
	_meterColors[2] = palette.start + colors.findBestColor(0, 255, 0, Graphics::kColorDistanceEuclidean);
}

void MinigameBbBurger::initTitle() {
	memset(_objects, 0, sizeof(_objects));
	_gameState = kGSTitleScreen;
	Obj *cursor = &_objects[kCursorObject];
	cursor->kind = kCursor;
	cursor->x = 160;
	cursor->y = 100;
	setAnimation(cursor, 4);
	for (int i = 1; i <= 2; ++i) {
		_objects[i].kind = kLoopingAnimation;
		_objects[i].x = i == 1 ? 40 : 280;
		_objects[i].y = 240;
		setAnimation(&_objects[i], i == 1 ? 6 : 7);
	}
}

void MinigameBbBurger::initGame() {
	memset(_objects, 0, sizeof(_objects));
	memset(_queue, 0, sizeof(_queue));
	memset(_bags, 0, sizeof(_bags));
	memset(_specials, 0, sizeof(_specials));
	_cookingBag = _ratPlate = _rat = _car = nullptr;
	_impatient[0] = _impatient[1] = nullptr;
	_score = _bagCount = _specialCount = 0;
	_warnings = 3;
	_spawnDelay[0] = _spawnDelay[1] = 0;
	_actionRegion = _actionButton = 0;
	_playing = true;
	_ending = _preparingRat = _fanUsed = _fanPending = false;
	_throwActive = _firing[0] = _firing[1] = false;
	_gameState = kGSPlaying;
	_objects[kCursorObject].kind = kCursor;
	setAnimation(&_objects[kCursorObject], 0);
	_objects[kFanObject].kind = kLoopingAnimation;
	_objects[kFanObject].x = 65;
	_objects[kFanObject].y = 22;
	setAnimation(&_objects[kFanObject], 9);
	setPreset(&_objects[kBeavisObject], 28);
	_objects[kBeavisObject].x = 220;
	_objects[kBeavisObject].y = 108;
	setPreset(&_objects[kButtheadObject], 35);
	_objects[kButtheadObject].x = 162;
	_objects[kButtheadObject].y = 151;
	setPreset(&_objects[kManagerObject], 23);
	_objects[kManagerObject].x = 91;
	_objects[kManagerObject].y = 151;
	speech(kOpeningSpeech, ARRAYSIZE(kOpeningSpeech));
}

void MinigameBbBurger::changeScore(int delta) {
	if (delta < 0 && _score < (uint32)-delta)
		_score = 0;
	else
		_score += delta;
}

void MinigameBbBurger::speech(const uint *sounds, uint count) {
	if (isAnySoundPlaying(kSpeech, ARRAYSIZE(kSpeech)))
		return;
	const int sound = sounds[_vm->getRandom(count)];
	if (sound != _lastSpeech) {
		playSound(sound);
		_lastSpeech = sound;
	}
}

bool MinigameBbBurger::contains(const Obj *obj, int x, int y) const {
	const BBRect &r = getAnimation(obj->animIndex)->frameRects[obj->frameIndex];
	return r.width > 0 && r.height > 0 && x >= obj->x + r.x &&
		x <= obj->x + r.x + r.width && y >= obj->y + r.y && y <= obj->y + r.y + r.height;
}

// Serving uses fixed screen regions; right click selects a rodent special.
void MinigameBbBurger::click(int x, int y, int button) {
	static const int kClickRegions[][4] = {
		{10, 79, 41, 139}, {25, 2, 105, 42},
		{0, 120, 142, 239}, {184, 120, 319, 239}
	};
	for (int i = 0; i < 4; ++i) {
		if (x < kClickRegions[i][0] || x > kClickRegions[i][2] || y < kClickRegions[i][1] || y > kClickRegions[i][3])
			continue;
		const int region = i + 1;
		if (region == 2 && (button == kRightButtonDown || _fanUsed)) {
			_actionRegion = _actionButton = 0;
			return;
		}
		if (region == 2 && button == kLeftButtonDown)
			_fanPending = true;
		if (region >= 3 && (button == kLeftButtonDown || _specialCount > 0))
			_firing[region - 3] = true;
		_actionRegion = region;
		_actionButton = button;
		return;
	}
	if (_rat && !_rat->status && contains(_rat, x, y))
		_rat->status = 1;
}

int MinigameBbBurger::customerCount() const {
	int count = 0;
	for (int side = 0; side < 2; ++side)
		for (int i = 0; i < kQueueLength; ++i)
			if (_queue[side][i])
				++count;
	return count;
}

void MinigameBbBurger::spawnCustomer(int side) {
	if (_spawnDelay[side])
		return;
	int slot = -1;
	for (int i = kQueueLength - 1; i >= 0 && !_queue[side][i]; --i)
		slot = i;
	int band = (_score >> 8) & 31;
	if (customerCount() >= kCapacity[band] || slot < 0 || (_score < 500 && slot != 0))
		return;
	int identity = _vm->getRandom(kCustomerTypes);
	for (int attempts = 0; attempts < kCustomerTypes; ++attempts) {
		bool present = false;
		for (int i = kFirstFreeObject; i < kMaxObjectsCount; ++i)
			if (_objects[i].kind == kCustomer && _objects[i].identity == identity)
				present = true;
		if (!present)
			break;
		identity = (identity + 1) % kCustomerTypes;
		if (attempts == kCustomerTypes - 1)
			return;
	}
	Obj *obj = getFreeObject();
	if (!obj)
		return;
	const int preset = side ? kRightTypes[identity] : kLeftTypes[identity];
	setPreset(obj, preset);
	obj->status = preset;
	obj->exitPreset = preset + 2;
	obj->identity = identity;
	obj->slot = slot;
	obj->state = side ? 4 : 0;
	obj->x = side ? 352 : -32;
	obj->y = 206;
	_queue[side][slot] = obj;
	band = _score < 4096 ? _score >> 9 : 7;
	const int lo = kSpawnRanges[band * 2];
	const int hi = kSpawnRanges[band * 2 + 1];
	_spawnDelay[side] = lo + _vm->getRandom(hi - lo);
}

void MinigameBbBurger::spawnRat() {
	Obj *obj = getFreeObject();
	if (!obj)
		return;
	setPreset(obj, 15);
	obj->x = 265;
	obj->y = 108;
	_rat = obj;
	speech(kRatSpeech, ARRAYSIZE(kRatSpeech));
}

void MinigameBbBurger::spawnCar() {
	if (_car)
		return;
	Obj *obj = getFreeObject();
	if (!obj)
		return;
	int preset;
	do {
		preset = 52 + _vm->getRandom(3);
	} while (preset == _lastCar);
	_lastCar = preset;
	setPreset(obj, preset);
	obj->state = 0;
	obj->x = 17;
	obj->y = 124;
	_car = obj;
	if (preset == 54)
		playSound(54);
	else
		speech(kCarSpeech, ARRAYSIZE(kCarSpeech));
}

void MinigameBbBurger::spawn() {
	for (int side = 0; side < 2; ++side)
		if (_spawnDelay[side])
			--_spawnDelay[side];
	const int value = _vm->getRandom(512);
	spawnCustomer(_score < 50 ? 1 : value & 1);
	if (_score > 250 && value == 0)
		spawnCar();
	if (value == 7 && !_rat && !_preparingRat && _specialCount < kStockLimit)
		spawnRat();
}

void MinigameBbBurger::makeFood() {
	if (_cookingBag || _bagCount >= kStockLimit)
		return;
	Obj *obj = getFreeObject();
	if (!obj)
		return;
	static const int kFoodPresets[] = {1, 2, 3, 3};
	setPreset(obj, kFoodPresets[_vm->getRandom(ARRAYSIZE(kFoodPresets))]);
	obj->x = obj->y = -255;
	obj->counter = 22 + _vm->getRandom(14);
	_cookingBag = obj;
	if (_bagCount > 0 && _bags[_bagCount - 1])
		_bags[_bagCount - 1]->x = _bagCount == 1 ? 184 : 172;
}

void MinigameBbBurger::updateFood(Obj *obj) {
	switch (obj->state) {
	case 1:
	case 2:
	case 3:
		if (obj->counter) {
			--obj->counter;
		} else {
			obj->x = 184;
			obj->y = 109;
			if (animate(obj))
				setPreset(obj, 7);
		}
		break;
	case 4:
		if (obj->x > 130) {
			obj->x -= 4;
		} else if (_specialCount < kStockLimit) {
			static const int kSpecialPositions[] = {108, 95, 82};
			setPreset(obj, 5);
			obj->x = 130;
			obj->y = kSpecialPositions[_specialCount];
			_specials[_specialCount++] = obj;
		}
		break;
	case 6:
		if (!animate(obj))
			break;
		setPreset(obj, 7);
		// A fully wrapped bag becomes available immediately.
		// fall through
	case 7:
		if (_cookingBag == obj && _bagCount < kStockLimit) {
			_cookingBag = nullptr;
			_bags[_bagCount++] = obj;
		}
		break;
	default:
		break;
	}
}

void MinigameBbBurger::updateBeavis(Obj *obj) {
	int next = 0;
	if ((obj->state < 32 || obj->state > 34) && _rat && _rat->status && _rat->x == 208) {
		next = (_rat->state == 19 || _rat->state == 21) ? 32 : 33;
		_rat->kind = kUnused;
		_rat = nullptr;
		_preparingRat = true;
		speech(kCookRatSpeech, ARRAYSIZE(kCookRatSpeech));
	} else {
		switch (obj->state) {
		case 28:
			if (animate(obj)) {
				if (_bagCount < kStockLimit)
					next = 30;
				else if (_vm->getRandom(32) == 0)
					next = 31;
			}
			break;
		case 29:
			if (animate(obj))
				next = 28;
			break;
		case 30:
			if (animate(obj))
				next = 29;
			break;
		case 31:
			if (animate(obj))
				next = 30;
			break;
		case 32:
		case 33:
			if (animate(obj))
				next = 34;
			break;
		case 34:
			if (animate(obj)) {
				next = 28;
				_preparingRat = false;
				_ratPlate = nullptr;
			} else if (obj->frameIndex >= 19 && !_ratPlate) {
				_ratPlate = getFreeObject();
				if (_ratPlate) {
					setPreset(_ratPlate, 4);
					_ratPlate->x = 192;
					_ratPlate->y = 108;
				}
			}
			break;
		default:
			break;
		}
	}
	if (next)
		setPreset(obj, next);
	makeFood();
	if (!_bagCount && _lastSpeech != 21 && _lastSpeech != 23)
		speech(kHungrySpeech, ARRAYSIZE(kHungrySpeech));
}

// Keep the click until Butt-head finishes picking up the food.
bool MinigameBbBurger::chooseThrow(Obj *obj, bool special) {
	if (_impatient[0] || _impatient[1])
		return false;
	bool chosen = false;
	switch (_actionRegion) {
	case 1:
		if (_actionButton == kLeftButtonDown || special) {
			setPreset(obj, special ? 50 : 46);
			chosen = true;
		}
		break;
	case 2:
		if (!_fanUsed && !special) {
			setPreset(obj, 47);
			_fanUsed = true;
			chosen = true;
		}
		break;
	case 3:
	case 4: {
		const int side = _actionRegion - 3;
		if (_actionButton == kLeftButtonDown) {
			if (special) {
				if (_bagCount && obj->state == 43) {
					setPreset(obj, 38);
					chosen = true;
				}
			} else {
				setPreset(obj, side ? 44 : 45);
				chosen = true;
			}
		} else if (special) {
			setPreset(obj, side ? 48 : 49);
			chosen = true;
		} else if (_specialCount && obj->state == 42) {
			setPreset(obj, 40);
			chosen = true;
		}
		if (chosen) {
			obj->status = 0;
			for (int i = 0; i < kQueueLength; ++i) {
				Obj *customer = _queue[side][i];
				if (customer && (side ? customer->x < 320 : customer->x > 0)) {
					customerSpeech(customer, special);
					break;
				}
			}
		}
		break;
	}
	default:
		break;
	}
	_actionRegion = 0;
	return chosen;
}

void MinigameBbBurger::customerSpeech(const Obj *obj, bool special) {
	static const uint kWomenSounds[] = {7, 22, 26, 30, 36, 51, 56};
	static const uint kChildrenSounds[] = {22, 30, 36, 51, 56};
	if (special)
		speech(kServeSpecialSpeech, ARRAYSIZE(kServeSpecialSpeech));
	else if (obj->exitPreset >= 96 && obj->exitPreset <= 105)
		speech(kWomenSounds, ARRAYSIZE(kWomenSounds));
	else if (obj->exitPreset == 114 || obj->exitPreset == 117)
		speech(kChildrenSounds, ARRAYSIZE(kChildrenSounds));
	else
		speech(kServeSpeech, ARRAYSIZE(kServeSpeech));
}

void MinigameBbBurger::idleSpeech() {
	static const uint kWomenSounds[] = {7, 26, 47};
	static const uint kOtherSounds[] = {15, 25, 24, 32, 38};
	for (int side = 1; side >= 0; --side) {
		for (int i = 0; i < kQueueLength; ++i) {
			Obj *obj = _queue[side][i];
			if (!obj || obj->state == (side ? 7 : 3))
				continue;
			if (!(side ? obj->x > 275 && obj->x < 300 : obj->x > 20 && obj->x < 55))
				continue;
			if (obj->exitPreset >= 96 && obj->exitPreset <= 105)
				speech(kWomenSounds, ARRAYSIZE(kWomenSounds));
			else if (obj->exitPreset != 114 && obj->exitPreset != 117)
				speech(kOtherSounds, ARRAYSIZE(kOtherSounds));
			return;
		}
	}
}

void MinigameBbBurger::updateButthead(Obj *obj) {
	switch (obj->state) {
	case 35:
		if (_actionRegion) {
			if (_actionButton == kRightButtonDown && _specialCount)
				setPreset(obj, 40);
			else if (_actionButton == kLeftButtonDown && _bagCount)
				setPreset(obj, 38);
		} else {
			idleSpeech();
		}
		break;
	case 36:
		if (animate(obj))
			setPreset(obj, 37);
		break;
	case 38:
		if (animate(obj)) {
			if (_bagCount > 0) {
				Obj *bag = _bags[--_bagCount];
				if (bag)
					bag->kind = kUnused;
				_bags[_bagCount] = nullptr;
				setPreset(obj, 39);
			} else {
				setPreset(obj, 35);
			}
		}
		break;
	case 39:
		if (animate(obj) && !chooseThrow(obj, false))
			setPreset(obj, 42);
		break;
	case 40:
		if (animate(obj)) {
			if (_specialCount > 0) {
				Obj *plate = _specials[--_specialCount];
				if (plate)
					plate->kind = kUnused;
				_specials[_specialCount] = nullptr;
				setPreset(obj, 41);
			} else {
				setPreset(obj, 35);
			}
		}
		break;
	case 41:
		if (animate(obj) && !chooseThrow(obj, true))
			setPreset(obj, 43);
		break;
	case 42:
		chooseThrow(obj, false);
		break;
	case 43:
		chooseThrow(obj, true);
		break;
	case 44:
	case 45:
	case 48:
	case 49: {
		const int state = obj->state;
		if (animate(obj)) {
			setPreset(obj, 35);
			obj->status = 0;
		} else if (obj->frameIndex >= 3 && !obj->status) {
			Obj *food = getFreeObject();
			if (food) {
				const bool left = state == 45 || state == 49;
				setPreset(food, state < 48 ? (left ? 9 : 8) : (left ? 11 : 10));
				food->x = left ? 122 : 204;
				food->y = 150;
				obj->status = 1;
			}
		}
		break;
	}
	case 46:
	case 47:
	case 50: {
		const int state = obj->state;
		if (animate(obj)) {
			setPreset(obj, 35);
		} else if (obj->frameIndex == 4 && !_throwActive) {
			Obj *food = getFreeObject();
			if (food) {
				setPreset(food, state == 46 ? 12 : state == 47 ? 13 : 14);
				food->x = state == 47 ? 64 : 17;
				food->y = state == 47 ? 16 : 97;
				_throwActive = true;
			}
		}
		break;
	}
	default:
		break;
	}
}

void MinigameBbBurger::removeCustomer(Obj *obj, int side) {
	for (int i = 0; i < kQueueLength; ++i)
		if (_queue[side][i] == obj)
			_queue[side][i] = nullptr;
	if (_impatient[side] == obj)
		_impatient[side] = nullptr;
	_firing[side] = false;
}

void MinigameBbBurger::serve(Obj *obj, int side, int points) {
	obj->y += 2;
	obj->state = side ? 7 : 3;
	setAnimation(obj, kPresets[obj->exitPreset][0]);
	obj->slot = points;
}

void MinigameBbBurger::serveQueue(int side, int points) {
	for (int i = 0; i < kQueueLength; ++i) {
		Obj *customer = _queue[side][i];
		if (!customer || customer->state == (side ? 7 : 3))
			continue;
		serve(customer, side, points);
		// Both original mass-serve paths remove from the left queue.
		removeCustomer(customer, 0);
	}
	_firing[side] = false;
}

bool MinigameBbBurger::intersectsCustomer(const Obj *food, const Obj *customer) const {
	// Presets 8..11 are the four one-frame food projectiles.
	assert(food->state >= 8 && food->state <= 11);
	const BBRect &r = kFoodRects[food->state - 8];
	return food->x + r.x + r.width >= customer->x - 10 &&
		food->x + r.x <= customer->x + 10 &&
		food->y + r.y + r.height >= customer->y - 64 && food->y + r.y <= customer->y;
}

// Only the first occupied slot can intercept a thrown bag.
void MinigameBbBurger::updateProjectile(Obj *obj) {
	const int side = (obj->state == 8 || obj->state == 10) ? 1 : 0;
	const bool special = obj->state >= 10;
	if ((side && obj->x > 352) || (!side && obj->x < -32)) {
		changeScore(special ? -20 : -10);
		playSound(2);
		obj->kind = kUnused;
		_firing[side] = false;
		return;
	}
	for (int i = 0; i < kQueueLength; ++i) {
		Obj *customer = _queue[side][i];
		if (!customer)
			continue;
		if (intersectsCustomer(obj, customer)) {
			if (special)
				serveQueue(side, 20);
			else {
				serve(customer, side, 10);
				removeCustomer(customer, side);
			}
			obj->kind = kUnused;
		}
		break;
	}
	obj->x += side ? 6 : -6;
}

void MinigameBbBurger::updateThrow(Obj *obj) {
	const int state = obj->state;
	if (!animate(obj)) {
		if (state == 13 && obj->frameIndex == 6 && !isSoundPlaying(18))
			playSound(18);
		return;
	}
	obj->kind = kUnused;
	_throwActive = false;
	if (state == 13) {
		_fanPending = false;
		serveQueue(0, 10);
		serveQueue(1, 10);
		speech(kFanSpeech, ARRAYSIZE(kFanSpeech));
	} else if (_car) {
		if (_car->state == 1) {
			changeScore(state == 14 ? 100 : 50);
			playSound(3);
			_car->counter = 0;
			_car->status = 1;
			static const uint kDriveThroughSounds[] = {11};
			speech(kDriveThroughSounds, ARRAYSIZE(kDriveThroughSounds));
		}
	} else {
		changeScore(state == 14 ? -20 : -10);
		playSound(2);
		if (state == 14)
			speech(kMissedSpecialSpeech, ARRAYSIZE(kMissedSpecialSpeech));
	}
}

// States 0..3 are the left queue, 4..7 the right queue.
void MinigameBbBurger::updateCustomer(Obj *obj) {
	const int side = obj->state >= 4 ? 1 : 0;
	const int phase = obj->state & 3;
	if (phase == 0 || phase == 1) {
		animate(obj);
		const int target = side ? kRightPositions[obj->slot] : kLeftPositions[obj->slot];
		if ((side && obj->x <= target) || (!side && obj->x >= target)) {
			obj->x = target;
			obj->state = side ? 6 : 2;
			setAnimation(obj, kPresets[++obj->status][0]);
			obj->counter = 180;
			if (phase == 1) {
				// Move the queue reference only on arriving in the preceding slot.
				if (obj->slot + 1 < kQueueLength && _queue[side][obj->slot + 1] == obj)
					_queue[side][obj->slot + 1] = nullptr;
				_queue[side][obj->slot] = obj;
			}
		} else if (++obj->counter & 1) {
			obj->x += side ? -1 : 1;
		}
	} else if (phase == 2) {
		if (obj->slot > 0) {
			if (!_queue[side][obj->slot - 1]) {
				obj->state = side ? 5 : 1;
				--obj->slot;
				setAnimation(obj, kPresets[--obj->status][0]);
			}
		} else if (obj->counter > 0) {
			if (!_fanPending && !_firing[side])
				--obj->counter;
		} else {
			_impatient[side] = obj;
		}
	} else {
		if ((side && obj->x > 384) || (!side && obj->x < -64)) {
			changeScore(obj->slot);
			playSound(3);
			obj->kind = kUnused;
			removeCustomer(obj, side);
		} else {
			obj->x += side ? 6 : -6;
		}
	}
}

void MinigameBbBurger::updateRat(Obj *obj) {
	switch (obj->state) {
	case 15:
		if (animate(obj))
			setPreset(obj, 20);
		break;
	case 16:
		if (animate(obj)) {
			obj->kind = kUnused;
			_rat = nullptr;
			speech(kMissedRatSpeech, ARRAYSIZE(kMissedRatSpeech));
		}
		break;
	case 17:
		if (animate(obj))
			setPreset(obj, 19);
		break;
	case 18:
		if (animate(obj))
			setPreset(obj, 20);
		break;
	case 19:
		animate(obj);
		if (obj->status) {
			if (obj->x == 208)
				setPreset(obj, 21);
			else if (obj->x > 208)
				setPreset(obj, 18);
			else
				++obj->x;
		} else if (++obj->x >= 265) {
			setPreset(obj, 16);
		}
		break;
	case 20:
		animate(obj);
		if (obj->status) {
			if (obj->x == 208)
				setPreset(obj, 22);
			else if (obj->x < 208)
				setPreset(obj, 17);
			else
				--obj->x;
		} else if (--obj->x <= 200) {
			setPreset(obj, 17);
		}
		break;
	default:
		break;
	}
}

// A fourth fan use or an impatient customer ends the game.
void MinigameBbBurger::updateManager(Obj *obj) {
	switch (obj->state) {
	case 23:
	case 24:
		if (animate(obj)) {
			if (!_ending && ((_fanUsed && !_warnings) || _impatient[0] || _impatient[1])) {
				_ending = true;
				setPreset(obj, 26);
			} else if (!_ending && _fanUsed && _warnings) {
				setPreset(obj, 25);
			} else {
				setPreset(obj, 23 + _vm->getRandom(2));
			}
		}
		break;
	case 25:
		if (animate(obj)) {
			_fanUsed = false;
			_warnings = MAX(0, _warnings - 1);
			setPreset(obj, 23 + _vm->getRandom(2));
		} else if (obj->frameIndex == 5 && !isSoundPlaying(60)) {
			playSound(60);
		}
		break;
	case 26:
		if (animate(obj)) {
			setPreset(obj, 27);
		} else if (obj->frameIndex >= 26 && _objects[kButtheadObject].state != 36 && _objects[kButtheadObject].state != 37) {
			playSound(31);
			setPreset(&_objects[kButtheadObject], 36);
		}
		break;
	case 27:
		_playing = false;
		break;
	default:
		break;
	}
}

void MinigameBbBurger::updateCar(Obj *obj) {
	const int type = obj->kind - kCar1;
	if (obj->state == 0) {
		if (animate(obj)) {
			setAnimation(obj, kPresets[55 + type][0]);
			obj->state = 1;
			obj->counter = 480;
			playSound(27 + type);
		}
	} else if (obj->state == 1) {
		if (obj->counter > 0) {
			--obj->counter;
			if (obj->counter == 240)
				playSound(12 + type);
			else if (obj->counter == 120)
				playSound(17);
		} else {
			setAnimation(obj, kPresets[58 + type][0]);
			obj->state = 2;
			playSound(obj->status ? 41 : 46);
		}
	} else if (obj->state == 2 && animate(obj)) {
		if (!obj->status && !_ending) {
			setPreset(obj, 61 + type * 3);
			obj->x = -64;
			obj->y = 208;
			_ending = true;
			playSound(57);
		} else {
			_car = nullptr;
			obj->kind = kUnused;
		}
	}
}

void MinigameBbBurger::updateAngryDriver(Obj *obj) {
	const int phase = (obj->state - 61) % 3;
	if (phase == 0) {
		animate(obj);
		if (obj->x >= 144) {
			obj->x = 144;
			setPreset(obj, obj->state + 1);
			if (_objects[kButtheadObject].kind == kButthead)
				_objects[kButtheadObject].kind = kUnused;
		} else {
			++obj->x;
		}
	} else if (animate(obj)) {
		if (phase == 1)
			setPreset(obj, obj->state + 1);
		else
			_playing = false;
	}
}

void MinigameBbBurger::updateObjs() {
	for (int i = 0; i < kMaxObjectsCount; ++i) {
		Obj *obj = &_objects[i];
		switch (obj->kind) {
		case kLoopingAnimation:
			animate(obj);
			break;
		case kFood:
			updateFood(obj);
			break;
		case kProjectile:
			updateProjectile(obj);
			break;
		case kFanOrDriveThrow:
			updateThrow(obj);
			break;
		case kRat:
			updateRat(obj);
			break;
		case kManager:
			updateManager(obj);
			break;
		case kCustomer:
			updateCustomer(obj);
			break;
		case kBeavis:
			updateBeavis(obj);
			break;
		case kButthead:
			updateButthead(obj);
			break;
		case kCar1:
		case kCar2:
		case kCar3:
			updateCar(obj);
			break;
		case kAngryDriver:
			updateAngryDriver(obj);
			break;
		default:
			break;
		}
	}
}

void MinigameBbBurger::gameOver() {
	_gameState = kGSGameOver;
	_hiScore = MAX(_hiScore, _score);
}

void MinigameBbBurger::updateStatus(int mouseX, int mouseY, uint mouseButtons) {
	_objects[kCursorObject].x = mouseX;
	_objects[kCursorObject].y = mouseY;
	// Use click edges so a press and release between ticks still registers.
	const bool right = (mouseButtons & kRightButtonClicked) != 0;
	const bool clicked = (mouseButtons & kAnyButtonClicked) != 0;
	if (_gameState == kGSTitleScreen) {
		for (int i = 1; i < 3; ++i)
			animate(&_objects[i]);
		if (clicked)
			initGame();
	} else if (_gameState == kGSPlaying) {
		if (!_playing) {
			gameOver();
		} else {
			if (clicked)
				click(mouseX, mouseY, right ? kRightButtonDown : kLeftButtonDown);
			updateObjs();
			spawn();
		}
	} else if (clicked) {
		_vm->_sound->stopAllSounds();
		initGame();
	}
}

void MinigameBbBurger::drawSprites() {
	DrawList drawList;
	drawList.add(_gameState == kGSTitleScreen ? 541 : 540, 0, 0, 0);
	for (int i = 0; i < kMaxObjectsCount; ++i) {
		const Obj *obj = &_objects[i];
		if (!obj->kind || (_gameState == kGSGameOver && i == kCursorObject))
			continue;
		int priority = obj->y + 16;
		if (obj->kind == kCursor)
			priority = 3000;
		else if (obj->kind == kFood && obj->state == 4)
			priority += 8;
		else if (obj->kind == kProjectile || obj->kind == kFanOrDriveThrow)
			priority = 1000;
		else if (obj->kind == kRat)
			priority = _objects[kBeavisObject].y + 32;
		drawList.add(getAnimation(obj->animIndex)->frameIndices[obj->frameIndex], obj->x, obj->y, priority);
	}
	if (_gameState != kGSTitleScreen) {
		drawList.add(12, 224, 234, 2000);
		drawNumber(drawList, _score % 100000, 258, 234);
		for (int i = 0; i < _warnings; ++i)
			drawList.add(16, 16 + i * 28, 236, 2000);
		if (_gameState == kGSGameOver) {
			drawList.add(29, 106, 95, 2000);
			drawList.add(13, 15, 220, 2000);
			drawNumber(drawList, _hiScore % 100000, 130, 234);
		}
	}
	_vm->_screen->clear();
	_vm->_screen->drawDrawList(drawList, _spriteModule);
	if (_gameState == kGSPlaying) {
		for (int side = 0; side < 2; ++side) {
			Obj *head = _queue[side][0];
			if (!head || (head->state & 3) != 2)
				continue;
			const int x = side ? 304 : 4;
			_vm->_screen->_surface->fillRect(Common::Rect(x, 2, x + 12, 96), _meterColors[0]);
			const int filled = CLIP(90 - head->counter / 2, 0, 90);
			if (filled)
				_vm->_screen->_surface->fillRect(Common::Rect(x + 2, 94 - filled, x + 10, 94), _meterColors[side + 1]);
		}
	}
	_vm->_screen->copyToScreen();
}

bool MinigameBbBurger::run(bool) {
	_gameDone = false;
	_hiScore = loadHiscore(0);
	_numbersAnim = getAnimation(1);
	_spriteModule = new SpriteModule();
	_spriteModule->load("BBGFX.000");
	initPalette();
	loadSounds();
	initTitle();
	playSound(4, true);
	uint32 lastTime = _vm->_system->getMillis();
	uint32 accumulator = 1000;
	while (!_vm->shouldQuit() && !_gameDone) {
		_vm->updateEvents();
		if (_vm->_customAction == kActionEscape) {
			_gameDone = true;
			break;
		}
		const uint32 now = _vm->_system->getMillis();
		accumulator += MIN<uint32>(now - lastTime, 100) * 60;
		lastTime = now;
		bool redraw = false;
		while (accumulator >= 1000) {
			accumulator -= 1000;
			updateStatus(_vm->_mouseX, _vm->_mouseY, _vm->_mouseButtons);
			_vm->_mouseButtons &= ~(kLeftButtonClicked | kRightButtonClicked);
			redraw = true;
		}
		if (redraw)
			drawSprites();
		_vm->_system->delayMillis(10);
	}
	_hiScore = MAX(_hiScore, _score);
	saveHiscore(0, _hiScore);
	_vm->_sound->unloadSounds();
	delete _spriteModule;
	_spriteModule = nullptr;
	return false;
}

void MinigameBbBurger::loadSounds() {
	for (uint i = 0; i < kSoundFilenamesCount; ++i)
		_vm->_sound->loadSound(kSoundFilenames[i]);
}

} // End of namespace Bbvs
