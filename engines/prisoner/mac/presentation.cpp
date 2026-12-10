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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "audio/audiostream.h"
#include "audio/decoders/aiff.h"

#include "engines/metaengine.h"
#include "engines/savestate.h"

#include "graphics/cursorman.h"
#include "graphics/macgui/macmenu.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/paletteman.h"

#include "gui/message.h"

#include "prisoner/prisoner.h"
#include "prisoner/mac/language.h"
#include "prisoner/mac/presentation.h"
#include "prisoner/resource.h"
#include "prisoner/screen.h"

namespace Prisoner {

MacPresentation::MacPresentation(PrisonerEngine &vm) : _vm(vm),
		_macWindowManager(nullptr), _macMenu(nullptr), _macMenuActive(false),
		_macMenuCommand(-1), _macSaveSlot(-1) {
}

MacPresentation::~MacPresentation() {
	_vm._mixer->stopHandle(_macSoundHandle);
	delete _macWindowManager;
}

bool MacPresentation::initializeMac() {
	const Common::Path path("Prisoner of Ice");
	return _application.open(path) && _application.hasResFork();
}

bool MacPresentation::loadMacImage(uint16 resourceID, byte *palette) {
	Common::ScopedPtr<Common::SeekableReadStream> pixels(_application.getResource(MKTAG('D', 'A', 'T', 'A'), resourceID));
	Common::ScopedPtr<Common::SeekableReadStream> colors(_application.getResource(MKTAG('D', 'A', 'T', 'A'), resourceID + 1));
	if (!pixels || !colors || pixels->size() != 640 * 480 || colors->size() != 768) {
		warning("Invalid Macintosh image DATA %u", resourceID);
		return false;
	}
	if (_macScreen.empty())
		_macScreen.create(640, 480, Graphics::PixelFormat::createFormatCLUT8());
	return pixels->read(_macScreen.getPixels(), 640 * 480) == 640 * 480 &&
		colors->read(palette, 768) == 768 && !pixels->err() && !colors->err();
}

void MacPresentation::presentMacScreen() {
	_vm._system->copyRectToScreen(_macScreen.getPixels(), _macScreen.pitch, 0, 0, _macScreen.w, _macScreen.h);
	_vm._system->updateScreen();
}

void MacPresentation::fadeMacPalette(const byte *palette, bool fadeIn, uint increment) {
	byte colors[768];
	for (uint step = 0; step <= 256 && !_vm.shouldQuit(); step += increment) {
		const uint level = fadeIn ? step : 256 - step;
		for (uint i = 0; i < sizeof(colors); ++i)
			colors[i] = palette[i] * level / 256;
		_vm._system->getPaletteManager()->setPalette(colors, 0, 256);
		_vm._system->updateScreen();
		_vm._system->delayMillis(1000 / 60);
	}
}

void MacPresentation::waitMacDismissal(uint32 timeoutMillis) {
	const uint32 start = _vm._system->getMillis();
	while (!_vm.shouldQuit() && (!timeoutMillis || _vm._system->getMillis() - start < timeoutMillis)) {
		Common::Event event;
		while (_vm._system->getEventManager()->pollEvent(event)) {
			if (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_LBUTTONDOWN ||
					event.type == Common::EVENT_RBUTTONDOWN || event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)
				return;
		}
		_vm._system->updateScreen();
		_vm._system->delayMillis(10);
	}
}

void MacPresentation::showMacStartup() {
	// The European application omits the publisher logo.
	if (!_application.getResLength(MKTAG('D', 'A', 'T', 'A'), 147) &&
			!_application.getResLength(MKTAG('D', 'A', 'T', 'A'), 148))
		return;
	byte palette[768];
	if (!loadMacImage(147, palette))
		return;
	byte savedPalette[768];
	_vm._system->getPaletteManager()->grabPalette(savedPalette, 0, 256);
	const bool cursorVisible = CursorMan.showMouse(false);
	byte black[768] = {0};
	_vm._system->getPaletteManager()->setPalette(black, 0, 256);
	presentMacScreen();
	fadeMacPalette(palette, true, 8);
	waitMacDismissal(1500);
	fadeMacPalette(palette, false, 8);
	_vm._system->getPaletteManager()->setPalette(savedPalette, 0, 256);
	_vm._screen->update();
	CursorMan.showMouse(cursorVisible);
	_vm.initInput();
	_vm.resetFrameValues();
}

void MacPresentation::showMacAbout() {
	byte savedPalette[768];
	_vm._system->getPaletteManager()->grabPalette(savedPalette, 0, 256);
	byte palette[768];
	if (!loadMacImage(144, palette))
		return;
	const bool cursorVisible = CursorMan.showMouse(false);
	fadeMacPalette(savedPalette, false, 16);
	presentMacScreen();
	fadeMacPalette(palette, true, 16);
	waitMacDismissal(0);
	fadeMacPalette(palette, false, 16);
	if (loadMacImage(142, palette)) {
		presentMacScreen();
		fadeMacPalette(palette, true, 16);
		_macWindowManager->passPalette(palette, 256);
	}
	CursorMan.showMouse(cursorVisible);
}

static bool readMacMenu(Common::MacResManager &application, Graphics::MacMenu &menu, uint16 resourceID) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(application.getResource(MKTAG('M', 'E', 'N', 'U'), resourceID));
	if (!stream || stream->size() < 15)
		return false;
	const uint16 menuID = stream->readUint16BE();
	stream->skip(8);
	const uint32 enabled = stream->readUint32BE();
	const Common::String title = stream->readPascalString();
	if (title.empty() || stream->eos() || stream->err())
		return false;
	const int index = menu.addMenuItem(nullptr, title);
	Graphics::MacMenuSubMenu *submenu = menu.addSubMenu(nullptr, index);
	for (uint item = 0; stream->pos() < stream->size(); ++item) {
		const Common::String label = stream->readPascalString();
		if (stream->eos() || stream->err())
			return false;
		if (label.empty())
			return true;
		if (stream->size() - stream->pos() < 4 || item >= 31)
			return false;
		stream->readByte();
		const byte shortcut = stream->readByte();
		stream->readByte();
		const byte style = stream->readByte();
		menu.addMenuItem(submenu, label, (menuID << 16) | item, style, shortcut, (enabled & (1U << (item + 1))) != 0);
	}
	return false;
}

