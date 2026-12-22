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

#ifndef STOS_PERSEE_RENDERER_H
#define STOS_PERSEE_RENDERER_H

#include "graphics/managed_surface.h"

#include "stos/graphics/text_window.h"

namespace Stos {

class StosPackedPicture;
class StosPresenter;

namespace Persee {

class Resources;
struct State;

class Renderer {
public:
	enum { kTextColumns = 70, kTextRows = 12 };
	// APPEAR steps 10, 1 and 72 advance by these distances in screen pixels.
	enum Dissolve { kTitleDissolve = 77, kSceneDissolve = 22223, kAthenaDissolve = 1491 };

	explicit Renderer(const Resources &resources);

	enum Flash { kNoFlash, kTitleFlash, kBoatFlash, kAthenaFlash, kBlockedFlash };
	uint width() const { return _screen.w; }
	void startFlash(Flash effect);
	void stopFlash();
	void tickVbl();
	void present(StosPresenter &presenter);
	void resetBook();
	bool drawBoat(uint tick, bool departing);
	void setSprite(uint layer, int x, int y, uint image);
	void hideSprites();
	void showPicture(const StosPackedPicture &picture, uint duration = 0, Dissolve step = kSceneDissolve);
	bool appearing() const { return _appearDuration != 0; }
	void advanceAppear(bool finish);
	void enterText(bool ambient = true);
	void renderText(bool cursor = false);
	void blinkCursor(bool visible);
	void beginTextReveal();
	void revealText(uint top);
	StosTextWindow &window() { return _window; }
	StosTextWindow &introWindow() { return _introWindow; }
	void renderIntroText(bool full = true);
	void renderScene(const State &state);
	bool renderMap(const State &state, bool graphical = false);
	void updatePortraits(const State &state);
	uint portraitID(uint index) const { return index < 3 ? _layers[index].image : 0; }
	void restorePortraits(uint first, uint second, uint third);
	void renderLowPrompt(const Common::String &text, bool death);

private:
	// Front to back. The intro uses four sprites, the book three portraits
	// in front of one moving decoration. A zero image hides the layer.
	struct Sprite {
		int x, y;
		uint image;
	};
	Sprite _layers[4];
	int _bookTick;
	Graphics::ManagedSurface _screen, _overlay;
	bool _screenDirty, _paletteDirty;
	const uint16 *_basePalette;
	uint16 _palette[16];
	Flash _flash;
	uint32 _flashTick;
	void flashColor(uint index, uint16 color);
	void applyFlash(uint32 tick);

	const Resources &_resources;
	const Graphics::Surface *_picture; // Borrowed from Resources.
	Dissolve _appearStep;
	uint _appearTick, _appearDuration;
	StosTextWindow _window, _introWindow;

	void preparePicture(const StosPackedPicture &picture);
	void drawPicture();
	void drawLowWindow(int column, int row, uint width, uint height,
	                   const Common::String &text, uint borderStyle);
};

} // namespace Persee

} // namespace Stos

#endif // STOS_PERSEE_RENDERER_H
