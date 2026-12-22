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

#include "common/debug.h"
#include "common/translation.h"
#include "common/util.h"
#include "gui/message.h"

#include "stos/persee/renderer.h"

namespace Stos {

namespace Persee {

void PerseeGame::text(const Common::String &value, bool newline, byte ink) {
	_renderer->window().setInk(ink);
	_renderer->window().write(value, newline);
}

void PerseeGame::blank(uint count) {
	_renderer->window().setInk(2);
	for (uint i = 0; i < count; ++i)
		_renderer->window().newline();
}

void PerseeGame::print(Phrase phrase, uint ordinal, bool newline) {
	text(_resources.program().word(phrase, ordinal), newline);
}

bool PerseeGame::exact(const Common::String &command, Phrase phrase, uint ordinal) {
	const Common::String operand = _resources.program().word(phrase, ordinal);
	return !operand.empty() && command == operand;
}

bool PerseeGame::has(const Common::String &command, Phrase phrase, uint ordinal) {
	return _parser.has(command, _resources.program().word(phrase, ordinal));
}

bool PerseeGame::hasAny(const Common::String &command, Phrase phrase, uint count, uint first) {
	for (uint i = 0; i < count; ++i) {
		if (has(command, phrase, first + i))
			return true;
	}
	return false;
}

bool PerseeGame::hasAffirmative(const Common::String &word, Phrase phrase, uint count) {
	// Each list of alternatives is followed by its own negation operand.
	return hasAny(word, phrase, count) && !has(word, phrase, count);
}

void PerseeGame::invalidDestination(int32 destination) {
	debug(1, "Persée: cannot enter scene %d", destination);
	GUI::MessageDialog dialog(_("You can't do that here."));
	dialog.runModal();
	_dirty = true;
	if (_view == kPictureView) {
		_pictureMoved = true;
		_phase = kPicture;
	} else {
		_renderer->window().newline();
		prompt();
	}
}

void PerseeGame::endReply() {
	blank();
	prompt();
}

void PerseeGame::death(bool zeus) {
	// In picture mode the question overlays the last location.
	if (_view == kTextView) {
		blank(2);
		text(_resources.program().word(kTryAgain), false, 3);
	}

	// The lightning scene starts the death tune twice.
	for (int i = 0; i < (zeus ? 2 : 1); ++i) {
		_music.play();
		_music.setTranspose(-30);
		_music.setTempo(4);
	}
	_phase = kDeathQuestion;
	_dirty = true;
	updateCursor();
	answerFromMacro();
}

void PerseeGame::enterScene(int32 id, EntryPurpose purpose) {
	// Picture travel checks water on entry. Text checks on the next command.
	if (purpose == kPictureEntry && id == 1800 && !_state.water)
		id = 1700;

	const Scene *scene = _resources.program().scene(id);
	if (id && !scene) {
		invalidDestination(id);
		return;
	}
	if (scene) {
		_state.scene = id;
		if (scene->type == 'D')
			_state.selectedPicture = scene->picture;
		if ((purpose == kScoredTextEntry || purpose == kAthenaEntry) && id >= 100)
			_state.score = id;
	}

	if (scene && purpose == kPictureEntry) {
		if (scene->type == '+') {
			death();
			return;
		}
		if (scene->type != '*') {
			showScene(true);
			return;
		}
		// Victory always tells the ending in the book.
		_renderer->window().clear();
		_renderer->enterText(false);
		_view = kTextView;
	}

	// Even a blocked exit can be followed by a delayed forest reply.
	if (scene)
		_state.textScene = id;
	_state.textDestination = id;
	if (purpose == kForestEntry) {
		_phase = kForestWait;
		_delay = 100;
	} else if (purpose == kAthenaEntry) {
		_renderer->showPicture(_resources.athenaPicture());
		_view = kSequenceView;
		_cursor.show(false);
		_renderer->startFlash(Renderer::kAthenaFlash);
		_phase = kAthenaWait;
		_delay = 100;
		_dirty = false;
	} else {
		describeScene(scene);
	}
}

void PerseeGame::describeScene(const Scene *destination) {
	if (!destination) {
		text(_resources.program().word(kMissingExit), true, 3);
		endReply();
		return;
	}

	const Scene &scene = *destination;
	blank(2);
	for (uint i = 0; i < scene.text.size(); ++i)
		text(scene.text[i]);
	blank();

	if (scene.type == '+') {
		blank();
		death();
		return;
	}
	if (scene.type == '*') {
		_cursor.show(false);
		_phase = kVictoryWait;
		_delay = 600;
		_dirty = true;
		return;
	}

	// Only scenes with a reply table can have an extra item description.
	if (!scene.replies.empty()) {
		if (scene.id == 2050 && !_state.flowers) {
			_renderer->window().cursorUp();
			print(kWildFlowers, 0);
			blank();
		}
		if (scene.id == 695 && !_state.goat) {
			_renderer->window().cursorUp();
			print(kGoatHere, 0);
			blank();
		}
	}
	prompt();
}

void PerseeGame::navigate(uint direction) {
	const Scene *scene = _resources.program().scene(_state.scene);
	if (!scene || scene->type != 'D' || direction >= 4) {
		invalidDestination(_state.scene);
		return;
	}
	// Clicking a direction scores the current location, even for a blocked exit.
	if (_state.scene >= 100)
		_state.score = _state.scene;
	if (scene->exits[direction]) {
		_pictureMoved = true;
		enterScene(scene->exits[direction], kPictureEntry);
	} else {
		_renderer->startFlash(Renderer::kBlockedFlash);
		_phase = kBlockedWait;
		_delay = 20;
		_dirty = false;
	}
}

void PerseeGame::leaveTrap() {
	_music.resume();
	blank();
	print(kLeaveTrap, 1, false);
	enterScene(1600, kScoredTextEntry);
}

void PerseeGame::submit(const Common::String &input, bool echo, bool newlineEcho) {
	if (_phase != kText)
		return;
	if (echo) {
		// Shortcuts leave typed letters on screen.
		text(input, newlineEcho, 3);
	}
	_input.clear();
	_questionMacro.clear();
	_dirty = true;

	const Scene *scene = _resources.program().scene(_state.textScene);
	if (!scene || scene->type != 'D') {
		invalidDestination(_state.textScene);
		return;
	}
	const ParsedCommand command = _parser.parse(input);
	_state.lastCommand = command.submitted;
	_state.scene = _state.textScene;
	runCommand(command, *scene);
}

void PerseeGame::runCommand(const ParsedCommand &command, const Scene &scene) {
	// Global commands bypass even the drowning counter. Quest changes such as
	// drinking water or taking flowers can still lead to an ordinary reply.
	const Common::String &word = command.normalized;
	if (globalCommand(word, scene))
		return;
	if (checkPassage(word))
		return;
	updateTravelFlags(word);
	if (interact(word))
		return;
	if (command.direction >= 0) {
		travel(command, scene);
		return;
	}
	if (interceptReply(word))
		return;
	if (!has(word, kFollowGirl, 2) && localReply(word, scene))
		return;
	if (!generic(word, scene))
		fallback(word, scene);
}

void PerseeGame::listExits(const Scene &scene) {
	static const Phrase diagonals[] = {kExitNE, kExitSW, kExitSE, kExitNW};
	blank(2);
	if (!scene.exits[0] && !scene.exits[1] && !scene.exits[2] && !scene.exits[3]) {
		print(kNoExits, 0);
		blank();
		return;
	}

	const Common::Array<Common::String> &words = _resources.program().vocabulary();
	for (uint i = 0; i < ARRAYSIZE(scene.exits); ++i) {
		if (scene.exits[i])
			text(words[i] + _resources.program().word(kExitSeparator), false);
	}
	blank();
	for (uint i = 0; i < ARRAYSIZE(diagonals); ++i) {
		if (scene.exits[i])
			print(diagonals[i], 0, false);
	}
	blank();
}

bool PerseeGame::globalCommand(const Common::String &word, const Scene &scene) {
	// The vocabulary starts with the four compass directions.
	enum { kExits = 4, kSave, kLoad, kScore };
	const Common::Array<Common::String> &words = _resources.program().vocabulary();
	if (word == words[kLoad]) {
		runFileCommand(false);
		return true;
	} else if (word == words[kSave]) {
		runFileCommand(true);
		return true;
	} else if (exact(word, kResumeSong)) {
		_music.resume();
	} else if (exact(word, kSilence)) {
		_music.freeze();
	} else if (word == words[kExits]) {
		listExits(scene);
	} else if (word == words[kScore]) {
		_state.textDestination = scene.id;
		blank(2);
		_renderer->window().setUnderline(true);
		const Common::String score = Common::String::format("% ld", static_cast<long>(_state.score / 100 - 1));
		text(_resources.program().word(kScoreText, 0) + score + _resources.program().word(kScoreText, 1));
		_renderer->window().setUnderline(false);
	} else {
		const bool people = exact(word, kPeople, 0) || exact(word, kPeople, 1);
		if (!people && !exact(word, kInventory, 0) && !exact(word, kInventory, 1))
			return false;
		_state.textDestination = scene.id;
		_state.panelScene = scene.id;
		_state.inventoryPanel = !people;
		_renderer->updatePortraits(_state);
	}
	endReply();
	return true;
}

bool PerseeGame::checkPassage(const Common::String &word) {
	switch (_state.textScene) {
	case 98:
		if (_state.drowning < 0x7fffffff)
			++_state.drowning;
		if (_state.drowning == 3) {
			enterScene(94, kTextEntry);
			return true;
		}
		break;
	case 799:
		if (hasAffirmative(word, kSpring, 3)) {
			_state.water = 1;
			blank(2);
			print(kSpring, 4);
			blank();
		}
		break;
	case 793:
		if (_state.goat == 1 && has(word, kSpring, 5)) {
			_state.athena = 0;
			_state.goat = -1;
			enterScene(794, kTextEntry);
			return true;
		}
		break;
	case 1000:
		_state.arata = 1;
		break;
	case 800:
		if (_state.arata == 1 && (has(word, kGuard, 0) || exact(word, kGuard, 1))) {
			blank(2);
			print(kGuard, 2);
			print(kGuard, 3);
			enterScene(800, kTextEntry);
			return true;
		}
		break;
	case 777:
		if (_state.house == 1 && !has(word, kVisitHouse, 6) && (exact(word, kVisitHouse) || hasAny(word, kVisitHouse, 5, 1))) {
			enterScene(786, kTextEntry);
			return true;
		}
		break;
	case 1800:
		if (!_state.water) {
			enterScene(1700, kTextEntry);
			return true;
		}
		break;
	case 795:
		if (!_state.rock && !has(word, kClimbPath, 3) && (exact(word, kClimbPath) || hasAny(word, kClimbPath, 2, 1))) {
			enterScene(799, kTextEntry);
			return true;
		}
		break;
	}
	return false;
}

void PerseeGame::updateTravelFlags(const Common::String &word) {
	const int32 scene = _state.textScene;
	if ((scene == 797 || scene == 960) && hasAffirmative(word, kLever, 2))
		_state.rock = 0;
	if ((scene == 2800 && (has(word, kFly, 0) || exact(word, kFly, 1))) ||
	    (scene == 2600 && has(word, kFly, 2)) || (scene == 2650 && has(word, kFly, 3)))
		_state.flight = 1;
	if (scene == 5500 && has(word, kRidePegasus))
		_state.flight = 2;
	if ((scene == 778 || scene == 779 || scene == 787 || scene == 788) && hasAny(word, kBreakDoor, 3))
		_state.house = 1;
}

bool PerseeGame::interact(const Common::String &word) {
	const int32 scene = _state.textScene;
	if (exact(word, kWait)) {
		blank(2);
		print(kWait, 1, false);
		_phase = kWaitMessage;
		_delay = 150;
		return true;
	}
	if (has(word, kEat)) {
		blank(2);
		print(kEat, 1);
		blank();
		endReply();
		return true;
	}

	if (scene == 2050 && !_state.flowers) {
		if (hasAny(word, kTakeFlowers, 2)) {
			_state.flowers = 1;
			blank(2);
			print(kTakeFlowers, 2);
		} else if (exact(word, kSeeFlowers, 0) || exact(word, kSeeFlowers, 1)) {
			blank(2);
			print(kSeeFlowers, 2);
			blank();
			enterScene(_state.textDestination, kTextEntry);
			return true;
		}
	} else if (scene == 2100 && !_state.flowers) {
		blank();
		enterScene(2050, kTextEntry);
		return true;
	}

	if (scene == 695 && !_state.goat && hasAffirmative(word, kTakeGoat, 2)) {
		_state.goat = 1;
		blank(2);
		print(kTakeGoat, 3);
		enterScene(scene, kTextEntry);
		return true;
	}

	if (scene == 100 || scene == 200)
		return inspectForest(word);
	return false;
}

bool PerseeGame::inspectForest(const Common::String &word) {
	if (hasAny(word, kSeeWoman, 6)) {
		blank(2);
		print(kSeeWoman, 6);
	} else if (_state.textScene == 100 && hasAny(word, kSeeGirl, 2)) {
		blank(2);
		print(kSeeGirl, 2);
		print(kSeeGirl, 3);
	} else if (_state.textScene == 100 && hasAny(word, kSeeApple, 2)) {
		blank(2);
		print(kSeeApple, 2);
	} else {
		return false;
	}

	enterScene(_state.textDestination, kForestEntry);
	return true;
}

void PerseeGame::travel(const ParsedCommand &command, const Scene &scene) {
	const int32 destination = scene.exits[command.direction];
	if (destination) {
		enterScene(destination, kScoredTextEntry);
		return;
	}

	// A blocked exit clears the destination but keeps the scene's replies.
	_state.textDestination = 0;
	blank(2);
	const Phrase phrase = static_cast<Phrase>(kTravelNorth + command.direction);
	text(_resources.program().word(phrase, 2) + command.directionText + _resources.program().word(phrase, 3));
	endReply();
}

bool PerseeGame::interceptReply(const Common::String &word) {
	if (exact(word, kAskDirection, 0) || exact(word, kAskDirection, 1) || exact(word, kAskDirection, 2)) {
		blank(2);
		print(kAskDirection, 4);
		endReply();
		return true;
	}
	if (exact(word, kRestart, 0) || exact(word, kRestart, 1)) {
		blank(2);
		print(kRestart, 3, false);
		_phase = kRestartQuestion;
		answerFromMacro();
		return true;
	}

	// Mirror and head checks precede local replies, even on negated commands.
	const int32 scene = _state.textScene;
	if (scene == 4300 && has(word, kTakeMirror))
		_state.mirror = 1;
	if (scene == 5000 && !_state.mirror) {
		enterScene(5300, kScoredTextEntry);
		return true;
	}
	if (scene >= 5500 && has(word, kLookAtHead, 0) && has(word, kLookAtHead, 1) && !has(word, kLookAtHead, 2) && !has(word, kLookAtHead, 3)) {
		enterScene(5100, kScoredTextEntry);
		return true;
	}

	if (scene == 100 && (exact(word, kFollowGirl, 0) || exact(word, kFollowGirl, 1))) {
		_renderer->window().clear();
		blank();
		print(Persee::kGirlTrap, 0);
		blank();
		print(Persee::kGirlTrap, 1);
		for (uint i = 2; i <= 5; ++i)
			print(Persee::kGirlTrap, i);
		_music.freeze();
		_phase = kGirlTrap;
		return true;
	}
	return false;
}

bool PerseeGame::localReply(const Common::String &word, const Scene &scene) {
	for (uint i = 0; i < scene.replies.size(); ++i) {
		const Reply &reply = scene.replies[i];
		if (!_parser.has(word, reply.pattern))
			continue;

		if (reply.pattern == _resources.program().word(kAthenaLimit, 0)) {
			if (_state.athena < 0x7fffffff)
				++_state.athena;
			if (_state.athena > 3) {
				blank(2);
				print(kAthenaLimit, 1);
				blank();
				enterScene(_state.textDestination, kScoredTextEntry);
				return true;
			}
		}
		const bool athena = reply.pattern == _resources.program().word(kAthenaVisit);
		enterScene(reply.destination, athena ? kAthenaEntry : kScoredTextEntry);
		return true;
	}
	return false;
}

void PerseeGame::fallback(const Common::String &word, const Scene &scene) {
	const int32 destination = _state.textDestination;
	if ((destination == 100 || destination == 200 || destination == 2100 || destination == 1020 || destination == 800) &&
	    hasAny(word, kGreet, 3)) {
		blank(2);
		print(kGreet, 3);
		enterScene(scene.id, kScoredTextEntry);
		return;
	}
	enterScene(scene.fallback, kScoredTextEntry);
}

bool PerseeGame::generic(const Common::String &word, const Scene &scene) {
	if (hasAffirmative(word, kZeus, 6)) {
		blank(2);
		for (uint i = 7; i <= 9; ++i)
			print(kZeus, i);
		death(true);
		return true;
	}
	if (hasAny(word, kExamine, 2) || exact(word, kExamine, 2)) {
		blank(2);
		look(scene);
		return true;
	}
	if (has(word, kCallAthena)) {
		blank(2);
		print(kCallAthena, 1);
		endReply();
		return true;
	}
	if (_state.textScene > 4300 && _state.mirror == 1 && has(word, kDropMirror)) {
		blank();
		print(kDropMirror, 1);
		_state.mirror = 0;
		enterScene(_state.textDestination, kScoredTextEntry);
		return true;
	}
	if (_state.textScene > 2500 && has(word, kThrow)) {
		invalidDestination(5930);
		return true;
	}
	return false;
}

void PerseeGame::look(const Scene &scene) {
	const int32 id = scene.id;
	if (id >= 5000 && id <= 5500) {
		enterScene(5100, kTextEntry);
		return;
	}
	if (id == 6400) {
		invalidDestination(6500);
		return;
	}

	const bool insideHouse = _state.house && ((id >= 778 && id <= 779) || (id >= 787 && id <= 789));
	const bool blocked = id == 2900 && !_state.textDestination;
	if (id == 2050 && _state.flowers)
		text(scene.description.substr(0, scene.description.find('\n')));
	else if (!insideHouse && !blocked && !scene.description.empty())
		text(scene.description, false);

	if (!_state.textDestination)
		_state.textDestination = _state.textScene;
	endReply();
}

} // namespace Persee

} // namespace Stos
