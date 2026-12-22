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

#include "stos/grandad1/game.h"

#include "stos/grandad1/maze_data.h"
#include "stos/presenter.h"

#include "common/util.h"

namespace Stos {

namespace Grandad1 {

void Grandad1Game::beginRoomFrame() {
	_presenter->setPalette(_room.paletteWords());
	_screen.blitFrom(_room.surface());
}

void Grandad1Game::drawMaskPatch(int sx1, int sy1, int sx2, int sy2, int dx, int dy) {
	// SCREEN$ aligns horizontal limits and placement to 16 pixels.
	if (_roomMask.valid())
		_screen.transBlitFrom(_roomMask.surface(), Common::Rect(sx1 & ~15, sy1, sx2 & ~15, sy2),
		                      Common::Point(dx & ~15, dy));
}

void Grandad1Game::drawMazeExits() {
	if (!isMazeCell(_state.mazeX, _state.mazeY))
		return;

	const byte variant = _state.darkMazeCells[_state.mazeX][_state.mazeY];
	if (mazeVariantOpens(variant, kMazeOpenUp))
		drawMaskPatch(64, 34, 128, 124, 128, 34);
	if (mazeVariantOpens(variant, kMazeOpenRight))
		drawMaskPatch(128, 13, 176, 151, 192, 13);
	if (mazeVariantOpens(variant, kMazeOpenLeft))
		drawMaskPatch(16, 13, 64, 151, 80, 13);
}

struct RoomPatch {
	RoomId room;
	byte x, y, code;
	int16 left, top, right, bottom;
};

static const RoomPatch kRoomPatches[] = {
	{kRoomEntranceHall, 18, 1, 60, 188, 56, 217, 107},
	{kRoomEntranceHall, 0, 6, 63, 24, 38, 54, 149},
	{kRoomMainHall, 10, 1, 60, 150, 56, 180, 107},
	{kRoomMainHall, 0, 6, 63, 20, 50, 60, 150},
	{kRoomKitchen, 20, 2, 61, 231, 55, 242, 92},
	{kRoomBackGarden, 4, 0, 60, 124, 59, 170, 104},
	{kRoomShed, 15, 4, 1, 169, 47, 220, 108},
	{kRoomCellar, 20, 4, 61, 245, 31, 292, 140},
	{kRoomCellar, 3, 2, 9, 53, 24, 188, 132},
	{kRoomGalleryMiddle, 1, 2, 60, 80, 52, 128, 116},
	{kRoomGalleryEast, 1, 2, 60, 80, 52, 128, 116},
	{kRoomPlantHall, 20, 7, 61, 272, 35, 320, 160},
	{kRoomPanelledHall, 20, 2, 61, 224, 44, 256, 125},
	{kRoomPanelledHall, 0, 2, 63, 48, 42, 80, 134},
	{kRoomBedroom, 20, 2, 61, 224, 42, 256, 131},
	{kRoomShower, 17, 2, 1, 192, 110, 224, 126},
	{kRoomShower, 20, 6, 1, 256, 95, 320, 157},
	{kRoomSpareBedroom, 0, 4, 2, 40, 15, 144, 141},
	{kRoomSpareBedroom, 20, 2, 60, 195, 55, 240, 118},
	{kRoomSecretRoom, 6, 3, 4, 48, 61, 128, 136}
};

void Grandad1Game::applyRoomVisualState() {
	for (uint i = 0; i < ARRAYSIZE(kRoomPatches); ++i) {
		const RoomPatch &p = kRoomPatches[i];
		if (p.room == _state.currentRoom && _state.roomHotspotGrid[p.room][p.x][p.y] == p.code)
			drawMaskPatch(p.left, p.top, p.right, p.bottom, p.left, p.top);
	}

	switch (_state.currentRoom) {
	case kRoomFrontGarden:
		if (_state.roomHotspotGrid[kRoomFrontGarden][20][4] == 4)
			drawMaskPatch(240, 0, 300, 50, 240, 67);
		break;
	case kRoomLiftHall:
		if (_state.roomHotspotGrid[kRoomFuseCupboard][7][4] == 1)
			drawMaskPatch(160, 20, 250, 120, 160, 20);
		break;
	case kRoomKitchen:
		if (_state.roomHotspotGrid[kRoomKitchen][5][2] == 60)
			drawMaskPatch(0, 0, 50, 60, 126, 58);
		break;
	case kRoomBackGarden:
		if (_state.retainLucyPicture || _state.roomHotspotGrid[kRoomBackGarden][20][5] == 20 ||
		    _state.roomHotspotGrid[kRoomBackGarden][20][5] == 30)
			drawMaskPatch(258, 77, 328, 139, 258, 77);
		break;
	case kRoomMaze:
		drawMazeExits();
		break;
	case kRoomGalleryWest:
		drawMaskPatch(0, 0, 48, 156, 0, 0);
		drawMaskPatch(80, 52, 128, 116, 80, 52);
		break;
	case kRoomPlantHall:
		// The doors of the panelled hall are visible from here.
		if (_state.roomHotspotGrid[kRoomPanelledHall][20][2] == kExitRight) {
			const int left = _state.secretPassageOpen() ? 96 : 176;
			drawMaskPatch(left, 58, 208, 99, left, 58);
		}
		break;
	case kRoomBedroomCupboard:
		if (_state.roomHotspotGrid[kRoomBedroomCupboard][16][4] == 5 ||
		    _state.roomHotspotGrid[kRoomBedroomCupboard][16][4] == 7)
			drawMaskPatch(224, 42, 320, 131, 224, 42);
		break;
	default:
		break;
	}
}

void Grandad1Game::drawRoomForeground() {
	// On the cutoff row the chair is already in front. Depth 9 always draws.
	const int depth = _state.cursorGridY;
	switch (_state.currentRoom) {
	case kRoomFrontGarden:
		if (depth < 6)
			drawMaskPatch(60, 0, 120, 60, 60, 90);
		drawMaskPatch(0, 70, 320, 199, 0, 35);
		break;
	case kRoomEntranceHall:
		if (depth < 6)
			drawMaskPatch(264, 80, 290, 187, 264, 80);
		drawMaskPatch(100, 0, 180, 199, 100, 0);
		break;
	case kRoomFuseCupboard:
		if (depth < 6)
			drawMaskPatch(14, 98, 96, 162, 14, 98);
		break;
	case kRoomKitchen:
		if (depth < 4)
			drawMaskPatch(217, 91, 257, 157, 217, 91);
		drawMaskPatch(134, 33, 214, 165, 134, 33);
		break;
	case kRoomLounge:
		if (depth < 4)
			drawMaskPatch(100, 100, 300, 150, 100, 100);
		break;
	case kRoomConservatory:
		drawMaskPatch(70, 10, 150, 170, 70, 10);
		break;
	case kRoomMaze:
		if (findBarrel(_state.mazeX, _state.mazeY)) {
			drawMaskPatch(64, 162, 105, 194, 209, 130);
		} else if (isMazeCell(_state.mazeX, _state.mazeY) &&
		           mazeVariantOpens(_state.darkMazeCells[_state.mazeX][_state.mazeY], kMazeOpenDown)) {
			drawMaskPatch(224, 0, 320, 164, 112, 0);
		}
		break;
	case kRoomLanding:
		drawMaskPatch(70, 10, 150, 170, 40, 10);
		break;
	case kRoomGalleryWest:
		drawMaskPatch(210, 0, 320, 56, 200, 35);
		break;
	case kRoomGalleryMiddle:
		drawMaskPatch(210, 58, 320, 112, 200, 35);
		break;
	case kRoomGalleryEast:
		drawMaskPatch(210, 114, 320, 168, 200, 35);
		break;
	case kRoomBedroom:
		if (depth < 6)
			drawMaskPatch(176, 0, 320, 41, 64, 102);
		drawMaskPatch(82, 32, 160, 164, 82, 32);
		break;
	case kRoomShower:
		drawMaskPatch(0, 30, 80, 164, 0, 30);
		break;
	case kRoomSpareBedroom:
		if (_state.roomHotspotGrid[kRoomSpareBedroom][0][4] == 2 && depth < 4)
			drawMaskPatch(80, 40, 144, 135, 80, 40);
		break;
	case kRoomToilet:
		if (depth < 7)
			drawMaskPatch(0, 110, 80, 164, 0, 110);
		if (_state.roomHotspotGrid[kRoomToilet][20][8] == 0)
			drawMaskPatch(240, 104, 320, 164, 240, 104);
		break;
	case kRoomSwitchCupboard:
		drawMaskPatch(64, 32, 144, 163, 192, 32);
		break;
	default:
		break;
	}
}

void Grandad1Game::renderGameScene() {
	if (!_room.valid()) {
		_screen.clear();
		drawGameMessage();
		return;
	}
	beginRoomFrame();
	if (_fatalMode && _choiceKind == kChoiceLucyButter) {
		drawLucyEnding();
		return;
	}
	if (_liftArrival) {
		drawLiftArrival();
		return;
	}
	applyRoomVisualState();
	_sprites.blit(_screen, static_cast<uint>(_state.wheelchairFrame),
		spriteScreenX(_state.cursorGridX, _state.cursorGridY),
		spriteScreenY(_state.cursorGridY));
	drawRoomForeground();
	const uint16 darkPalette[16] = {
		0, 0x111, 0x111, 0x111, 0, 0x111, 0, 0,
		0, 0, 0, 0, 0, 0, 0x111, 0x222
	};
	const uint16 *colors = _room.paletteWords();
	if (_state.currentRoom == kRoomMaze && !_state.darkRoomLightOn) {
		colors = darkPalette;
		_presenter->setPalette(colors);
	}
	drawStatusAndMenus();
	if (_introTick == 2 || _endingMode)
		drawNarrative();
	else if (_shockStep < 0 || _shockStep >= kShockSteps)
		drawGameUi();
	if (_shockStep >= 0) {
		uint16 palette[16];
		memcpy(palette, colors, sizeof(palette));
		palette[7] = _shockStep < kShockSteps && !(_shockStep & 1) ? 0x777 : 0;
		_presenter->setPalette(palette);
		_shockPresented = true;
	}
	if (_introTick < 0)
		_introTick = 0;
}

} // namespace Grandad1

} // namespace Stos
