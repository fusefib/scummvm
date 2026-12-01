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

#include "bbvs/minigames/bbnacho.h"

#include "common/util.h"
#include "graphics/palette.h"

namespace Bbvs {

// Found only in "MTV's Beavis and Butt-Head: Little Thingies" (1996)

static const char * const kSoundFilenames[] = {
	"disclaim.aif", "tenis20.aif", "beavism8.aif", "bing.aif", "waitouch.aif",
	"eat.aif", "ballhit1.aif", "ballhit2.aif", "ballhit3.aif", "boing.aif",
	"thunk.aif", "metalhit.aif", "rubble1.aif", "rubble2.aif", "rubble3.aif",
	"aawbutt.aif", "aww.aif", "breakstu.aif", "breakum.aif", "bunholno.aif",
	"butthelp.aif", "cornbun1.aif", "cornbung.aif", "cornhol1.aif", "downbeav.aif",
	"eatsome.aif", "failure.aif", "feedme.aif", "garbage.aif", "goforit.aif",
	"gotit.aif", "iamcornh.aif", "laugh.aif", "nachos.aif", "nachos1.aif",
	"nachos2.aif", "nachos3.aif", "nobunhol.aif", "oow.aif", "oow1.aif",
	"oow2.aif", "pissoff.aif", "shutdown.aif", "smooth.aif", "superbad.aif",
	"thatcool.aif", "tpbung.aif", "whatcrap.aif", "whoo.aif", "wussbeav.aif"
};

static const uint kSoundFilenamesCount = ARRAYSIZE(kSoundFilenames);

static const MinigameBbNacho::ObjInit kObjInits[] = {
	{-1, 0, 0},
	{72, 4, 1},
	{75, 4, 2},
	{73, 4, 3},
	{74, 4, 4},
	{79, 5, 5},
	{80, 5, 6},
	{81, 5, 7},
	{82, 5, 8},
	{97, 5, 9},
	{98, 5, 10},
	{83, 5, 11},
	{84, 5, 12},
	{85, 5, 13},
	{86, 5, 14},
	{87, 5, 15},
	{88, 5, 16},
	{89, 5, 17},
	{90, 5, 18},
	{91, 5, 19},
	{92, 5, 20},
	{93, 5, 21},
	{94, 5, 22},
	{95, 5, 23},
	{96, 5, 24},
	{99, 5, 25},
	{100, 5, 26},
	{101, 5, 27},
	{102, 5, 28},
	{103, 5, 29},
	{104, 5, 30},
	{105, 5, 31},
	{106, 5, 32},
	{107, 5, 33},
	{108, 5, 34},
	{78, 6, 35},
	{76, 6, 36},
	{77, 6, 37}
};

static const MinigameBbNacho::ObjInit kItemInits[] = {
	{37, 2, 16484},
	{38, 2, 16484},
	{39, 2, 16484},
	{5, 2, 16434},
	{6, 2, 16459},
	{7, 2, 32918},
	{8, 2, 32968},
	{9, 2, 32918},
	{10, 2, 32968},
	{11, 2, 4146},
	{12, 2, 4146},
	{13, 2, 4146},
	{14, 2, 4146},
	{15, 2, 4121},
	{16, 2, 4121},
	{17, 2, 4171},
	{18, 2, 4146},
	{19, 2, 4171},
	{20, 2, 4146},
	{25, 2, 4146},
	{21, 2, 8242},
	{22, 2, 8242},
	{23, 2, 8242},
	{24, 2, 8292},
	{40, 2, 2048}
};

static const MinigameBbNacho::ObjInit kDebrisInits[] = {
	{26, 3, 150},
	{29, 3, 100},
	{27, 3, 100},
	{28, 3, 100},
	{30, 3, 50},
	{31, 3, 100},
	{32, 3, 100},
	{33, 3, 100},
	{34, 3, 100},
	{35, 3, 150},
	{36, 3, 150},
	{41, 3, 25},
	{42, 3, 25},
	{43, 3, 25},
	{44, 3, 25},
	{45, 3, 25},
	{46, 3, 25},
	{47, 3, 25},
	{48, 3, 25},
	{49, 3, 25},
	{50, 3, 25},
	{51, 3, 25},
	{52, 3, 25},
	{53, 3, 25},
	{54, 3, 25},
	{55, 3, 100},
	{56, 3, 100},
	{57, 3, 100},
	{58, 3, 75},
	{59, 3, 75},
	{60, 3, 75},
	{61, 3, 75},
	{62, 3, 75},
	{63, 3, 75}
};

static const MinigameBbNacho::Pillar kPillars[] = {
	{64, 86, 66},
	{65, 154, 66},
	{66, 218, 66},
	{67, 16, 0},
	{68, 85, 0},
	{69, 154, 0},
	{70, 223, 0},
	{71, 286, 0}
};

static const int kSine[] = {
	0, 3, 6, 9, 12, 15, 18, 21,
	25, 28, 31, 34, 37, 40, 43, 46,
	49, 53, 56, 59, 62, 65, 68, 71,
	74, 77, 80, 83, 86, 89, 92, 95,
	97, 100, 103, 106, 109, 112, 115, 117,
	120, 123, 126, 128, 131, 134, 136, 139,
	142, 144, 147, 149, 152, 155, 157, 159,
	162, 164, 167, 169, 171, 174, 176, 178,
	181, 183, 185, 187, 189, 191, 193, 195,
	197, 199, 201, 203, 205, 207, 209, 211,
	212, 214, 216, 217, 219, 221, 222, 224,
	225, 227, 228, 230, 231, 232, 234, 235,
	236, 237, 238, 239, 241, 242, 243, 244,
	244, 245, 246, 247, 248, 249, 249, 250,
	251, 251, 252, 252, 253, 253, 254, 254,
	254, 255, 255, 255, 255, 255, 255, 255,
	256
};

static const int kColumns[] = {
	66, 136, 206, 274, 26, 100, 170, 239,
	312
};

static const int kDebrisX[] = {
	244, 248, 252, 256, 260, 264, 268, 272,
	276, 280, 284, 288, 292, 296, 300, 304
};

static const int kDebrisY[] = {
	-64, -96, -128, -160, -192, -224, -256, -288
};

static const int kDebrisVY[] = {
	65536, 98304, 131072, 163840
};

static const int kDebrisVX[] = {
	0, -8192, -16384, -32768
};

static const int kFallingVX[] = {
	8192, 4096, 2048, 0, 0, -2048, -4096, -8192
};

static const int kFallingVY[] = {
	-98304, -65536, -32768, 0
};

static const uint kHurtSounds[] = {
	16, 17, 39, 40, 41
};

static const uint kButtheadSounds[] = {
	32, 47, 49, 25, 30, 36, 26, 42,
	29, 48, 50
};

static const uint kBeavisSounds[] = {
	6, 34, 35, 37, 31, 28, 32, 47,
	20, 22, 23, 24, 44, 45, 46
};

static const uint kNachoSounds[] = {
	34, 35, 37, 31
};

static const uint kCornholioSounds[] = {
	20, 22, 23, 24, 6
};

static const uint kRubbleSounds[] = {
	13, 14, 15
};

static const uint kDodgeSounds[] = {
	44, 45, 46
};

static const uint kJunkSounds[] = {
	29, 48
};

MinigameBbNacho::MinigameBbNacho(BbvsEngine *vm) : Minigame(vm),
	_score(0), _hiScore(0), _health(kMeterMax), _sugar(0), _walkSpeed(4),
	_previousX(160), _missedFood(0), _ballAngle(0), _ballTick(0),
	_lastWorkerColumn(4), _paperDelay(0), _cornholio(false),
	_paperPending(false), _paperRequested(false), _duck(false),
	_startVoice(false), _endVoice(false), _lastBeavisSound(0),
	_lastButtheadSound(0), _endTicks(0), _white(0), _red(0),
	_green(0), _black(0) {
	memset(_objects, 0, sizeof(_objects));
	memset(&_collisionPlayer, 0, sizeof(_collisionPlayer));
}

// Adjacent glyphs overlap, so digit insertion order affects the pixels.
void MinigameBbNacho::drawNumberAt(DrawList &drawList, int value, int x, int y) {
	value %= 100000;
	int digits[5];
	int count = 0;
	do {
		digits[count++] = value % 10;
		value /= 10;
	} while (value && count < 5);
	while (count) {
		drawList.add(digits[--count] + 1, x, y, 2000);
		x += 10;
	}
}

void MinigameBbNacho::drawObject(DrawList &drawList, const Obj *obj, int priority) {
	if (obj->kind)
		drawList.add(getAnimation(obj->animIndex)->frameIndices[obj->frameIndex], obj->x, obj->y, priority);
}

void MinigameBbNacho::drawSprites() {
	if (_gameState == kGSPlaying) {
		// The original updates the ball position when drawing the cable.
		_objects[1].x = 160 + sine(_ballAngle, 310);
		_objects[1].y = -120 + sine(_ballAngle - 0x4000, 310);
	}
	DrawList drawList;
	_vm->_screen->clear();
	if (_gameState == kGSTitleScreen) {
		drawList.add(246, 0, 0, 0);
		drawObject(drawList, &_objects[0], 2000);
		drawObject(drawList, &_objects[1], 256);
		drawObject(drawList, &_objects[2], 256);
		_vm->_screen->drawDrawList(drawList, _spriteModule);
		_vm->_screen->copyToScreen();
		return;
	}
	drawList.add(245, 0, 0, 0);
	if (_gameState == kGSPlaying) {
		const Obj *butthead = &_objects[2];
		drawObject(drawList, butthead, 8);
		int pillar = 0;
		while (pillar < 3 && kColumns[pillar + 1] <= butthead->x)
			++pillar;
		if (pillar == 3)
			pillar = 0;
		const Pillar *buttheadPillar = &kPillars[pillar];
		drawList.add(getAnimation(buttheadPillar->animIndex)->frameIndices[0], buttheadPillar->x, buttheadPillar->y, 16);
		const Obj *worker = &_objects[3];
		drawObject(drawList, worker, 8);
		pillar = 0;
		while (pillar < 4 && kColumns[pillar] <= worker->x)
			++pillar;
		const Pillar *workerPillar = &kPillars[pillar + 3];
		drawList.add(getAnimation(workerPillar->animIndex)->frameIndices[0], workerPillar->x, workerPillar->y, 16);
	}
	_vm->_screen->drawDrawList(drawList, _spriteModule);
	drawList.clear();
	Graphics::Surface *surface = _vm->_screen->_surface;
	if (_gameState == kGSPlaying) {
		// The original draws the pendulum cable with a black two-pixel GDI pen.
		surface->drawLine(160, -120, _objects[1].x, _objects[1].y, _black);
		surface->drawLine(161, -120, _objects[1].x + 1, _objects[1].y, _black);
		for (int i = 0; i < kMaxObjectsCount; ++i) {
			const Obj *obj = &_objects[i];
			if (obj->kind == kObjButthead || obj->kind == kObjWorker)
				continue;
			drawObject(drawList, obj, obj->kind == kObjBall ? 0 : obj->kind == kObjPopup ? 1000 : obj->y + 16);
		}
	}
	drawNumberAt(drawList, _score, 6, 212);
	drawList.add(13, 14, 192, 3000);
	if (_gameState == kGSGameOver) {
		drawList.add(28, 106, 95, 2000);
		drawList.add(12, 95, 225, 2000);
		drawNumberAt(drawList, _hiScore, 210, 239);
	}
	_vm->_screen->drawDrawList(drawList, _spriteModule);
	if (_gameState == kGSPlaying) {
		surface->fillRect(Common::Rect(2, 25, 13, 95), _white);
		surface->frameRect(Common::Rect(2, 25, 13, 95), _black);
		surface->fillRect(Common::Rect(16, 25, 27, 95), _white);
		surface->frameRect(Common::Rect(16, 25, 27, 95), _black);
		if (_health / 8)
			surface->fillRect(Common::Rect(4, 91 - _health / 8, 11, 93), _red);
		if (_sugar / 8)
			surface->fillRect(Common::Rect(18, 91 - _sugar / 8, 25, 93), _green);
	}
	_vm->_screen->copyToScreen();
}

void MinigameBbNacho::initPalette() {
	Palette palette = _spriteModule->getPalette();
	_vm->_screen->setPalette(palette);
	Graphics::Palette colors(palette.data, palette.count);
	_white = palette.start + colors.findBestColor(255, 255, 255, Graphics::kColorDistanceEuclidean);
	_black = palette.start + colors.findBestColor(0, 0, 0, Graphics::kColorDistanceEuclidean);
	_red = palette.start + colors.findBestColor(255, 0, 0, Graphics::kColorDistanceEuclidean);
	_green = palette.start + colors.findBestColor(0, 255, 0, Graphics::kColorDistanceEuclidean);
}

void MinigameBbNacho::initTitle() {
	memset(_objects, 0, sizeof(_objects));
	_gameState = kGSTitleScreen;
	// Title object kinds are independent of the active-game dispatcher.
	setAnimation(&_objects[0], 0, 1);
	_objects[0].x = 160;
	_objects[0].y = 100;
	setAnimation(&_objects[1], 1, 2);
	_objects[1].x = 40;
	_objects[1].y = 240;
	setAnimation(&_objects[2], 2, 2);
	_objects[2].x = 280;
	_objects[2].y = 240;
}

void MinigameBbNacho::startGame() {
	memset(_objects, 0, sizeof(_objects));
	_gameState = kGSPlaying;
	_score = 0;
	_health = kMeterMax;
	_sugar = 0;
	_walkSpeed = 4;
	_previousX = 160;
	_missedFood = 0;
	_ballAngle = 0;
	_ballTick = 0;
	_lastWorkerColumn = 4;
	_paperDelay = 0;
	_cornholio = _paperPending = _paperRequested = false;
	_startVoice = _endVoice = false;
	_duck = false;
	_lastBeavisSound = _lastButtheadSound = 0;
	_endTicks = 0;
	setState(&_objects[0], 5, 160, 240);
	_collisionPlayer = _objects[0];
	setAnimation(&_objects[1], 4, kObjBall);
	_objects[1].x = _objects[1].y = -300;
	_objects[1].timer = 600;
	setState(&_objects[2], 1, kColumns[0], 114);
	setState(&_objects[3], 35, kColumns[8], 28);
	_objects[3].subtype = 4;
	stopSound(2);
}

void MinigameBbNacho::setAnimation(Obj *obj, int animIndex, int kind) {
	obj->animIndex = animIndex;
	obj->kind = kind;
	obj->frameIndex = 0;
	obj->ticks = getAnimation(animIndex)->frameTicks[0];
	obj->status = 0;
}

// Actor state changes preserve subtype and the auxiliary timer.
void MinigameBbNacho::setState(Obj *obj, int state, int x, int y) {
	assert(state > 0 && state < (int)ARRAYSIZE(kObjInits));
	const ObjInit *objInit = &kObjInits[state];
	setAnimation(obj, objInit->animIndex, objInit->kind);
	obj->status = objInit->status;
	obj->x = x;
	obj->y = y;
}

bool MinigameBbNacho::animate(Obj *obj) {
	if (--obj->ticks != 0)
		return false;
	const ObjAnimation *anim = getAnimation(obj->animIndex);
	bool done = ++obj->frameIndex == anim->frameCount;
	if (done)
		obj->frameIndex = 0;
	obj->ticks = anim->frameTicks[obj->frameIndex];
	return done;
}

MinigameBbNacho::Obj *MinigameBbNacho::getFreeObject() {
	for (int i = kPersistentObjectsCount; i < kMaxObjectsCount; ++i) {
		if (_objects[i].kind == kObjUnused) {
			memset(&_objects[i], 0, sizeof(_objects[i]));
			return &_objects[i];
		}
	}
	return nullptr;
}

bool MinigameBbNacho::isHit(const Obj *obj1, bool hitRect1, const Obj *obj2, bool hitRect2) {
	const BBRect &frameRect1 = (hitRect1 ? getHitFrameRects(obj1->animIndex) : getAnimation(obj1->animIndex)->frameRects)[obj1->frameIndex];
	const BBRect &frameRect2 = (hitRect2 ? getHitFrameRects(obj2->animIndex) : getAnimation(obj2->animIndex)->frameRects)[obj2->frameIndex];
	// Empty rectangles represent frames without a collision box.
	if (!frameRect1.width || !frameRect1.height || !frameRect2.width || !frameRect2.height)
		return false;
	return obj1->x + frameRect1.x <= obj2->x + frameRect2.x + frameRect2.width &&
		obj1->x + frameRect1.x + frameRect1.width >= obj2->x + frameRect2.x &&
		obj1->y + frameRect1.y <= obj2->y + frameRect2.y + frameRect2.height &&
		obj1->y + frameRect1.y + frameRect1.height >= obj2->y + frameRect2.y;
}

void MinigameBbNacho::updateStatus(int mouseX, int mouseY, uint mouseButtons) {
	if (_gameState == kGSTitleScreen) {
		if (mouseButtons & (kAnyButtonClicked | kAnyButtonDown)) {
			startGame();
			return;
		}
		_objects[0].x = mouseX;
		_objects[0].y = mouseY;
		animate(&_objects[1]);
		animate(&_objects[2]);
		return;
	}
	if (_gameState == kGSGameOver) {
		++_endTicks;
		if (!_endVoice && !isSoundPlaying(27)) {
			playSound(43);
			_endVoice = true;
		}
		// The Win32 version closes its window; keep the result visible in
		// ScummVM and permit another round with a fresh click.
		if (_endTicks > 30 && (mouseButtons & kAnyButtonClicked))
			startGame();
		return;
	}
	_objects[0].x = CLIP(mouseX, 64, 276);
	_duck = (mouseButtons & (kAnyButtonDown | kAnyButtonClicked)) != 0;
	if (!_startVoice) {
		playSound(2);
		_startVoice = true;
	}
	if (_health == 0) {
		_gameState = kGSGameOver;
		_hiScore = MAX(_hiScore, _score);
		memset(_objects, 0, sizeof(_objects));
		return;
	}
	updateObjs();
}

void MinigameBbNacho::updateObjs() {
	for (int i = 0; i < kMaxObjectsCount; ++i) {
		Obj *obj = &_objects[i];
		switch (obj->kind) {
		case kObjBall:
			updateBall(obj);
			break;
		case kObjItem:
			updateItem(obj);
			break;
		case kObjDebris:
			updateDebris(obj);
			break;
		case kObjButthead:
			updateButthead(obj);
			break;
		case kObjPlayer:
			updatePlayer(obj);
			break;
		case kObjWorker:
			updateWorker(obj);
			break;
		case kObjPopup:
			if (animate(obj))
				obj->kind = kObjUnused;
			if (++obj->timer & 1)
				--obj->y;
			break;
		default:
			break;
		}
	}
}

void MinigameBbNacho::updatePlayer(Obj *obj) {
	if (_cornholio) {
		if (obj->timer > 0)
			--obj->timer;
		else if (_sugar > 0) {
			obj->timer = 1;
			--_sugar;
		} else {
			if (obj->status >= 27 && obj->status <= 32)
				setState(obj, obj->status & 1 ? 25 : 26, obj->x, obj->y);
			_cornholio = false;
			playSound(25);
			return;
		}
	} else if (_health < 128 && _sugar != kMeterMax && !beavisSpeaking()) {
		beavisVoice(28);
	}

	switch (obj->status) {
	case 5:
		if (_duck)
			setState(obj, 11, obj->x, obj->y);
		else if (_previousX > obj->x)
			setState(obj, 6, obj->x, obj->y);
		break;
	case 6:
		if (_duck)
			setState(obj, 12, obj->x, obj->y);
		else if (_previousX < obj->x)
			setState(obj, 5, obj->x, obj->y);
		break;
	case 7:
	case 9:
	case 15:
	case 25:
		if (animate(obj))
			finishPlayerAnimation(obj, true, false);
		break;
	case 8:
	case 10:
	case 16:
	case 26:
		if (animate(obj))
			finishPlayerAnimation(obj, false, false);
		break;
	case 11:
		if (animate(obj))
			setState(obj, 13, obj->x, obj->y);
		break;
	case 12:
		if (animate(obj))
			setState(obj, 14, obj->x, obj->y);
		break;
	case 13:
		if (!_duck)
			setState(obj, 15, obj->x, obj->y);
		break;
	case 14:
		if (!_duck)
			setState(obj, 16, obj->x, obj->y);
		break;
	case 17:
	case 19:
	case 21:
	case 23:
		if (animate(obj))
			finishPlayerAnimation(obj, true, true);
		break;
	case 18:
	case 20:
	case 22:
	case 24:
		if (animate(obj))
			finishPlayerAnimation(obj, false, true);
		break;
	case 27:
		if (_previousX > obj->x)
			setState(obj, 28, obj->x, obj->y);
		break;
	case 28:
		if (_previousX < obj->x)
			setState(obj, 27, obj->x, obj->y);
		break;
	case 29:
	case 31:
		if (animate(obj))
			setState(obj, 27, obj->x, obj->y);
		break;
	case 30:
	case 32:
		if (animate(obj))
			setState(obj, 28, obj->x, obj->y);
		break;
	case 33:
	case 34:
		if (animate(obj)) {
			playSound(49);
			obj->timer = 1;
			setState(obj, obj->status == 33 ? 27 : 28, obj->x, obj->y);
		}
		break;
	default:
		break;
	}
	_previousX = obj->x;
	// Preserve this collision pose for all contacts in the current tick.
	_collisionPlayer = *obj;
}

void MinigameBbNacho::updateBall(Obj *obj) {
	Obj *player = &_objects[0];
	const BBRect &ballRect = getAnimation(obj->animIndex)->frameRects[obj->frameIndex];
	if ((obj->status == kBallOutward || obj->status == kBallReturn) && _sugar != kMeterMax &&
		(isHit(obj, true, &_collisionPlayer, false) || isHit(obj, false, &_collisionPlayer, false))) {
		playSound(obj->status == kBallOutward ? 7 : 8);
		playSound(5);
		damage(200);
		const bool left = player->status == 5 || player->status == 7 || player->status == 9;
		const bool right = player->status == 6 || player->status == 8 || player->status == 10;
		if (left || right) {
			int state = obj->status == kBallReturn ? (left ? 21 : 24) : (left ? 23 : 22);
			setState(player, state, player->x, player->y);
		}
	}
	switch (obj->status) {
	case kBallRest:
		if (obj->timer)
			--obj->timer;
		else {
			obj->status = kBallOutward;
			_ballAngle = 0xc000;
			_ballTick = 0;
		}
		break;
	case kBallOutward:
		if ((int16)_ballAngle > 0 && _ballAngle <= 0x4000) {
			playSound(9);
			obj->status = kBallImpact;
			obj->timer = 60;
			spawnRubble();
		} else {
			_ballAngle -= 0x100;
		}
		if (!isSoundPlaying(7) && !isSoundPlaying(8) && player->x + 40 < obj->x + ballRect.x && !beavisSpeaking())
			beavisVoice(kDodgeSounds[_vm->getRandom(3)]);
		break;
	case kBallImpact:
		if (obj->timer)
			--obj->timer;
		else {
			playSound(kRubbleSounds[_vm->getRandom(3)]);
			obj->status = kBallReturn;
			_ballTick = 0;
			_ballAngle = 0x4000;
		}
		break;
	case kBallReturn:
		if (_ballTick == 2) {
			_ballTick = 0;
			if ((int16)_ballAngle < 0 && (int16)_ballAngle >= -16384) {
				obj->status = kBallRest;
				obj->timer = 600;
			} else {
				_ballAngle += 0x100;
			}
		}
		if (!isSoundPlaying(7) && !isSoundPlaying(8) && player->x - 40 > obj->x + ballRect.x + ballRect.width && !beavisSpeaking())
			beavisVoice(kDodgeSounds[_vm->getRandom(3)]);
		break;
	default:
		break;
	}
	++_ballTick;
}

void MinigameBbNacho::updateButthead(Obj *obj) {
	bool wrapped = animate(obj);
	if ((obj->status == 1 || obj->status == 2) && wrapped) {
		int next;
		do {
			next = _vm->getRandom(4);
		} while (next == obj->subtype);
		int state = obj->subtype < next ? 3 : 4;
		obj->subtype = next;
		setState(obj, state, obj->x, obj->y);
	} else if (obj->status == 3 || obj->status == 4) {
		int target = kColumns[obj->subtype];
		if ((obj->status == 3 && obj->x >= target) || (obj->status == 4 && obj->x <= target)) {
			setState(obj, 2, target, obj->y);
			spawnButtheadItem(obj->subtype);
		} else {
			obj->x += obj->status == 3 ? _walkSpeed : -_walkSpeed;
		}
	}
}

void MinigameBbNacho::updateWorker(Obj *obj) {
	bool wrapped = animate(obj);
	if (_cornholio && --_paperDelay == 0)
		_paperPending = true;
	if (obj->status == 35 && wrapped) {
		int next;
		do {
			next = _vm->getRandom(5);
		} while (next == obj->subtype);
		int state = obj->subtype < next ? 36 : 37;
		obj->subtype = next;
		setState(obj, state, obj->x, obj->y);
		_lastWorkerColumn = 4;
	} else if (obj->status == 36) {
		int target = kColumns[4 + obj->subtype];
		if (obj->x >= target) {
			setState(obj, 35, target, obj->y);
		} else {
			obj->x += _walkSpeed / 4;
			for (int col = 3; col > 0; --col) {
				if (kColumns[col] <= obj->x) {
					spawnWorkerItem(col);
					break;
				}
			}
		}
	} else if (obj->status == 37) {
		int target = kColumns[4 + obj->subtype];
		if (obj->x <= target)
			setState(obj, 35, target, obj->y);
		else
			obj->x -= _walkSpeed / 4;
		for (int col = 0; col < 4; ++col) {
			if (kColumns[col] >= obj->x) {
				spawnWorkerItem(col);
				break;
			}
		}
	}
}

// Pickup flags: 0800 refill, 1000 health, 2000 sugar,
// 4000 points, 8000 heavy nacho boxes (harmful outside Cornholio mode).
void MinigameBbNacho::updateItem(Obj *obj) {
	animate(obj);
	obj->fx += obj->vx;
	obj->fy += obj->vy;
	obj->x = obj->fx >> 16;
	obj->y = obj->fy >> 16;
	if (obj->vy < 0x40000)
		obj->vy += 0x2000;
	if (obj->y > 240 && (obj->status & 0x7000) && _missedFood > 2 && !buttheadSpeaking())
		buttheadVoice(42);
	if (obj->y > 340) {
		if (obj->status & 0x7000)
			++_missedFood;
		obj->kind = kObjUnused;
		return;
	}
	Obj *player = &_objects[0];
	const bool standing = player->status == 5 || player->status == 6 || player->status == 27 || player->status == 28;
	int nextState = 0;
	int value = obj->status & 255;
	int flags = obj->status & 0xf800;
	if (isHit(obj, true, &_collisionPlayer, true)) {
		if (obj->status & 0x7000)
			_missedFood = 0;
		int voice = 0;
		if (_cornholio) {
			if (_paperRequested && _sugar > 128) {
				if (!beavisSpeaking())
					voice = kCornholioSounds[_vm->getRandom(5)];
			} else if (!isSoundPlaying(32)) {
				_paperRequested = true;
				voice = 47;
			}
		}
		switch (flags) {
		case 0x0800:
			addHealth(obj, kMeterMax);
			addSugar(obj, kMeterMax);
			break;
		case 0x1000:
			addHealth(obj, value);
			if (!voice && !beavisSpeaking())
				voice = obj->subtype > 8 && obj->subtype < 15 ? kNachoSounds[_vm->getRandom(4)] : 6;
			if (standing)
				nextState = player->status + 4;
			break;
		case 0x2000:
			if (_cornholio)
				addScore(obj, value);
			else
				addSugar(obj, value);
			playSound(6);
			if (standing)
				nextState = player->status + 4;
			break;
		case 0x4000:
			addScore(obj, value);
			playSound(4);
			if (!voice && !beavisSpeaking() && obj->subtype == 3)
				voice = kNachoSounds[_vm->getRandom(4)];
			if (standing)
				nextState = player->status + 2;
			break;
		case 0x8000:
			if (_cornholio) {
				addScore(obj, value);
				playSound(4);
				if (player->status == 27 || player->status == 28)
					nextState = player->status + 2;
			}
			break;
		default:
			break;
		}
		if (voice == 6)
			_lastBeavisSound = 1;
		beavisVoice(voice);
	}
	if ((obj->status & 0x8000) && !_cornholio && _sugar != kMeterMax && isHit(obj, true, &_collisionPlayer, false)) {
		if (!isSoundPlaying(7) && !isSoundPlaying(8)) {
			playSound(10);
			if (!isAnySoundPlaying(kHurtSounds, ARRAYSIZE(kHurtSounds)))
				playSound(kHurtSounds[_vm->getRandom(5)]);
		}
		damage(value / 2);
		obj->status = 0;
		obj->kind = kObjUnused;
		if (player->status == 5 || player->status == 7 || player->status == 9)
			nextState = 17;
		if (player->status == 6 || player->status == 8 || player->status == 10)
			nextState = 18;
	}
	if (nextState) {
		setState(player, nextState, player->x, player->y);
		obj->status = 0;
		if (obj->kind != kObjPopup)
			obj->kind = kObjUnused;
	}
}

void MinigameBbNacho::updateDebris(Obj *obj) {
	animate(obj);
	obj->fx += obj->vx;
	obj->fy += obj->vy;
	obj->x = obj->fx >> 16;
	obj->y = obj->fy >> 16;
	if (obj->y > 0 && obj->vy < 0x40000)
		obj->vy += 0x2000;
	if (obj->y > 420)
		obj->kind = kObjUnused;
	Obj *player = &_objects[0];
	if (_sugar == kMeterMax || !isHit(obj, true, &_collisionPlayer, false))
		return;
	if (!isSoundPlaying(7) && !isSoundPlaying(8)) {
		playSound(obj->subtype < 2 ? 12 : 11);
		if (!isAnySoundPlaying(kHurtSounds, ARRAYSIZE(kHurtSounds)))
			playSound(kHurtSounds[_vm->getRandom(5)]);
	}
	damage(obj->status);
	bool left = player->status == 5 || player->status == 7 || player->status == 9;
	bool right = player->status == 6 || player->status == 8 || player->status == 10;
	if (left || right) {
		int state = (obj->subtype < 4 ? 19 : 17) + (right ? 1 : 0);
		setState(player, state, player->x, player->y);
	}
	obj->kind = kObjUnused;
}

void MinigameBbNacho::spawnButtheadItem(int column) {
	Obj *obj = getFreeObject();
	if (!obj)
		return;
	int item = _vm->getRandom(_cornholio ? 20 : 24);
	const ObjInit *objInit = &kItemInits[item];
	setAnimation(obj, objInit->animIndex, objInit->kind);
	obj->status = objInit->status;
	obj->subtype = item;
	obj->x = kColumns[column];
	obj->y = 114;
	obj->fx = obj->x * 65536;
	obj->fy = obj->y * 65536;
	obj->vy = kFallingVY[_vm->getRandom(4)];
	if (!buttheadSpeaking()) {
		if (item > 2 && item < 15 && !(obj->status & 0x8000))
			buttheadVoice(36);
		else if (item > 19 && item < 24)
			buttheadVoice(26);
	}
}

void MinigameBbNacho::spawnWorkerItem(int column) {
	if (column == _lastWorkerColumn && !_paperPending)
		return;
	_lastWorkerColumn = column;
	if (_vm->getRandom(3) != 0 && !_paperPending)
		return;
	Obj *obj = getFreeObject();
	if (!obj)
		return;
	int item;
	if (_paperPending) {
		item = 24;
		_paperPending = false;
		playSound(30);
	} else {
		item = _vm->getRandom(7);
	}
	const ObjInit *objInit = item != 24 && item >= 3 ? &kDebrisInits[item - 3] : &kItemInits[item];
	setAnimation(obj, objInit->animIndex, objInit->kind);
	obj->status = objInit->status;
	obj->subtype = item != 24 && item >= 3 ? item - 3 : item;
	if (obj->kind == kObjDebris && !buttheadSpeaking())
		buttheadVoice(kJunkSounds[_vm->getRandom(2)]);
	obj->x = kColumns[column];
	obj->y = 28;
	obj->fx = obj->x * 65536;
	obj->fy = obj->y * 65536;
	obj->vx = kFallingVX[_vm->getRandom(8)];
	obj->vy = kFallingVY[_vm->getRandom(4)];
}

void MinigameBbNacho::spawnRubble() {
	int count = _vm->getRandom(4) + 1;
	while (count--) {
		Obj *obj = getFreeObject();
		if (!obj)
			continue;
		int item = _vm->getRandom(30) + 4;
		const ObjInit *objInit = &kDebrisInits[item];
		setAnimation(obj, objInit->animIndex, objInit->kind);
		obj->status = objInit->status;
		obj->subtype = item;
		obj->x = kDebrisX[_vm->getRandom(16)];
		obj->y = kDebrisY[_vm->getRandom(8)];
		obj->fx = obj->x * 65536;
		obj->fy = obj->y * 65536;
		obj->vx = kDebrisVX[_vm->getRandom(4)];
		obj->vy = kDebrisVY[_vm->getRandom(4)];
	}
}

void MinigameBbNacho::popup(Obj *obj, int animIndex) {
	setAnimation(obj, animIndex, kObjPopup);
}

void MinigameBbNacho::addHealth(Obj *obj, int amount) {
	_health = MIN<int>(kMeterMax, _health + amount);
	switch (amount) {
	case 25:
		popup(obj, 109);
		break;
	case 50:
		popup(obj, 110);
		break;
	case 75:
		popup(obj, 111);
		break;
	case kMeterMax:
		popup(obj, 114);
		break;
	default:
		obj->kind = kObjUnused;
		break;
	}
}

// A full refill preserves the combined health/lightning popup.
void MinigameBbNacho::addSugar(Obj *obj, int amount) {
	_sugar = MIN<int>(kMeterMax, _sugar + amount);
	if (amount == 50)
		popup(obj, 112);
	else if (amount == 100)
		popup(obj, 113);
	else if (amount != kMeterMax)
		obj->kind = kObjUnused;
}

void MinigameBbNacho::addScore(Obj *obj, int amount) {
	_score += amount;
	if (_score > 1000)
		_walkSpeed = _score < 2000 ? 6 : 8;
	int animIndex = -1;
	switch (amount) {
	case 50:
		animIndex = 119;
		break;
	case 75:
		animIndex = 120;
		break;
	case 100:
		animIndex = 121;
		break;
	case 150:
		animIndex = 122;
		break;
	case 200:
		animIndex = 123;
		break;
	default:
		break;
	}
	if (animIndex >= 0)
		popup(obj, animIndex);
}

void MinigameBbNacho::damage(int amount) {
	_health = MAX(0, _health - amount);
	if (_health == 0)
		playSound(27);
}

void MinigameBbNacho::activateCornholio(Obj *obj, int state) {
	playSound(32);
	_paperDelay = _vm->getRandom(900) + 120;
	_cornholio = true;
	_paperRequested = false;
	obj->timer = 0x8000;
	setState(obj, state, obj->x, obj->y);
}

void MinigameBbNacho::finishPlayerAnimation(Obj *obj, bool left, bool hurt) {
	if (!_cornholio && _sugar == kMeterMax)
		activateCornholio(obj, left ? 33 : 34);
	else
		setState(obj, left ? 5 : 6, obj->x, obj->y);
	if (hurt && !buttheadSpeaking())
		buttheadVoice(50);
}

// Quarter-wave integer sine; a full turn is 65536.
int MinigameBbNacho::sine(uint16 angle, int length) const {
	int phase = (int16)angle >> 7;
	int value;
	if (phase < 0)
		value = -kSine[phase > -128 ? -phase : phase + 256];
	else
		value = kSine[phase < 128 ? phase : 256 - phase];
	return (value * length + 128) >> 8;
}

void MinigameBbNacho::beavisVoice(int sound) {
	if (sound && sound != _lastBeavisSound) {
		playSound(sound);
		_lastBeavisSound = sound;
	}
}

void MinigameBbNacho::buttheadVoice(int sound) {
	if (sound && sound != _lastButtheadSound) {
		playSound(sound);
		_lastButtheadSound = sound;
	}
}

bool MinigameBbNacho::beavisSpeaking() {
	return isAnySoundPlaying(kBeavisSounds, ARRAYSIZE(kBeavisSounds));
}

bool MinigameBbNacho::buttheadSpeaking() {
	return isAnySoundPlaying(kButtheadSounds, ARRAYSIZE(kButtheadSounds));
}

bool MinigameBbNacho::run(bool) {
	_fromMainGame = false;
	_gameResult = _gameDone = false;
	_hiScore = loadHiscore(0);
	_spriteModule = new SpriteModule();
	_spriteModule->load("BBGFX.000");
	initPalette();
	loadSounds();
	initTitle();
	playSound(3, true);
	uint32 lastTick = _vm->_system->getMillis();
	uint32 tickFraction = 0;
	drawSprites();
	while (!_vm->shouldQuit() && !_gameDone) {
		_vm->updateEvents();
		if (_vm->_customAction == kActionEscape) {
			_gameDone = true;
			break;
		}
		uint32 now = _vm->_system->getMillis();
		// A pause or debugger stop must not cause an unbounded catch-up loop.
		tickFraction += MIN<uint32>(now - lastTick, 250) * 60;
		lastTick = now;
		bool advanced = false;
		while (tickFraction >= 1000) {
			tickFraction -= 1000;
			updateStatus(_vm->_mouseX, _vm->_mouseY, _vm->_mouseButtons);
			_vm->_mouseButtons &= ~kAnyButtonClicked;
			_vm->_customAction = kActionNone;
			advanced = true;
		}
		if (advanced)
			drawSprites();
		_vm->_system->delayMillis(5);
	}
	_hiScore = MAX(_hiScore, _score);
	saveHiscore(0, _hiScore);
	_vm->_sound->unloadSounds();
	delete _spriteModule;
	_spriteModule = nullptr;
	return false;
}

void MinigameBbNacho::loadSounds() {
	for (uint i = 0; i < kSoundFilenamesCount; ++i)
		_vm->_sound->loadSound(kSoundFilenames[i]);
}

} // End of namespace Bbvs