bool MacPresentation::initializeMacMenu() {
	if (_macWindowManager)
		return true;
	const uint16 languageOffset = getMacLanguageResourceOffset(_vm._languageChar);
	Common::ScopedPtr<Common::SeekableReadStream> bar(_application.getResource(MKTAG('M', 'B', 'A', 'R'), 128 + languageOffset));
	if (!bar || bar->size() != 6 || bar->readUint16BE() != 2)
		return false;
	byte palette[768];
	_vm._system->getPaletteManager()->grabPalette(palette, 0, 256);
	_macWindowManager = new Graphics::MacWindowManager(Graphics::kWMModeNoDesktop |
		Graphics::kWMModalMenuMode | Graphics::kWMModeForceMacFonts |
		Graphics::kWMModeNoCursorOverride | Graphics::kWMNoScummVMWallpaper);
	_vm._system->getPaletteManager()->setPalette(palette, 0, 256);
	_macWindowManager->setEngine(&_vm);
	_macWindowManager->setScreen(&_macScreen);
	_macWindowManager->passPalette(palette, 256);
	_macMenu = _macWindowManager->addMenu();
	_macMenu->setCommandsCallback(macMenuCallback, this);
	for (uint i = 0; i < 2; ++i) {
		if (!readMacMenu(_application, *_macMenu, bar->readUint16BE())) {
			delete _macWindowManager;
			_macWindowManager = nullptr;
			_macMenu = nullptr;
			return false;
		}
	}
	_macMenu->calcDimensions();
	return true;
}

void MacPresentation::updateMacMenu() {
	Graphics::MacMenuItem *file = _macMenu->getMenuItem(1);
	const bool saving = _vm.canSaveGameStateCurrently();
	_macMenu->setEnabled(_macMenu->getSubMenuItem(file, 2), _vm.canLoadGameStateCurrently());
	_macMenu->setEnabled(_macMenu->getSubMenuItem(file, 3), saving);
	_macMenu->setEnabled(_macMenu->getSubMenuItem(file, 4), saving);
}

void MacPresentation::macMenuCallback(int command, Common::String &name, void *data) {
	static_cast<MacPresentation *>(data)->_macMenuCommand = command;
}

void MacPresentation::runMacMenu() {
	if (_macMenuActive)
		return;
	byte palette[768];
	if (!loadMacImage(142, palette) || !initializeMacMenu())
		return;
	_vm._system->getPaletteManager()->grabPalette(_macGamePalette, 0, 256);
	const bool keepSounds = _vm._keepSoundsOnPause;
	_vm._keepSoundsOnPause = true;
	PauseToken pause = _vm.pauseEngine();
	_macMenuActive = true;
	_macMenuCommand = -1;
	const bool cursorVisible = CursorMan.isVisible();
	_macWindowManager->pushCursor(Graphics::kMacCursorArrow);
	CursorMan.showMouse(true);
	_vm._system->getPaletteManager()->setPalette(palette, 0, 256);
	_macWindowManager->passPalette(palette, 256);
	updateMacMenu();
	_macMenu->draw(&_macScreen, true);
	presentMacScreen();
	bool loaded = false;
	bool resume = false;
	while (!resume && !_vm.shouldQuit()) {
		Common::Event event;
		while (_vm._system->getEventManager()->pollEvent(event)) {
			if (event.type == Common::EVENT_KEYDOWN && event.kbd.keycode == Common::KEYCODE_ESCAPE) {
				resume = true;
				break;
			}
			if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kActionMacMenu) {
				resume = true;
				break;
			}
			_macMenu->processEvent(event);
			if (_macMenuCommand != -1)
				break;
		}
		const int command = _macMenuCommand;
		_macMenuCommand = -1;
		if (command != -1)
			_macMenu->closeMenu();
		switch (command) {
		case 128 << 16:
			showMacAbout();
			break;
		case 129 << 16:
			resume = true;
			break;
		case (129 << 16) | 2:
			loaded = runMacSaveLoad(false);
			resume = loaded;
			break;
		case (129 << 16) | 3:
			saveMacGame(false);
			break;
		case (129 << 16) | 4:
			saveMacGame(true);
			break;
		case (129 << 16) | 6:
			if (confirmMacQuit())
				_vm.quitGame();
			break;
		default:
			break;
		}
		updateMacMenu();
		_macMenu->draw(nullptr, true);
		_vm._system->updateScreen();
		_vm._system->delayMillis(10);
	}
	_macMenu->closeMenu();
	_macMenuActive = false;
	_macWindowManager->popCursor();
	CursorMan.showMouse(cursorVisible);
	_vm._system->getPaletteManager()->setPalette(loaded ? _vm._effectPalette : _macGamePalette, 0, 256);
	_vm._screen->update();
	pause.clear();
	if (_vm.isPaused())
		_vm._keepSoundsOnPause = keepSounds;
	_vm._currMouseCursor = -1;
	_vm.resetMouseCursorValues();
	_vm.initInput();
	_vm.resetFrameValues();
}

