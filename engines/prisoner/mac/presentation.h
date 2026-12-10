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

#ifndef PRISONER_MAC_PRESENTATION_H
#define PRISONER_MAC_PRESENTATION_H

#include "common/array.h"
#include "common/macresman.h"

#include "audio/mixer.h"

#include "graphics/managed_surface.h"

namespace Graphics {
class MacMenu;
class MacWindowManager;
}

namespace Prisoner {

class PrisonerEngine;

enum MacAction {
	kActionMacMenu = 1
};

class MacPresentation {
public:
	explicit MacPresentation(PrisonerEngine &vm);
	~MacPresentation();
	bool initializeMac();
	void showMacStartup();
	char selectMacLanguage(char currentLanguage);
	void runMacMenu();
	bool runMacSaveLoad(bool saving);
	void setMacSaveSlot(int slot);
	void playMacSound(uint16 resourceID, bool wait = true);
	bool setMacDiskCursor();
	void drawMacOptionsPatch();

private:
	bool confirmMacQuit();
	bool saveMacGame(bool saveAs);
	bool loadMacImage(uint16 resourceID, byte *palette);
	void presentMacScreen();
	void fadeMacPalette(const byte *palette, bool fadeIn, uint increment);
	void waitMacDismissal(uint32 timeoutMillis);
	void showMacAbout();
	bool initializeMacMenu();
	void updateMacMenu();
	static void macMenuCallback(int command, Common::String &name, void *data);

	PrisonerEngine &_vm;
	Common::MacResManager _application;
	Graphics::ManagedSurface _macScreen;
	Graphics::MacWindowManager *_macWindowManager;
	Graphics::MacMenu *_macMenu;
	bool _macMenuActive;
	int _macMenuCommand;
	int _macSaveSlot;
	byte _macGamePalette[768];
	Common::Array<byte> _macOptionsPatch;
	Audio::SoundHandle _macSoundHandle;
};

} // End of namespace Prisoner

#endif // PRISONER_MAC_PRESENTATION_H
