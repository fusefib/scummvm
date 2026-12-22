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

#include "stos/persee/renderer.h"

#include "common/util.h"

#include "stos/presenter.h"
#include "stos/persee/pacing.h"
#include "stos/persee/resources.h"
#include "stos/persee/state.h"

namespace Stos {

namespace Persee {

Renderer::Renderer(const Resources &resources)
	: _bookTick(-1), _screen(320, 200), _screenDirty(true), _paletteDirty(true),
	  _basePalette(nullptr), _flash(kNoFlash), _flashTick(0), _resources(resources),
	  _picture(nullptr), _appearStep(kSceneDissolve), _appearTick(0), _appearDuration(0) {
	memset(_palette, 0, sizeof(_palette));
	memset(_layers, 0, sizeof(_layers));
	_window.setInk(3);
	_window.setPaper(0);
	_introWindow.setInk(15);
	_introWindow.setPaper(1);
	_window.open(5, 10, kTextColumns, kTextRows, &_resources.mainFont());
	_introWindow.open(6, 2, 10, 22, &_resources.systemFont());
}

void Renderer::startFlash(Flash effect) {
	_flash = effect;
	_flashTick = 0;
}

void Renderer::stopFlash() {
	if (_flash == kNoFlash)
		return;
	_flash = kNoFlash;
	memcpy(_palette, _basePalette, sizeof(_palette));
	_paletteDirty = true;
}

void Renderer::flashColor(uint index, uint16 color) {
	_paletteDirty |= _palette[index] != color;
	_palette[index] = color;
}

void Renderer::applyFlash(uint32 tick) {
	// PRES.BAS 30 and 50 and PERSEE.PRO 60160 count from the next VBL.
	switch (_flash) {
	case kTitleFlash: {
		const uint phase = tick % 20;
		if (phase == 0)
			flashColor(9, 0x465);
		else if (phase < 5)
			flashColor(9, 0x466);
		else if (phase < 15)
			flashColor(9, 0x467);
		else if (phase < 19)
			flashColor(9, 0x477);
		else
			flashColor(9, 0x476);
		break;
	}
	case kBoatFlash:
		flashColor(11, tick % 60 < 40 ? 0x770 : 0x774);
		break;
	case kAthenaFlash:
		flashColor(1, tick % 5 < 2 ? 0x770 : 0x775);
		flashColor(2, tick % 5 < 2 ? 0x772 : 0x777);
		flashColor(3, tick % 16 < 8 ? 0x774 : 0x770);
		flashColor(5, tick % 12 < 4 ? 0x774 : 0x777);
		break;
	case kBlockedFlash:
		flashColor(0, tick % 10 < 5 ? 0x700 : 0);
		break;
	case kNoFlash:
		break;
	}
}

void Renderer::tickVbl() {
	if (_flash != kNoFlash)
		applyFlash(_flashTick++);
	// PERSEE.PRO 59800 reverses direction and changes image every 800 ticks.
	if (_bookTick >= 0) {
		_bookTick = _bookTick % 1600 + 1;
		const int x = ABS(_bookTick - 800) - 100;
		const uint frame = _bookTick <= 800 ? 21 : 25;
		const SpriteImage &sprite = *_resources.mainSprites().image(frame);
		if (x - sprite.hotX >= _screen.w || x - sprite.hotX + sprite.pixels.w <= 0)
			setSprite(3, 0, 0, 0);
		else
			setSprite(3, x, 0, frame);
	}
}

void Renderer::present(StosPresenter &presenter) {
	if (_paletteDirty) {
		presenter.setPalette(_palette);
		_paletteDirty = false;
	}
	if (!_screenDirty)
		return;
	_screenDirty = false;

	uint count = ARRAYSIZE(_layers);
	while (count && !_layers[count - 1].image)
		--count;
	if (!count) {
		presenter.submit(_screen.rawSurface());
		return;
	}

	if (_overlay.w != _screen.w)
		_overlay.create(_screen.w, _screen.h);
	_overlay.copyRectToSurface(_screen.rawSurface(), 0, 0, Common::Rect(_screen.w, _screen.h));
	const StosSpriteBank &bank = width() == 640 ? _resources.mainSprites() : _resources.boatSprites;
	while (count) {
		const Sprite &sprite = _layers[--count];
		if (sprite.image)
			bank.blit(_overlay, sprite.image, sprite.x, sprite.y);
	}
	presenter.submit(_overlay.rawSurface());
}

void Renderer::setSprite(uint layer, int x, int y, uint image) {
	assert(layer < ARRAYSIZE(_layers));
	Sprite &sprite = _layers[layer];
	_screenDirty |= sprite.image != image || sprite.x != x || sprite.y != y;
	sprite.x = x;
	sprite.y = y;
	sprite.image = image;
}

void Renderer::hideSprites() {
	memset(_layers, 0, sizeof(_layers));
	_bookTick = -1;
	_screenDirty = true;
}

void Renderer::resetBook() {
	_window.setInk(3);
	_window.clear();
}

bool Renderer::drawBoat(uint tick, bool departing) {
	// PRES.BAS 50 and 70 move the boat and its reflection together.
	// On arrival the boat reaches x=90 before the last speed change.
	int x;
	if (departing)
		x = 90 + tick / 6;
	else if (tick < 1800)
		x = 400 - tick / 6;
	else
		x = 100 - (tick - 1800) / 8;

	struct Frame { byte image, end; };
	static const Frame arrival[] = {{1, 7}, {2, 17}, {3, 28}, {4, 42}, {5, 55}, {6, 69}, {7, 84}};
	static const Frame departure[] = {{22, 7}, {23, 16}, {16, 26}, {24, 36}, {17, 47}};
	const Frame *frame = departing ? departure : arrival;
	const uint count = departing ? ARRAYSIZE(departure) : ARRAYSIZE(arrival);
	const uint phase = tick ? (tick - 1) % frame[count - 1].end : 0;
	while (phase >= frame->end)
		++frame;

	setSprite(0, x, 40, !departing && x == 90 ? 1 : frame->image);
	setSprite(3, x, 80, 19);
	return x == (departing ? 350 : 90);
}

void Renderer::preparePicture(const StosPackedPicture &picture) {
	_appearDuration = 0;
	hideSprites();
	_picture = &picture.surface();
	if (_screen.w != _picture->w)
		_screen.create(_picture->w, _picture->h);
	_basePalette = picture.paletteWords();
	memcpy(_palette, _basePalette, sizeof(_palette));
	if (_flash != kNoFlash && _flashTick)
		applyFlash(_flashTick - 1);
	_paletteDirty = true;
}

void Renderer::drawPicture() {
	_screen.copyRectToSurface(*_picture, 0, 0, Common::Rect(_screen.w, _screen.h));
	_screenDirty = true;
}

void Renderer::showPicture(const StosPackedPicture &picture, uint duration, Dissolve step) {
	preparePicture(picture);
	// The boat fades in over the bard and the last lines of the story.
	if (duration) {
		assert(_screen.w == 320 && _screen.h == 200);
		_appearStep = step;
		_appearTick = 0;
		_appearDuration = Pacing::appearDuration(duration);
	} else {
		drawPicture();
	}
}

void Renderer::advanceAppear(bool finish) {
	if (!appearing())
		return;
	if (finish) {
		_appearDuration = 0;
		drawPicture();
		return;
	}

	// All three steps visit every pixel exactly once.
	const uint32 first = Pacing::appearPixels(_appearTick, _appearDuration);
	const uint32 end = Pacing::appearPixels(++_appearTick, _appearDuration);
	uint32 pos = (first * _appearStep) % 64000;
	for (uint32 i = first; i < end; ++i) {
		const int x = pos % 320, y = pos / 320;
		_screen.setPixel(x, y, _picture->getPixel(x, y));
		pos = (pos + _appearStep) % 64000;
	}
	if (_appearTick == _appearDuration)
		_appearDuration = 0;
	_screenDirty = true;
}

void Renderer::enterText(bool ambient) {
	preparePicture(*_resources.picture("PE"));
	if (ambient)
		_bookTick = 0;
}

void Renderer::renderText(bool cursor) {
	drawPicture();
	_window.draw(*_screen.surfacePtr(), cursor);
}

void Renderer::blinkCursor(bool visible) {
	_window.redrawCursor(*_screen.surfacePtr(), *_picture, visible);
	_screenDirty = true;
}

void Renderer::beginTextReveal() {
	// With the sprites hidden, composition leaves the frozen book page alone.
	hideSprites();
	if (_overlay.w != _screen.w)
		_overlay.create(_screen.w, _screen.h);
	_overlay.copyRectToSurface(*_picture, 0, 0, Common::Rect(_screen.w, _screen.h));
	_window.draw(*_overlay.surfacePtr());
	_screen.clear();
	_screenDirty = true;
}

void Renderer::revealText(uint top) {
	if (top >= 200)
		return;
	_screen.copyRectToSurface(_overlay.rawSurface(), 0, top, Common::Rect(_screen.w, 200 - top));
	_screenDirty = true;
}

void Renderer::renderIntroText(bool full) {
	// The first letter opens the window. A line wrap can scroll every row.
	if (full || !_introWindow.cursorColumn())
		_introWindow.draw(*_screen.surfacePtr());
	else
		_introWindow.drawCell(*_screen.surfacePtr(), _introWindow.cursorColumn() - 1, _introWindow.cursorRow());
	_screenDirty = true;
}

void Renderer::drawLowWindow(int column, int row, uint width, uint height,
	                         const Common::String &text, uint borderStyle) {
	StosTextWindow window;
	window.setInk(15);
	window.setPaper(0);
	if (!window.open(column, row, width, height, &_resources.mainFont(), borderStyle))
		return;
	window.write(text);
	window.draw(*_screen.surfacePtr());
	_screenDirty = true;
}

void Renderer::renderScene(const State &state) {
	const Scene *scene = _resources.program().scene(state.scene);
	if (!scene)
		return;
	Common::String key = state.selectedPicture;
	if (key.empty())
		key = scene->picture;
	if (key == "#" || key.empty())
		key = state.loadedPicture;
	const StosPackedPicture *picture = _resources.picture(key);
	if (!picture)
		return;
	showPicture(*picture);
	if (scene->picture == "#" && !scene->text.empty())
		drawLowWindow(1, 1, 38, 3, scene->text[0].substr(0, 33) + "..", 11);
}

bool Renderer::renderMap(const State &state, bool graphical) {
	const StosPackedPicture *map = _resources.picture("C");
	showPicture(*map);
	if (!_resources.mapMarker.image(1))
		return false;
	_palette[1] = 0x740;

	struct MapMarker {
		uint16 firstScene, lastScene;
		uint16 x, y;
	};
	static const MapMarker markers[] = {
		// Scene 630 and the end of the range take precedence over 622-695.
		{ 630,  630, 230,  42}, { 695,  696, 230,  42}, { 600,  608, 168, 110},

		{  71,   76, 196, 120}, {  82,   86, 202, 120}, {  87,   87, 310, 102},
		{  88,   89,  76, 120}, {  90,   90, 140, 123}, {  94,   94, 140, 123},
		{  95,   95, 153, 160}, {  98,   98, 153, 160},
		{ 100,  100, 190, 120}, { 170,  170, 190, 120}, { 175,  175, 190, 120},
		{ 177,  177, 190, 120}, { 180,  180, 190, 120}, { 200,  200, 190, 120},
		{ 500,  500, 190, 120}, { 580,  580, 190, 120}, { 590,  590, 190, 120},
		{ 609,  609, 160,  86}, { 622,  695, 186,  50}, { 700,  740, 190,  80},
		{ 770,  770, 200,  80}, { 777,  789, 210,  80}, { 790,  794, 224,  82},
		{ 795,  800, 186,  50}, { 950,  950, 186,  50}, { 960,  960, 186,  50},
		{ 970,  970, 186,  50}, {1000, 1000, 186,  50}, {1100, 1100, 186,  50},
		{1130, 1130, 186,  50}, {1200, 1200, 186,  50}, {1400, 1400, 186,  50},
		{1500, 1500, 186,  50}, {1600, 1600,  80,  76}, {1610, 1610,  40,  84},
		{1620, 1620,  30,  84}, {1630, 1630,  20,  82}, {1635, 1635,  20,  82},
		{1637, 1637,  20,  82}, {1639, 1639,  20,  82}, {1649, 1649,   4,  84},
		{1650, 1650, 118,  71}, {1700, 1700, 118,  71}, {1800, 1800, 118,  71},
		{1900, 1900, 100,  50}, {1920, 1920, 100,  50}, {1980, 1980, 100,  50},
		{1990, 1999, 146,  44}, {2000, 2099,  98,  22}, {2100, 2800, 130,  14}
	};

	const int32 scene = graphical ? state.scene : state.textScene;
	for (uint i = 0; i < ARRAYSIZE(markers); ++i) {
		const MapMarker &marker = markers[i];
		if (scene >= marker.firstScene && scene <= marker.lastScene) {
			_resources.mapMarker.blit(_screen, 1, marker.x, marker.y);
			break;
		}
	}
	return true;
}

void Renderer::restorePortraits(uint first, uint second, uint third) {
	setSprite(0, 250, 25, first);
	setSprite(1, 300, 25, second);
	setSprite(2, 350, 25, third);
}

void Renderer::updatePortraits(const State &state) {
	// Returning from the map can show portraits from an earlier scene.
	const int32 scene = state.panelScene;
	if (state.inventoryPanel) {
		if (scene >= 2500 && scene < 4300)
			restorePortraits(15, 16, 0);
		else if (scene >= 4300 && state.mirror == 1)
			restorePortraits(15, 16, 14);
		// Empty inventory slots leave the last portraits on screen.
		return;
	}

	struct PortraitSet {
		uint16 scene;
		byte first, second, third;
	};
	static const PortraitSet portraits[] = {
		{ 100,  5,  4,  0}, { 200,  5,  0,  0}, { 500,  5,  0,  0},
		{1000,  6,  0,  0}, {1100,  6,  0,  0}, {1200,  6,  0,  0},
		{1400,  6,  0,  0}, {1500,  6,  0,  0},
		{2100,  7,  7,  7}, {2200,  7,  7,  7}, {2400,  7,  7,  7},
		{2500,  7,  7,  7}, {2600,  7,  7,  7}, {2800,  7,  7,  7},
		{3200,  8,  0,  0}, {3400,  8,  0,  0}, {3500,  8,  9, 12},
		{3700,  8,  9, 12}, {3900,  8,  0,  0}, {4100, 12,  0,  0},
		{4300, 12,  0,  0}, {5000, 17, 18, 19}, {5200, 17, 18, 19},
		{6300, 12,  0,  0}, {6600,  2,  9,  0}, {6900, 13,  0,  0},
		{7000, 13,  0,  0}, {7200, 13,  0,  0}
	};
	for (uint i = 0; i < ARRAYSIZE(portraits); ++i) {
		const PortraitSet &set = portraits[i];
		if (scene == set.scene) {
			restorePortraits(set.first, set.second, set.third);
			return;
		}
	}
	restorePortraits(0, 0, 0);
}

void Renderer::renderLowPrompt(const Common::String &text, bool death) {
	// Leave the caption visible behind the question.
	if (death)
		drawLowWindow(1, 10, 38, 5, text, 1);
	else
		drawLowWindow(10, 10, 20, 3, text, 1);
}

} // namespace Persee

} // namespace Stos