void MacPresentation::setMacSaveSlot(int slot) {
	_macSaveSlot = slot == _vm.getAutosaveSlot() ? -1 : slot;
}

bool MacPresentation::saveMacGame(bool saveAs) {
	if (!_vm.canSaveGameStateCurrently())
		return false;
	if (saveAs || _macSaveSlot < 0)
		return runMacSaveLoad(true);
	const SaveStateDescriptor save = _vm.getMetaEngine()->querySaveMetaInfos(ConfMan.getActiveDomainName().c_str(), _macSaveSlot);
	if (save.getDescription().empty() || save.getWriteProtectedFlag() || save.getLocked())
		return runMacSaveLoad(true);
	byte palette[768];
	_vm._system->getPaletteManager()->grabPalette(palette, 0, 256);
	_vm._system->getPaletteManager()->setPalette(_macGamePalette, 0, 256);
	_vm._screen->update();
	const Common::Error result = _vm.saveGameState(_macSaveSlot, save.getDescription());
	_vm._system->getPaletteManager()->setPalette(palette, 0, 256);
	presentMacScreen();
	if (result.getCode() != Common::kNoError) {
		GUI::MessageDialog dialog(Common::U32String(result.getDesc()));
		dialog.runModal();
		return false;
	}
	return true;
}

void MacPresentation::playMacSound(uint16 resourceID, bool wait) {
	if (!_vm._mixer->isReady() || _vm._mixer->isSoundTypeMuted(Audio::Mixer::kSFXSoundType))
		return;
	Common::SeekableReadStream *resource = _application.getResource(MKTAG('D', 'A', 'T', 'A'), resourceID);
	if (!resource)
		return;
	Audio::AudioStream *sound = Audio::makeAIFFStream(resource, DisposeAfterUse::YES);
	if (!sound)
		return;
	_vm._mixer->stopHandle(_macSoundHandle);
	_vm._mixer->playStream(Audio::Mixer::kSFXSoundType, &_macSoundHandle, sound);
	while (wait && !_vm.shouldQuit() && _vm._mixer->isSoundHandleActive(_macSoundHandle))
		_vm._system->delayMillis(10);
}

bool MacPresentation::setMacDiskCursor() {
	Common::ScopedPtr<Common::SeekableReadStream> data(_application.getResource(MKTAG('D', 'A', 'T', 'A'), 130));
	if (!data || data->size() != 2010)
		return false;
	byte buffer[2010];
	if (data->read(buffer, sizeof(buffer)) != sizeof(buffer) || data->err())
		return false;
	AnimationResource cursor;
	Common::MemoryReadStream stream(buffer, sizeof(buffer));
	cursor.loadMac(stream);
	if (cursor._elements.size() < 2 || cursor._elements[1]->commands.empty())
		return false;
	const AnimationCommand *command = cursor._elements[1]->commands[0];
	if (command->cmd != kActCelSprite || command->points.empty() ||
			(uint16)command->argAsInt16() >= cursor._cels.size())
		return false;
	_vm.setMouseCursor(1, &cursor);
	return true;
}

void MacPresentation::drawMacOptionsPatch() {
	if (_macOptionsPatch.empty()) {
		Common::ScopedPtr<Common::SeekableReadStream> patch(_application.getResource(MKTAG('D', 'A', 'T', 'A'), 146));
		if (!patch || patch->size() != 351 * 55)
			return;
		_macOptionsPatch.resize(351 * 55);
		if (patch->read(&_macOptionsPatch[0], _macOptionsPatch.size()) != _macOptionsPatch.size() || patch->err()) {
			_macOptionsPatch.clear();
			return;
		}
	}
	_vm._screen->getScreen()->copyRectToSurface(&_macOptionsPatch[0], 351, 148, 309, 351, 55);
}

} // End of namespace Prisoner
