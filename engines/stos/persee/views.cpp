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

#include "stos/persee/game.h"

#include "common/util.h"

#include "stos/persee/pacing.h"
#include "stos/presenter.h"
#include "stos/persee/renderer.h"

namespace Stos {

namespace Persee {

void PerseeGame::commitPicture() {
	if (_state.selectedPicture != "#")
		_state.loadedPicture = _state.selectedPicture;
}

void PerseeGame::showBook(bool ambient) {
	_renderer->enterText(ambient);
	_view = kTextView;
	_phase = kText;
	resetTextMouse();
	_dirty = true;
}

void PerseeGame::openPicture() {
	if (_phase != kText)
		return;
	render();
	_delay = Pacing::pictureLoadWait(_state.selectedPicture, _state.loadedPicture);
	if (_delay) {
		_renderer->hideSprites();
		_phase = kPictureWait;
		return;
	}
	enterPicture();
}

void PerseeGame::enterPicture() {
	_state.scene = _state.textScene;
	_initialPicture = false;
	_pictureMoved = false;
	_mouseShape = -1;
	showScene(true);
	warpMouse(Common::Point(163, 175));
}

void PerseeGame::showScene(bool entered) {
	commitPicture();
	_view = kPictureView;
	_delay = Pacing::captionWait(_state.selectedPicture, entered);
	_phase = _delay ? kCaptionWait : kPicture;
	_renderer->renderScene(_state);
	updateCursor();
	_dirty = false;
}

void PerseeGame::closePicture() {
	if (_phase != kPicture)
		return;
	if (_pictureMoved && _state.scene >= 100)
		_state.score = _state.scene;
	if (!_initialPicture && !_pictureMoved) {
		showBook();
		_state.panelScene = _state.scene;
		_renderer->updatePortraits(_state);
		return;
	}

	const bool first = _initialPicture;
	_initialPicture = false;
	_renderer->window().clear();
	showBook(!first);
	_input.clear();
	enterScene(_state.scene, kTextEntry);
	if (first && _phase == kText)
		beginFirstTextReveal();
}

void PerseeGame::beginFirstTextReveal() {
	_renderer->beginTextReveal();
	_cursor.show(false);
	_textRevealTick = 0;
	_textRevealY = 0;
	_phase = kTextReveal;
	_view = kSequenceView;
	_dirty = false;
}

void PerseeGame::tickFirstTextReveal() {
	if (++_textRevealTick >= Pacing::kFirstTextRevealTicks) {
		finishFirstTextEntry();
		return;
	}

	// Later positions in the same tick cover all earlier rows.
	const uint previous = _textRevealY;
	while (_textRevealY <= 320 && Pacing::textCopyTick(_textRevealY) <= _textRevealTick)
		++_textRevealY;
	if (_textRevealY != previous)
		_renderer->revealText(321 - _textRevealY);
}

void PerseeGame::finishFirstTextEntry() {
	// Music and the book animation start when the first scroll ends.
	_renderer->enterText(true);
	_phase = kText;
	_view = kTextView;
	_music.play();
	_music.setTempo(28);
	resetTextMouse();
	_questionMacro.clear();
	_dirty = true;
}

void PerseeGame::openMap() {
	const bool graphical = _phase == kPicture;
	if (graphical && _state.scene >= 100)
		_state.score = _state.scene; // Even a refused map request counts.
	if ((_phase != kText && !graphical) ||
	    (graphical ? _state.scene > 2895 : _state.textDestination >= 2895))
		return;
	_phase = kMap;
	if (!_renderer->renderMap(_state, graphical)) {
		returnFromMap();
		return;
	}
	_cursor.show(false);
	_dirty = false;
}

void PerseeGame::returnFromMap() {
	if (_phase != kMap)
		return;
	if (_view == kTextView) {
		showBook();
		_renderer->updatePortraits(_state);
	} else {
		_phase = kPicture;
		_renderer->renderScene(_state);
		_mouseShape = -1;
		updateCursor();
		_dirty = false;
	}
}

void PerseeGame::resetTextMouse() {
	// A warp may not generate a move event before the next shortcut.
	_mouseShape = -1;
	warpMouse(Common::Point(290, 26));
	updateCursor();
}

void PerseeGame::updateCursor() {
	const bool text = _view == kTextView;
	if (!text && _view != kPictureView) {
		_cursor.show(false);
		return;
	}

	// The book uses a flight-dependent sprite. Pictures use the system pointer.
	int image = 2;
	if (text)
		image = _state.flight == 0 ? 1 : _state.flight == 1 ? 21 : 22;
	if (_mouseShape != image) {
		const StosSpriteBank &bank = text ? _resources.mainSprites() : _resources.systemCursors();
		const SpriteImage *sprite = bank.image(image);
		if (sprite)
			_cursor.replace(*sprite, _presenter->scaleX(_renderer->width()), _presenter->scaleY());
		_mouseShape = image;
	}
	_cursor.show(!text || (_phase != kVictoryWait && _phase != kVictoryMessage));
}

void PerseeGame::handleMouseClick(const Common::Point &position) {
	if (_phase == kText) {
		if (Common::Rect(138, 24, 206, 45).contains(position))
			openPicture();
		else if (Common::Rect(436, 24, 503, 45).contains(position))
			openMap();
		return;
	}
	if (_phase != kPicture)
		return;
	if (Common::Rect(32, 160, 71, 187).contains(position)) {
		if (_state.scene >= 100)
			_state.score = _state.scene;
		_phase = kQuitQuestion;
		_dirty = true;
		answerFromMacro();
		return;
	}
	if (Common::Rect(230, 160, 277, 185).contains(position)) {
		closePicture();
		return;
	}
	if (Common::Rect(154, 156, 197, 189).contains(position)) {
		openMap();
		return;
	}
	static const int16 zones[][4] = {
		{110, 154, 127, 167}, {110, 180, 125, 193},
		{92, 168, 111, 179}, {124, 168, 139, 179}
	};
	for (uint direction = 0; direction < ARRAYSIZE(zones); ++direction) {
		const Common::Rect zone(zones[direction][0], zones[direction][1],
		                        zones[direction][2], zones[direction][3]);
		if (!zone.contains(position))
			continue;
		navigate(direction);
		break;
	}
}

void PerseeGame::answerFromMacro() {
	if (_questionMacro.empty())
		return;
	byte character = static_cast<byte>(_questionMacro[0]);
	_questionMacro.deleteChar(0);
	if (character == '`') {
		character = 13;
		_questionMacro.clear();
	}
	answer(character);
}

void PerseeGame::handleQuestionKey(const Common::KeyState &key) {
	// Questions consume one character at a time, even from a function key macro.
	if (key.keycode >= Common::KEYCODE_F1 && key.keycode <= Common::KEYCODE_F10) {
		static const char *const macros[] = {
			" ", "list ", "listbank`", "fload\"*.bas\"`", "fsave\"*.bas\"`",
			"run`", "dir`", "dir$= dir$ + \"\\`", "previous`", "off`",
			"full`", "multi 2`", "multi 3`", "multi 4`", "mode 0`",
			"mode 1`", "accnew:accload\"*\"`", "default`", "env`", "key list`"
		};
		_questionMacro = macros[key.keycode - Common::KEYCODE_F1 + (key.flags & Common::KBD_SHIFT ? 10 : 0)];
		answerFromMacro();
		return;
	}
	switch (key.keycode) {
	case Common::KEYCODE_BACKSPACE:
	case Common::KEYCODE_DELETE:
	case Common::KEYCODE_UP:
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_HOME:
		return;
	case Common::KEYCODE_INSERT:
	case Common::KEYCODE_HELP:
	case Common::KEYCODE_UNDO:
		answer(0);
		return;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER: answer(13); return;
	case Common::KEYCODE_ESCAPE: answer(27); return;
	case Common::KEYCODE_TAB: answer(9); return;
	default: break;
	}
	if (key.ascii > 0 && key.ascii <= 255)
		answer(static_cast<byte>(key.ascii));
}

void PerseeGame::answer(byte character) {
	if (character >= 'a' && character <= 'z')
		character -= 'a' - 'A';
	const bool yes = character == _resources.program().affirmativeKey();
	if (_phase == kDeathQuestion) {
		if (yes)
			startMain();
		else
			stop();
	} else if (_phase == kRestartQuestion) {
		if (yes)
			startMain();
		else {
			_renderer->window().newline();
			_renderer->window().newline();
			prompt();
		}
	} else if (_phase == kQuitQuestion) {
		if (yes)
			stop();
		else {
			_phase = kPicture;
			_dirty = true;
		}
	}
}

} // namespace Persee

} // namespace Stos
