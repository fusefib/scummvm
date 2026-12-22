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

#include "stos/grandad2/game.h"
#include "stos/presenter.h"

#include "common/util.h"

namespace Stos {

namespace Grandad2 {

namespace {

struct VisualPatch {
	enum Blend { kOpaqueCopy, kTransparentZero };
	int sx1, sy1, sx2, sy2;
	int dx, dy;
	Blend blend;
};

struct BackgroundPatch {
	RoomId room;
	byte x, y, code;
	VisualPatch patch;
};

// A single hotspot can draw several patches in table order.
const BackgroundPatch kBackgrounds[] = {
	{kRoomParkEntrance,   3, 6,  8, {  0,  56,  15,  62,  80, 140, VisualPatch::kTransparentZero}}, // gum
	{kRoomPagoda,         0, 3, 63, {  0,  69,  33, 129,   0,  69, VisualPatch::kOpaqueCopy}}, // open door
	{kRoomFountain,       0, 1,  2, {  0,   0,  47,  31,  64,  75, VisualPatch::kTransparentZero}}, // policeman
	{kRoomFishingPond,   17, 4,  5, {  0,   0,  31,  31, 224, 115, VisualPatch::kTransparentZero}}, // litter stick
	{kRoomRoadworks,     11, 7,  5, { 65,   0,  97,  62, 200, 115, VisualPatch::kOpaqueCopy}},
	{kRoomRoadworks,     11, 7,  5, {193,  73, 257, 125, 241, 105, VisualPatch::kOpaqueCopy}},
	{kRoomLadies,         2, 5,  4, {  0,   0,  47,   9,   0,  95, VisualPatch::kTransparentZero}}, // perfume
	{kRoomStaircase,      6, 2, 10, {209,  85, 225,  95, 129,  85, VisualPatch::kOpaqueCopy}},
	{kRoomStaircase,      0, 3, 63, {  0,  71,  49, 124,   0,  71, VisualPatch::kOpaqueCopy}}, // open door
	{kRoomSideShow,       4, 8, 63, { 17,  88,  49, 167,  17,  88, VisualPatch::kOpaqueCopy}}, // private door
	{kRoomCloakroom,     14, 5, 10, {192,  85, 223, 124, 192,  85, VisualPatch::kTransparentZero}}, // open locker
	{kRoomCircus,        10, 0,  0, {144,  74, 175, 105, 144,  74, VisualPatch::kTransparentZero}}, // ringmaster
	{kRoomMenagerie,     14, 8,  0, {224,  87, 239, 166, 224,  87, VisualPatch::kTransparentZero}}, // closed door
	{kRoomBarbecue,      11, 2,  7, {162,  95, 177, 114, 162,  95, VisualPatch::kOpaqueCopy}}, // hot barbecue
	{kRoomGiftShop,      15, 3,  2, {256,  76, 271,  90, 256,  76, VisualPatch::kTransparentZero}}, // shop assistant
	{kRoomForest,         2, 3,  4, { 32,  98,  63, 115,  32,  98, VisualPatch::kTransparentZero}},
	{kRoomTank,           4, 4, 63, { 48,  80, 111, 127,  48,  80, VisualPatch::kTransparentZero}}, // open tank
	{kRoomBoiler,        17, 5,  5, {224,  86, 255, 128, 224,  86, VisualPatch::kTransparentZero}}, // open cabinet
	{kRoomAztec,          9, 2, 60, {144,  83, 175, 116, 144,  83, VisualPatch::kTransparentZero}}, // open door
	{kRoomSpaceship,      7, 4,  6, {112, 106, 143, 118, 112, 106, VisualPatch::kTransparentZero}}, // open case
	{kRoomUnderwater,    14, 4,  5, {192,  66, 223, 129, 192,  66, VisualPatch::kTransparentZero}}, // spanner dropped
	{kRoomUnderwater,    14, 4,  6, {192,  66, 223,  79, 192,  66, VisualPatch::kTransparentZero}}, // spanner taken
	{kRoomPrehistoric,   20, 6, 61, {305,  96, 320, 144, 305,  96, VisualPatch::kOpaqueCopy}}, // open door
	{kRoomControl,       17, 6,  2, {272,  92, 303, 136, 272,  92, VisualPatch::kTransparentZero}}, // operator
	{kRoomArk,           18, 4,  6, {272,  84, 319, 116, 272,  84, VisualPatch::kTransparentZero}}, // open chest
};

struct Foreground {
	RoomId room;
	int depthLimit;
	VisualPatch patch;
};

// SCREEN$ rounds both X coordinates down to multiples of 16 and excludes
// the right and bottom edges. These tables use the resulting inclusive bounds.
const Foreground kFirstLayer[] = {
	{kRoomFlowerBeds,   8, { 32, 127,  63, 159,  32, 127, VisualPatch::kTransparentZero}},
	{kRoomPark,         8, {  0, 100,  31, 168,   0, 100, VisualPatch::kTransparentZero}},
	{kRoomParkEntrance, 5, {256, 104, 319, 133, 256, 104, VisualPatch::kTransparentZero}},
	{kRoomFountain,     4, { 80, 133, 239, 199,  80,  69, VisualPatch::kTransparentZero}},
	{kRoomFunlandGate,  2, {224,  68, 303, 125, 224,  68, VisualPatch::kTransparentZero}},
	{kRoomCloakroom,    8, {256,  99, 303, 166, 256,  99, VisualPatch::kTransparentZero}},
	{kRoomMenagerie,    9, {240,  60, 319, 166, 240,  60, VisualPatch::kTransparentZero}},
	{kRoomGiftShop,     4, {  0,  84,  47, 136,   0,  84, VisualPatch::kTransparentZero}},
	{kRoomForest,       4, {192,  82, 319, 137, 192,  82, VisualPatch::kTransparentZero}},
	{kRoomCaribbean,    4, {  0, 115, 319, 137,   0, 115, VisualPatch::kTransparentZero}},
	{kRoomUnderwater,   4, { 64, 102, 127, 122,  64, 102, VisualPatch::kTransparentZero}},
	{kRoomArk,          7, { 64,  89, 255, 151,  64,  89, VisualPatch::kTransparentZero}}
};

const Foreground kSecondLayer[] = {
	{kRoomFlowerBeds,   1, {192, 59, 239, 110, 192,  59, VisualPatch::kTransparentZero}},
	{kRoomPark,         1, { 48, 72, 143, 115,  48,  72, VisualPatch::kTransparentZero}},
	{kRoomParkEntrance, 9, {  0, 66,  15,  75, 192, 128, VisualPatch::kTransparentZero}},
	{kRoomGiftShop,     6, { 64, 88, 191, 134,  64,  88, VisualPatch::kTransparentZero}}
};

struct FrameRect {
	int left, top, right, bottom;
};

struct ForegroundAnimation {
	RoomId room;
	int startA, startB, startC, repeatB, repeatA;
	FrameRect frames[3];
	int x, y;
};

// The A/B/C/B/A cycle can wrap early. The circus uses a narrower third frame.
const ForegroundAnimation kAnimations[] = {
	{kRoomFlowerBeds, 0, 2, 4, 6, 9,
		{{0, 0, 63, 14}, {64, 0, 127, 14}, {128, 0, 191, 14}}, 256, 36},
	{kRoomPark, 200, 201, 205, 215, 216,
		{{0, 0, 47, 69}, {48, 0, 95, 69}, {96, 0, 143, 69}}, 0, 105},
	{kRoomParkEntrance, 0, 10, 12, 40, 70,
		{{0, 0, 95, 49}, {96, 0, 191, 49}, {192, 0, 287, 49}}, 160, 118},
	{kRoomTicketOffice, 0, 1, 2, 10, 10,
		{{80, 15, 239, 34}, {80, 34, 239, 49}, {80, 54, 239, 69}}, 80, 15},
	{kRoomWoods, 0, 40, 42, 62, 80,
		{{0, 80, 95, 179}, {96, 80, 191, 179}, {192, 80, 287, 179}}, 0, 80},
	{kRoomCircus, 0, 2, 4, 6, 13,
		{{0, 115, 111, 165}, {112, 115, 223, 165}, {224, 115, 319, 165}}, 0, 115},
	{kRoomSpaceship, 0, 1, 2, 10, 10,
		{{112, 0, 207, 4}, {112, 7, 207, 10}, {112, 14, 207, 17}}, 112, 56},
	{kRoomVolcano, 0, 2, 4, 6, 9,
		{{0, 4, 47, 15}, {0, 19, 47, 30}, {0, 35, 47, 44}}, 112, 10}
};

static const ForegroundAnimation *findAnimation(int room) {
	for (uint i = 0; i < ARRAYSIZE(kAnimations); ++i) {
		if (kAnimations[i].room == room)
			return &kAnimations[i];
	}
	return nullptr;
}

static int frameAt(const ForegroundAnimation &animation, int phase) {
	if (phase < animation.startA)
		return -1;
	if (phase >= animation.startC && phase < animation.repeatB)
		return 2;
	if (phase >= animation.startB && phase < animation.repeatA)
		return 1;
	return 0;
}

} // namespace

void Grandad2Game::copyMaskPatch(int sx1, int sy1, int sx2, int sy2, int dx, int dy, bool transparentZero) {
	// Bounds are inclusive. The prehistoric door extends one pixel past the mask.
	const Graphics::Surface &mask = _roomMask.surface();
	Common::Rect src(sx1, sy1, sx2 + 1, sy2 + 1);
	src.clip(mask.w, mask.h);
	if (transparentZero)
		_screen.transBlitFrom(mask, src, Common::Point(dx, dy));
	else
		_screen.blitFrom(mask, src, Common::Point(dx, dy));
}

void Grandad2Game::applyRoomVisualState() {
	for (uint i = 0; i < ARRAYSIZE(kBackgrounds); ++i) {
		const BackgroundPatch &entry = kBackgrounds[i];
		if (entry.room != _state.currentRoom || _state.roomHotspotGrid[entry.room][entry.x][entry.y] != entry.code)
			continue;

		const VisualPatch &p = entry.patch;
		copyMaskPatch(p.sx1, p.sy1, p.sx2, p.sy2, p.dx, p.dy, p.blend == VisualPatch::kTransparentZero);
	}
}

bool Grandad2Game::foregroundChanged(int previousPhase) const {
	const ForegroundAnimation *animation = findAnimation(_state.currentRoom);
	return animation && frameAt(*animation, previousPhase) != frameAt(*animation, _animation.phase);
}

void Grandad2Game::drawForegroundLayer(bool second) {
	const Foreground *layers = second ? kSecondLayer : kFirstLayer;
	const uint count = second ? ARRAYSIZE(kSecondLayer) : ARRAYSIZE(kFirstLayer);
	for (uint i = 0; i < count; ++i) {
		const Foreground &layer = layers[i];
		if (layer.room == _state.currentRoom && _spriteDepth < layer.depthLimit) {
			const VisualPatch &p = layer.patch;
			copyMaskPatch(p.sx1, p.sy1, p.sx2, p.sy2, p.dx, p.dy, true);
			return;
		}
	}
}

void Grandad2Game::drawForeground() {
	drawForegroundLayer(false);
	const int room = _state.currentRoom;
	const ForegroundAnimation *animation = findAnimation(room);
	const int frame = animation ? frameAt(*animation, _animation.phase) : -1;
	if (frame >= 0) {
		const FrameRect &rect = animation->frames[frame];
		copyMaskPatch(rect.left, rect.top, rect.right, rect.bottom, animation->x, animation->y, true);
	}

	// Taking the man's mug clears the second layer.
	if (room == kRoomParkEntrance && _state.roomHotspotGrid[room][9][7] != 2)
		return;
	drawForegroundLayer(true);
}

void Grandad2Game::drawRoomScene() {
	_presenter->setPalette(_room.paletteWords());
	_screen.blitFrom(_room.surface());
	applyRoomVisualState();
	_sprites.blit(_screen, _spriteFrame, _spriteX, _spriteY);
	drawForeground();
}

void Grandad2Game::captureSceneBackdrop() {
	drawRoomScene();
	_ui.cellText(_text.score(_state.score), 0, 22, 14, 16);
	_back.blitFrom(_screen);
}

void Grandad2Game::renderGameScene() {
	if (_fatalMode) {
		// Leave the last frame intact. Its masks belong to the previous room.
		drawMessageBox();
		return;
	}
	_refreshAfterMessage = !_message.empty() || (_showActiveTarget && _awaitConfirmRelease);
	if (hasBlockingMessage() || _endingMode) {
		_screen.blitFrom(_back);
		if (_endingMode)
			drawEnding();
		else
			drawAuthoredMessage();
		return;
	}
	drawRoomScene();
	drawStatusAndMenus();
}

void Grandad2Game::render() {
	// A settings-only redraw must not delay the next movement poll.
	if (_titleMode || (!_sceneDirty && !_annotationDirty))
		return;
	renderGameScene();
	_presenter->submit(_screen.rawSurface());
	_sceneDirty = _annotationDirty = false;
}

} // namespace Grandad2

} // namespace Stos
