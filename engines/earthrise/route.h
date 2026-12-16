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

#ifndef EARTHRISE_ROUTE_H
#define EARTHRISE_ROUTE_H

#include "earthrise/figures.h"
#include "earthrise/game_data.h"
#include "earthrise/parser.h"
#include "common/rect.h"

namespace Earthrise {

class EarthriseEngine;
class Opening;

class Route {
public:
	Route(EarthriseEngine &host, ResourceManager &resources, PlayerFigureSet &figures, GameState &state);
	static bool supportsRoom(uint16 room);
	bool enter(uint16 room, uint16 from, bool restore);
	bool move();
	bool moveActor();
	bool decompressing() const { return _state.decompressionCount >= 30; }
	bool decompress();
	bool command(ParsedCommand &parsed);
	void restoreLiveFromWork(const Common::Rect &rect);
	bool pauseGame();
	bool showWatch();
	SoundCueCode takeCue();
	const Common::Array<byte> &frame() const { return _live; }

private:
	friend class Opening;
	void setDepthBands(uint firstRow, uint last8, uint last6 = kDepthRowCount - 1, uint last4 = kDepthRowCount - 1);
	bool prepareRoom(uint16 from, bool restore);
	bool drawRoomEntry();
	struct HeldImage {
		char name[9]; // Eight archive characters and the terminator.
		IconData icon;
	};
	bool loadValidatedIcon(IconData &icon, const Common::String &name, const char *archive,
			uint width, uint height, byte variant, bool opaque, ImageUsage usage = kImageScene);
	bool loadHeldImage(HeldImage &image, const Common::String &name, const char *archive,
			uint width, uint height, byte variant, bool opaque);
	// Restore the dialog rectangle from room work before acknowledging it.
	bool sayOverRoomWork(GameTextId first, uint count = 1, int row = 0, bool accent = false);
	bool commonCommand(const ParsedCommand &parsed);
	bool fallbackReply(const ParsedCommand &parsed);
	bool selectVolume();
	bool waitOverRoomWork(int row, bool accent, SoundCueCode cue = kSoundCueNone);
	bool podCommand(const ParsedCommand &parsed);
	bool usePod(bool enter);
	bool restorePodExit();
	void finishPodExit();
	GameTextId farText();
	bool publishCue(SoundCueCode cue);
	bool loadHeldImages(const char *prefix, uint count, uint width, uint height, byte variant, bool opaque,
			const char *archive = nullptr);
	const IconData *held(const Common::String &name) const;
	bool draw(Common::Array<byte> &plane, const IconData &icon, int xPacked, int y, byte depth = 0);
	bool drawHeld(Common::Array<byte> &plane, const Common::String &name, int xPacked, int y);
	void resetWorkFromRoom();
	static void copyPlane(const Common::Array<byte> &src, Common::Array<byte> &dst);
	// Arguments use native packed X/width; the returned rectangle uses pixels.
	static Common::Rect copy(const Common::Array<byte> &src, Common::Array<byte> &dst,
			int xPacked, int y, int widthPacked, int height);
	byte attribute(int xPacked, int y) const;
	int footOffset() const { return _state.inHub ? 9 : 32; }
	bool canWalk(int x, int foot, uint16 direction) const;
	uint advancePanel(uint16 period, int limit, uint16 reset = 0);
	bool drawPanel(Common::Rect &panel, uint frame, int xPacked, int y, int widthPacked, int height);
	bool updateScenery(Common::Rect &panel);
	bool updateLadder();
	bool changeRoom();
	bool daemon();
	bool outOfOxygen();
	bool batteryWarning(bool lamp);
	bool showEquipmentWarning(int row);
	bool examineInventory(const ParsedCommand &parsed, bool &handled);
	bool examineGlasses();
	bool showCarriedItem(GameTextId figureNameId, GameTextId first, uint count, int row, bool textFirst = false);
	bool appendItemPower(uint16 power);
	bool loadItemFigure(GameTextId name, IconData &figure);
	bool showItemFigure(const IconData &figure, int row);
	bool drawDecompressionFrame(const IconData &frame, byte depth);
	EarthriseEngine &_host;
	ResourceManager &_resources;
	PlayerFigureSet &_figures;
	GameState &_state;
	RoomData _room;
	RoomScriptData _script;
	Common::Array<byte> _work;
	Common::Array<byte> _live;
	Common::Array<HeldImage> _images;
	byte _doorCode;
	bool _ready;
	Common::Array<SoundCueCode> _cues;
};

} // End of namespace Earthrise

#endif // EARTHRISE_ROUTE_H
