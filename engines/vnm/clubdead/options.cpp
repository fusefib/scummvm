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

#include "vnm/clubdead/clubdead.h"
#include "vnm/saves.h"
#include "common/events.h"
#include "common/stream.h"
#include "common/system.h"
#include "common/translation.h"
#include "gui/message.h"

namespace VNM {

namespace ClubDead {

static bool drawIndicator(Screen &screen, ResourceFile &art, const uint16 *strip, uint frame) {
	if (frame >= strip[6])
		return false;
	Common::ScopedPtr<Common::SeekableReadStream> in(art.readResource(strip[5] + frame));
	Graphic image;
	if (!in || image.readRaster(*in, false))
		return false;
	Graphics::Surface &dst = screen.canvas();
	if (strip[7] + image.width > dst.w || strip[8] + image.height > dst.h)
		return false;
	dst.copyRectToSurfaceWithKey(image.pixels.data(), image.width, strip[7], strip[8], image.width, image.height, 1);
	return true;
}

bool ClubDeadEngine::confirmLeave() {
	if (!_promptSave)
		return true;
	Common::U32StringArray choices;
	choices.push_back(_("Don't save"));
	choices.push_back(_("Cancel"));
	GUI::MessageDialog prompt(_("Do you want to save your game?"), _("Save"), choices);
	const int answer = runDialog(prompt);
	return answer == GUI::kMessageAlt || (answer == GUI::kMessageOK && saveGameDialog());
}

enum { kQuitGame = 1, kResume, kSave, kSaveAs, kNew, kOpen, kSwitch };

bool ClubDeadEngine::toolInput(const Common::Event &event, uint &action, bool busy) {
	// Mac File commands run over the current tool. Only Open and
	// New replace the game. A cancelled request keeps the selection.
	if (_mac && !busy && event.type == Common::EVENT_KEYDOWN) {
		_atCheckpoint = true;
		const bool ok = handleShortcut(event);
		_atCheckpoint = false;
		if (!ok || _restored) {
			action = kClose;
			return ok;
		}
	}
	action = roomInput(event);
	return true;
}

bool ClubDeadEngine::handleShortcut(const Common::Event &event, bool *redrawDisk) {
	if (!_mac || event.type != Common::EVENT_KEYDOWN || event.kbdRepeat ||
			!event.kbd.hasFlags(Common::KBD_META) || _screen.tracking() || _waitStep >= 0)
		return true;

	// The last entry in the Mac Volume menu uses Command-L.
	const Common::KeyCode key = event.kbd.keycode;
	if ((key >= Common::KEYCODE_1 && key <= Common::KEYCODE_9) || key == Common::KEYCODE_l) {
		_volume = key == Common::KEYCODE_l ? 100 : (key - Common::KEYCODE_0) * 10;
		_mixer->setChannelVolume(_ambience, channelVolume());
		if (redrawDisk)
			*redrawDisk = true;
		return true;
	}

	// The Mac menus switch these options without a button sound.
	static const Common::KeyCode kKeys[kOptionCount] = {
		Common::KEYCODE_f, Common::KEYCODE_e, Common::KEYCODE_h, Common::KEYCODE_g, Common::KEYCODE_a
	};
	for (uint i = 0; i < kOptionCount; ++i) {
		if (key == kKeys[i]) {
			_options[i] = !_options[i];
			if (redrawDisk)
				*redrawDisk = true;
			if (i == (_scenario.inLift && !redrawDisk ? kLiftMusic : kGameMusic))
				_mixer->stopHandle(_ambience);
			return true;
		}
	}

	// The Mac File menu assigns Command-S to Save As. It goes
	// dim after a save, unlike the button in Disk Access.
	switch (key) {
	case Common::KEYCODE_s:
		return !_promptSave || fileCommand(kSaveAs);
	case Common::KEYCODE_o:
		return fileCommand(kOpen);
	case Common::KEYCODE_n:
		return fileCommand(kNew);
	case Common::KEYCODE_q:
		return fileCommand(kQuitGame);
	default:
		return true;
	}
}

bool ClubDeadEngine::fileCommand(uint action) {
	if (action == kSave || action == kSaveAs) {
		if (action == kSaveAs || !_lastSlot)
			saveGameDialog();
		else if (saveGameState(_lastSlot, _lastName).getCode() != Common::kNoError)
			showSaveError();
	} else if (confirmLeave()) {
		if (action == kNew) {
			_mixer->stopHandle(_ambience);
			_restored = true;
			return newGame();
		}
		if (action == kOpen)
			loadGameDialog();
		else if (action == kQuitGame)
			quitGame();
	}
	return true;
}

bool ClubDeadEngine::diskAccess() {
	uint16 panel[29], sounds[12], meter[9], spinner[9];
	if (!readWords(_catalog, _tools[3], panel, ARRAYSIZE(panel)) ||
			!readWords(_catalog, panel[27], sounds, ARRAYSIZE(sounds)) || sounds[0] != 11 ||
			!readWords(_catalog, panel[23], meter, ARRAYSIZE(meter)) ||
			!readWords(_catalog, panel[25], spinner, ARRAYSIZE(spinner)) || !spinner[4] || !spinner[6])
		return false;

	const uint fileCues[] = {0, 8, 9, 10, 10, 5, 7};
	const uint cues[] = {2, 3, 6, 4, 1};
	uint frame = 0;
	uint32 next = getTotalPlayTime();
	bool redraw = true;
	while (!shouldQuit() && !_restored) {
		if (redraw) {
			_screen.clear();
			if (!_screen.still(panel[3]))
				return false;
			for (uint i = 0; i < 6; ++i) {
				if (!_screen.button(panel[4 + i], i + 1))
					return false;
			}
			for (uint i = 0; i < kOptionCount; ++i) {
				const uint index = i == kAnimations ? 24 : 10 + 3 * i;
				if (!_screen.button(panel[index], kSwitch + i, _options[i] ? 0 : 1))
					return false;
				if (i != kAnimations && !_screen.still(panel[index + (_options[i] ? 1 : 2)], true))
					return false;
			}
			if (!_options[kAnimations] && !_screen.still(panel[26], true))
				return false;
			if (!_screen.slider(0, panel[22], true))
				return false;
			_screen.progress(100 - _volume, 100);
			if (!drawIndicator(_screen, _art, meter, _volume / 10))
				return false;
		}

		const uint32 now = getTotalPlayTime();
		if (_options[kAnimations] && (redraw || (int32)(now - next) >= 0)) {
			if (!redraw)
				frame = (frame + 1) % spinner[6];
			if (!drawIndicator(_screen, _art, spinner, frame))
				return false;
			next = now + spinner[4] * 1000 / 60;
		}
		redraw = false;
		if (_options[kGameMusic] && !_mixer->isSoundHandleActive(_ambience) && !playSound(panel[28], &_ambience))
			return false;

		Common::Event event;
		while (_eventMan->pollEvent(event) && !_restored) {
			uint offset;
			if (_screen.dragSlider(event, 100, offset, true)) {
				_volume = 100 - offset;
				_mixer->setChannelVolume(_ambience, channelVolume());
				// The right edge of the thumb runs under the meter.
				if (!drawIndicator(_screen, _art, meter, _volume / 10))
					return false;
				continue;
			}
			if (!handleShortcut(event, &redraw))
				return false;
			if (redraw)
				break;
			if (_mac && event.type == Common::EVENT_KEYDOWN && event.kbd.keycode != Common::KEYCODE_ESCAPE)
				continue;
			const uint action = _screen.input(event);
			if (action && action < kSwitch) {
				if (!playEffect(sounds[fileCues[action]]))
					return false;
				if (action == kResume)
					return true;
				if (!fileCommand(action))
					return false;
			} else if (action >= kSwitch) {
				const uint index = action - kSwitch;
				if (!playEffect(sounds[cues[index]]))
					return false;
				_options[index] = !_options[index];
				if (index == kGameMusic)
					_mixer->stopHandle(_ambience);
				redraw = true;
				break;
			}
		}
		if (!redraw) {
			_screen.present();
			_system->delayMillis(10);
		}
	}
	return true;
}

} // End of namespace ClubDead

} // End of namespace VNM
