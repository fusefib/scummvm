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

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/translation.h"
#include "common/util.h"

#include "engines/engine.h"

#include "stos/persee/input.h"
#include "stos/persee/options.h"
#include "stos/persee/translation.h"
#include "stos/persee/pacing.h"
#include "stos/presenter.h"
#include "stos/persee/renderer.h"

namespace Stos {

namespace Persee {

// Questions use the default key even after remapping.
static const struct {
	const char *id, *label, *mapping;
	Common::KeyCode key;
} kBindings[] = {
	{"EXITS", _s("List exits"), "F1", Common::KEYCODE_F1},
	{"LOOK", _s("Look"), "F2", Common::KEYCODE_F2},
	{"SCORE", _s("Score"), "F3", Common::KEYCODE_F3},
	{"ATHENA", _s("Ask Athena"), "F4", Common::KEYCODE_F4},
	{"REPEAT", _s("Repeat last command"), "F8", Common::KEYCODE_F8},
	{"SAVE", _s("Save game"), "F6", Common::KEYCODE_F6},
	{"LOAD", _s("Load game"), "F7", Common::KEYCODE_F7},
	{"PICTURE", _s("Picture view"), "TAB", Common::KEYCODE_TAB},
	{"MAP", _s("Map"), "F9", Common::KEYCODE_F9}
};
static_assert(ARRAYSIZE(kBindings) == kActionEnd - kActionExits, "Missing shortcut");

void addShortcuts(Common::Keymap &map) {
	for (uint i = 0; i < ARRAYSIZE(kBindings); ++i) {
		Common::Action *action = new Common::Action(kBindings[i].id, _(kBindings[i].label));
		action->setCustomEngineActionEvent(kActionExits + i);
		action->addDefaultInputMapping(kBindings[i].mapping);
		map.addAction(action);
	}
}

static bool isWaitKey(const Common::KeyState &key) {
	if (key.ascii > 0 && key.ascii <= 255)
		return true;
	if (key.keycode >= Common::KEYCODE_F1 && key.keycode <= Common::KEYCODE_F10)
		return true;
	switch (key.keycode) {
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_ESCAPE:
	case Common::KEYCODE_TAB:
	case Common::KEYCODE_BACKSPACE:
	case Common::KEYCODE_DELETE:
	case Common::KEYCODE_UP:
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_HOME:
	case Common::KEYCODE_INSERT:
	case Common::KEYCODE_HELP:
	case Common::KEYCODE_UNDO:
		return true;
	default:
		return false;
	}
}

PerseeGame::PerseeGame(bool launchFromSave, Audio::Mixer *mixer)
	: _launchFromSave(launchFromSave), _presenter(nullptr), _music(mixer), _parser(_resources.program()) {
	_phase = kLoading;
	_view = kNoView;
	_introStage = kTitleWait;
	_openingStage = kOpeningP0Before;
	_skip = kNoSkip;
	_skipKey = Common::KEYCODE_INVALID;
	_ticks = _delay = 0;
	_introCharacter = _introFrame = _endingIndex = 0;
	_textRevealTick = _textRevealY = 0;
	_introCoordinate = 0;
	_mouseButtons = _titleChoice = 0;
	_paused = _dirty = false;
	_initialPicture = true;
	_pictureMoved = false;
	_endingExitRequested = false;
	_mouseShape = -1;
}

PerseeGame::~PerseeGame() {
}

Common::Error PerseeGame::initialize(StosPresenter &presenter) {
	Common::String error;
	if (!_resources.load(error, selectedTextLanguage()))
		return Common::Error(Common::kReadingFailed, error);

	_presenter = &presenter;
	_renderer.reset(new Renderer(_resources));
	_cursor.enter();
	if (_launchFromSave)
		_cursor.show(false);
	else
		startTitle();
	return Common::kNoError;
}

bool PerseeGame::selectMusic(const Common::Array<byte> &bank) {
	if (!_music.loadBank(bank.data(), bank.size())) {
		warning("Persée: invalid Music Definer bank.");
		return false;
	}
	return true;
}

void PerseeGame::pause(bool paused) {
	_music.pause(paused);
	_paused = paused;
}

void PerseeGame::tick() {
	if (_paused || _phase == kStopped || _phase == kLoading)
		return;
	++_ticks;
	_renderer->tickVbl();
	if (inOpening()) {
		tickSequence();
		return;
	}
	if (_phase == kTextReveal) {
		tickFirstTextReveal();
		return;
	}
	if (_phase == kCaptionWait) {
		if (!--_delay)
			_phase = kPicture;
		return;
	}
	if (_phase == kPictureWait) {
		if (!--_delay)
			enterPicture();
		return;
	}
	if (_phase == kEndingLead || _phase == kEnding) {
		tickEnding();
		return;
	}
	if (_phase == kWaitMessage || _phase == kForestWait || _phase == kAthenaWait ||
	    _phase == kBlockedWait || _phase == kVictoryWait || _phase == kVictoryMessage) {
		if (--_delay)
			return;
		resumeTurn();
	}
	if (_phase == kText && !_dirty && _ticks % 25 == 0)
		_renderer->blinkCursor((_ticks / 25 & 1) == 0);
}

void PerseeGame::render() {
	if (_dirty)
		drawView();
	_renderer->present(*_presenter);
}

void PerseeGame::drawView() {
	if (_view == kTextView) {
		_renderer->renderText(_phase == kText && ((_ticks / 25) & 1) == 0);
	} else if (_view == kPictureView) {
		if (_phase != kDeathQuestion)
			_renderer->renderScene(_state);
		if (_phase == kQuitQuestion)
			_renderer->renderLowPrompt(_resources.program().word(kQuitPrompt, 1), false);
		else if (_phase == kDeathQuestion) {
			const Common::String question = _resources.program().word(kDeathPrompt, 2) + "\n\n" +
			                                _resources.program().word(kDeathPrompt, 3);
			_renderer->renderLowPrompt(question, true);
		}
	}
	_dirty = false;
}

void PerseeGame::resumeTurn() {
	StosTextWindow &window = _renderer->window();
	switch (_phase) {
	case kWaitMessage:
		window.newline();
		window.newline();
		prompt();
		break;
	case kAthenaWait:
		_renderer->stopFlash();
		_renderer->enterText();
		_view = kTextView;
		resetTextMouse();
		// Fall through
	case kForestWait:
		describeScene(_resources.program().scene(_state.textDestination));
		break;
	case kBlockedWait:
		_renderer->stopFlash();
		showScene(false);
		break;
	case kVictoryWait:
		window.clear();
		_music.setTempo(60);
		window.setInk(3);
		window.write(_resources.program().word(kVictoryText, 1), true);
		window.setInk(2);
		window.newline();
		window.newline();
		_phase = kVictoryMessage;
		_delay = 100;
		_dirty = true;
		break;
	case kVictoryMessage:
		_view = kSequenceView;
		_phase = kEndingLead;
		_renderer->showPicture(_resources.picture(kPictureST));
		_delay = 50;
		_dirty = false;
		break;
	default:
		break;
	}
}

void PerseeGame::prompt() {
	_renderer->window().setInk(3);
	_renderer->window().write(_resources.program().word(kPrompt, 1));
	_input.clear();
	_phase = kText;
	_view = kTextView;
	_dirty = true;
	updateCursor();
}

void PerseeGame::saveGame() {
	// Flush earlier commands before the dialog takes its thumbnail.
	render();
	_presenter->flush();
	g_engine->saveGameDialog();
}

void PerseeGame::runFileCommand(bool saving) {
	// Typed file commands hide portraits. Shortcuts keep them.
	_renderer->restorePortraits(0, 0, 0);
	if (saving) {
		enterScene(_state.textScene);
		saveGame();
		return;
	}

	// LOAD may autosave before reading the slot.
	_phase = kLoading;
	render();
	if (g_engine->loadGameDialog())
		return;
	enterScene(_state.textDestination);
}

bool PerseeGame::inOpening() const {
	return _phase == kTitle || _phase == kIntroduction || _phase == kMainOpening;
}

bool PerseeGame::awaitingAnswer() const {
	return _phase == kRestartQuestion || _phase == kDeathQuestion || _phase == kQuitQuestion;
}

void PerseeGame::handleAction(uint action) {
	if (action < kActionExits || action >= kActionEnd)
		return;
	if (action == kActionPicture && _phase == kTextReveal) {
		_textRevealTick = Pacing::kFirstTextRevealTicks;
		return;
	}
	if (action == kActionLoad && canLoadState()) {
		g_engine->loadGameDialog();
		return;
	}
	if (awaitingAnswer()) {
		handleQuestionKey(Common::KeyState(kBindings[action - kActionExits].key, 0));
		return;
	}
	if (_phase == kEnding) {
		_endingExitRequested = true;
		return;
	}
	if (_phase == kGirlTrap) {
		leaveTrap();
		return;
	}
	if (action == kActionPicture) {
		if (_phase == kText)
			openPicture();
		else if (_phase == kPicture)
			closePicture();
		else if (_phase == kMap)
			returnFromMap();
		return;
	}
	if (action == kActionMap) {
		if (_phase == kText || _phase == kPicture)
			openMap();
		else if (_phase == kMap)
			returnFromMap();
		return;
	}
	if (_phase != kText)
		return;
	switch (action) {
	case kActionExits: submit(_resources.program().word(kShortcuts, 0), true, true); break;
	case kActionLook: submit(_resources.program().word(kShortcuts, 1), true, true); break;
	case kActionAthena: submit(_resources.program().word(kShortcuts, 2), true, true); break;
	case kActionScore: submit(_resources.program().word(kShortcuts, 3), true, true); break;
	case kActionRepeat: {
		const Common::String previous = _state.lastCommand;
		submit(previous, true);
		break;
	}
	case kActionSave:
		if (canSaveState())
			saveGame();
		break;
	default: break;
	}
}

void PerseeGame::handleEvent(const Common::Event &event) {
	if (_phase == kStopped)
		return;
	switch (event.type) {
	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
		handleAction(event.customType);
		break;
	case Common::EVENT_MOUSEMOVE:
	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_RBUTTONDOWN:
	case Common::EVENT_LBUTTONUP:
	case Common::EVENT_RBUTTONUP:
		handlePointer(event);
		break;
	case Common::EVENT_KEYUP:
		if (event.kbd.keycode == _skipKey)
			_skipKey = Common::KEYCODE_INVALID;
		break;
	case Common::EVENT_KEYDOWN:
		handleKey(event.kbd, event.kbdRepeat);
		break;
	default:
		break;
	}
}

void PerseeGame::warpMouse(const Common::Point &position) {
	const Common::Point point = _presenter->nativeToHost(position, _renderer->width());
	g_system->warpMouse(point.x, point.y);
}

void PerseeGame::handlePointer(const Common::Event &event) {
	Common::Point position = _presenter->hostToNative(event.mouse, _renderer->width());
	// The map keeps the mouse limits of the picture it covers.
	if (_view == kPictureView) {
		const Common::Point limited(CLIP<int>(position.x, 20, 306), CLIP<int>(position.y, 152, 198));
		if (limited != position) {
			position = limited;
			warpMouse(limited);
		}
	}

	if (event.type == Common::EVENT_MOUSEMOVE)
		return;
	const bool right = event.type == Common::EVENT_RBUTTONUP || event.type == Common::EVENT_RBUTTONDOWN;
	const byte button = right ? 2 : 1;
	if (event.type == Common::EVENT_LBUTTONUP || event.type == Common::EVENT_RBUTTONUP) {
		_mouseButtons &= ~button;
		return;
	}
	if ((_mouseButtons & button) && inOpening())
		return;
	_mouseButtons |= button;

	switch (_phase) {
	case kTitle:
		// Latch both buttons through release. Only right alone skips.
		_titleChoice |= _mouseButtons;
		break;
	case kGirlTrap:
		leaveTrap();
		break;
	case kIntroduction:
	case kMainOpening:
		if (right)
			_skip = kSkipSequence;
		else if (_phase == kMainOpening && _renderer->appearing() && _skip == kNoSkip)
			_skip = kFinishEffect;
		break;
	case kMap:
		returnFromMap();
		break;
	default:
		handleMouseClick(position);
		break;
	}
}

void PerseeGame::handleKey(const Common::KeyState &key, bool repeat) {
	// Ignore key repeats carried over from a dissolve.
	if (repeat && (_phase == kPicture || _phase == kTextReveal ||
	    (_phase == kText && isCommandKey(key.keycode))))
		return;
	if (_skipKey != Common::KEYCODE_INVALID && key.keycode == _skipKey) {
		if (repeat)
			return;
		_skipKey = Common::KEYCODE_INVALID;
	}
	if (key.keycode == Common::KEYCODE_F5 && !(key.flags & Common::KBD_SHIFT)) {
		return;
	}
	if (inOpening()) {
		handleOpeningKey(key.keycode, repeat);
		return;
	}
	if (awaitingAnswer()) {
		handleQuestionKey(key);
		return;
	}

	switch (_phase) {
	case kTextReveal:
		// Finish on the next tick to consume the entire skip event batch.
		if (key.keycode == Common::KEYCODE_ESCAPE || key.keycode == Common::KEYCODE_RETURN ||
		    key.keycode == Common::KEYCODE_KP_ENTER || key.keycode == Common::KEYCODE_TAB)
			_textRevealTick = Pacing::kFirstTextRevealTicks;
		break;
	case kEnding:
		if (isWaitKey(key))
			_endingExitRequested = true;
		break;
	case kGirlTrap:
		if (isWaitKey(key)) {
			leaveTrap();
		}
		break;
	case kMap:
		if (key.keycode == Common::KEYCODE_ESCAPE)
			returnFromMap();
		break;
	case kPicture:
		if (key.keycode == Common::KEYCODE_ESCAPE || key.keycode == Common::KEYCODE_RETURN)
			closePicture();
		break;
	case kText:
		editCommand(key);
		break;
	default:
		break;
	}
}

void PerseeGame::handleOpeningKey(Common::KeyCode key, bool repeat) {
	if (repeat || _skip != kNoSkip)
		return;
	if (key == Common::KEYCODE_ESCAPE)
		_skip = kSkipSequence;
	else if (key == Common::KEYCODE_SPACE && _renderer->appearing())
		_skip = kFinishEffect;
	if (_skip != kNoSkip)
		_skipKey = key;
}

void PerseeGame::editCommand(const Common::KeyState &key) {
	// Support frontends without the game keymap.
	switch (key.keycode) {
	case Common::KEYCODE_F1: handleAction(kActionExits); return;
	case Common::KEYCODE_F2: handleAction(kActionLook); return;
	case Common::KEYCODE_F3: handleAction(kActionScore); return;
	case Common::KEYCODE_F4:
	case Common::KEYCODE_HELP: handleAction(kActionAthena); return;
	case Common::KEYCODE_UNDO: handleAction(kActionRepeat); return;
	case Common::KEYCODE_BACKSPACE:
		if (!_input.empty()) {
			_input.deleteLastChar();
			_renderer->window().backspace();
			_dirty = true;
		}
		return;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER: {
		const Common::String command = _input;
		submit(command, false);
		return;
	}
	default: break;
	}
	byte glyph = 0;
	const bool ascii = key.ascii >= 32 && key.ascii <= 122;
	if ((ascii || (_resources.program().usesGermanInput() && textGlyph(key.ascii, glyph))) && _input.size() < 4096) {
		if (ascii)
			glyph = static_cast<byte>(key.ascii);
		_input += static_cast<char>(glyph);
		_renderer->window().setInk(3);
		_renderer->window().put(glyph);
		_dirty = true;
	}
}

void PerseeGame::stop() {
	_phase = kStopped;
	_music.stop();
	_renderer->stopFlash();
	_renderer->hideSprites();
	_cursor.show(false);
	Common::Event event;
	event.type = Common::EVENT_RETURN_TO_LAUNCHER;
	g_system->getEventManager()->pushEvent(event);
}

} // namespace Persee

} // namespace Stos
