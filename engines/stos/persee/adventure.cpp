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

const Scene *PerseeGame::selectTextScene(int32 id) {
	const Scene *scene = _resources.program().scene(id);
	if (id && !scene) {
		invalidDestination(id);
		return nullptr;
	}
	if (scene) {
		_state.scene = _state.textScene = id;
		if (scene->type == Scene::kLocation)
			_state.selectedPicture = scene->picture;
	}
	_state.textDestination = id;
	return scene;
}

void PerseeGame::enterScene(int32 id) {
	const Scene *scene = selectTextScene(id);
	if (scene || !id)
		describeScene(scene);
}

void PerseeGame::followReply(int32 id, bool athena) {
	const Scene *scene = selectTextScene(id);
	if (id && !scene)
		return;
	if (id >= kForest)
		_state.scoredScene = id;

	if (!athena) {
		describeScene(scene);
		return;
	}

	_renderer->showPicture(_resources.athenaPicture());
	_view = kSequenceView;
	_cursor.show(false);
	_renderer->startFlash(Renderer::kAthenaFlash);
	_phase = kAthenaWait;
	_delay = 100;
	_dirty = false;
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

	if (scene.type == Scene::kDeath) {
		blank();
		death();
		return;
	}
	if (scene.type == Scene::kVictory) {
		_cursor.show(false);
		_phase = kVictoryWait;
		_delay = 600;
		_dirty = true;
		return;
	}

	if (!scene.replies.empty()) {
		if (scene.id == kBehindWall && !_state.pickedFlowers) {
			_renderer->window().cursorUp();
			print(kWildFlowers, 0);
			blank();
		}
		if (scene.id == kPlateau && _state.goat == kGoatOnPlateau) {
			_renderer->window().cursorUp();
			print(kGoatHere, 0);
			blank();
		}
	}
	prompt();
}

void PerseeGame::navigate(uint direction) {
	const Scene *scene = _resources.program().scene(_state.scene);
	if (!scene || scene->type != Scene::kLocation || direction >= 4) {
		invalidDestination(_state.scene);
		return;
	}
	// Blocked exits still score the current location.
	if (_state.scene >= kForest)
		_state.scoredScene = _state.scene;
	if (scene->exits[direction]) {
		_pictureMoved = true;
		enterPictureScene(scene->exits[direction]);
	} else {
		// Declining Quit in this event batch may still need a clean scene.
		_renderer->startFlash(Renderer::kBlockedFlash);
		_phase = kBlockedWait;
		_delay = 20;
	}
}

void PerseeGame::enterPictureScene(int32 id) {
	// In the book the desert turns us back only on the next command.
	if (id == kDesertCrossing && !_state.drankFromSpring)
		id = kDesertEntrance;

	const Scene *scene = _resources.program().scene(id);
	if (!scene) {
		invalidDestination(id);
		return;
	}

	_state.scene = id;
	switch (scene->type) {
	case Scene::kLocation:
		_state.selectedPicture = scene->picture;
		showScene(true);
		break;
	case Scene::kDeath:
		death();
		break;
	case Scene::kVictory:
		_renderer->window().clear();
		_renderer->enterText(false);
		_view = kTextView;
		_state.textScene = _state.textDestination = id;
		describeScene(scene);
		break;
	}
}

void PerseeGame::followGirl() {
	_renderer->window().clear();
	blank();
	print(Persee::kGirlTrap, 0);
	blank();
	for (uint i = 1; i <= 5; ++i)
		print(Persee::kGirlTrap, i);
	_music.freeze();
	_phase = kGirlTrap;
}

void PerseeGame::leaveTrap() {
	_music.resume();
	blank();
	print(kLeaveTrap, 1, false);
	followReply(kHilltop);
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
	if (!scene || scene->type != Scene::kLocation) {
		invalidDestination(_state.textScene);
		return;
	}
	const ParsedCommand command = _parser.parse(input);
	_state.lastCommand = command.submitted;
	_state.scene = _state.textScene;
	runCommand(command, *scene);
}

void PerseeGame::runCommand(const ParsedCommand &command, const Scene &scene) {
	const Common::String &word = command.normalized;
	if (globalCommand(word, scene))
		return;

	// Global commands don't count towards being washed ashore.
	if (checkLocation(word) || interact(word))
		return;
	if (command.direction >= 0) {
		travel(command, scene);
		return;
	}

	if (_parser.exact(word, kAskDirection, 0) || _parser.exact(word, kAskDirection, 1) ||
	    _parser.exact(word, kAskDirection, 2)) {
		blank(2);
		print(kAskDirection, 4);
		endReply();
		return;
	}
	if (_parser.exact(word, kRestart, 0) || _parser.exact(word, kRestart, 1)) {
		blank(2);
		print(kRestart, 3, false);
		_phase = kRestartQuestion;
		answerFromMacro();
		return;
	}

	if (confrontMedusa(word))
		return;
	if (scene.id == kForest && (_parser.exact(word, kFollowGirl) || _parser.exact(word, kFollowGirl, 1))) {
		followGirl();
		return;
	}
	if (localReply(word, scene))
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
	enum { kExits = 4, kSave, kLoad, kScore };
	const Common::Array<Common::String> &words = _resources.program().vocabulary();
	if (word == words[kLoad]) {
		runFileCommand(false);
		return true;
	} else if (word == words[kSave]) {
		runFileCommand(true);
		return true;
	} else if (_parser.exact(word, kResumeSong)) {
		_music.resume();
	} else if (_parser.exact(word, kSilence)) {
		_music.freeze();
	} else if (word == words[kExits]) {
		listExits(scene);
	} else if (word == words[kScore]) {
		_state.textDestination = scene.id;
		blank(2);
		_renderer->window().setUnderline(true);
		const Common::String score = Common::String::format("% ld", static_cast<long>(_state.scoredScene / 100 - 1));
		text(_resources.program().word(kScoreText, 0) + score + _resources.program().word(kScoreText, 1));
		_renderer->window().setUnderline(false);
	} else {
		const bool people = _parser.exact(word, kPeople, 0) || _parser.exact(word, kPeople, 1);
		if (!people && !_parser.exact(word, kInventory, 0) && !_parser.exact(word, kInventory, 1))
			return false;
		_state.textDestination = scene.id;
		_state.panelScene = scene.id;
		_state.inventoryPanel = !people;
		_renderer->updatePortraits(_state);
	}
	endReply();
	return true;
}

bool PerseeGame::checkLocation(const Common::String &word) {
	switch (_state.textScene) {
	case kSeaCurrent:
		if (_state.turnsInCurrent < 0x7fffffff)
			++_state.turnsInCurrent;
		if (_state.turnsInCurrent == 3) {
			enterScene(kWashedAshore);
			return true;
		}
		break;

	case kGrove:
		if (_state.brokeDoor && !_parser.has(word, kVisitHouse, 6) &&
		    (_parser.exact(word, kVisitHouse) || _parser.hasAny(word, kVisitHouse, 5, 1))) {
			enterScene(kEmptyHouse);
			return true;
		}
		break;
	case kHouseDoor:
	case kLockedDoor:
	case kKeyInLock:
	case kStuckDoor:
		if (_parser.hasAny(word, kBreakDoor, 3))
			_state.brokeDoor = true;
		break;

	case kHermesTemple:
		if (_state.goat == kGoatCarried && _parser.has(word, kSacrificeGoat)) {
			_state.athenaCalls = 0;
			_state.goat = kGoatSacrificed;
			enterScene(kHermesPleased);
			return true;
		}
		break;

	case kMountainPath:
		if (!_state.pathBlocked && !_parser.has(word, kClimbPath, 3) &&
		    (_parser.exact(word, kClimbPath) || _parser.hasAny(word, kClimbPath, 2, 1))) {
			enterScene(kSpringWater);
			return true;
		}
		break;
	case kBoulder:
	case kMoveBoulder:
		if (_parser.hasAffirmative(word, kLever, 2))
			_state.pathBlocked = false;
		break;
	case kSpringWater:
		if (_parser.hasAffirmative(word, kSpring, 3)) {
			_state.drankFromSpring = true;
			blank(2);
			print(kSpring, 4);
			blank();
		}
		break;

	case kGuardAtDoor:
		if (_state.metAratavaros && (_parser.has(word, kGuard) || _parser.exact(word, kGuard, 1))) {
			blank(2);
			print(kGuard, 2);
			print(kGuard, 3);
			enterScene(kGuardAtDoor);
			return true;
		}
		break;
	case kAratavaros:
		_state.metAratavaros = true;
		break;

	case kDesertCrossing:
		if (!_state.drankFromSpring) {
			enterScene(kDesertEntrance);
			return true;
		}
		break;

	case kGraeaePleased:
		if (_parser.has(word, kFlyAfterTrade))
			_state.flight = kWingedSandals;
		break;
	case kGraeaeSilent:
		if (_parser.has(word, kFlyAfterRefusal))
			_state.flight = kWingedSandals;
		break;
	case kGraeaeDirections:
		if (_parser.has(word, kFly) || _parser.exact(word, kFly, 1))
			_state.flight = kWingedSandals;
		break;
	case kGorgonsAwake:
		if (_parser.has(word, kRidePegasus))
			_state.flight = kOnPegasus;
		break;
	}
	return false;
}

bool PerseeGame::interact(const Common::String &word) {
	if (_parser.exact(word, kWait)) {
		blank(2);
		print(kWait, 1, false);
		_phase = kWaitMessage;
		_delay = 150;
		return true;
	}
	if (_parser.has(word, kEat)) {
		blank(2);
		print(kEat, 1);
		blank();
		endReply();
		return true;
	}

	switch (_state.textScene) {
	case kForest:
	case kBlindWoman:
		return inspectForest(word);

	case kPlateau:
		if (_state.goat == kGoatOnPlateau && _parser.hasAffirmative(word, kTakeGoat, 2)) {
			_state.goat = kGoatCarried;
			blank(2);
			print(kTakeGoat, 3);
			enterScene(kPlateau);
			return true;
		}
		break;

	case kBehindWall:
		if (_state.pickedFlowers)
			break;

		// TAKE and CUT grant the flowers. GATHER only advances to the sisters.
		if (_parser.hasAny(word, kTakeFlowers, 2)) {
			_state.pickedFlowers = true;
			blank(2);
			print(kTakeFlowers, 2);
		} else if (_parser.exact(word, kSeeFlowers) || _parser.exact(word, kSeeFlowers, 1)) {
			blank(2);
			print(kSeeFlowers, 2);
			blank();
			enterScene(_state.textDestination);
			return true;
		}
		break;
	case kGraeae:
		if (!_state.pickedFlowers) {
			blank();
			enterScene(kBehindWall);
			return true;
		}
		break;
	}
	return false;
}

bool PerseeGame::inspectForest(const Common::String &word) {
	if (_parser.hasAny(word, kSeeWoman, 6)) {
		blank(2);
		print(kSeeWoman, 6);
	} else if (_state.textScene == kForest && _parser.hasAny(word, kSeeGirl, 2)) {
		blank(2);
		print(kSeeGirl, 2);
		print(kSeeGirl, 3);
	} else if (_state.textScene == kForest && _parser.hasAny(word, kSeeApple, 2)) {
		blank(2);
		print(kSeeApple, 2);
	} else {
		return false;
	}

	selectTextScene(_state.textDestination);
	_phase = kForestWait;
	_delay = 100;
	return true;
}

void PerseeGame::travel(const ParsedCommand &command, const Scene &scene) {
	const int32 destination = scene.exits[command.direction];
	if (destination) {
		followReply(destination);
		return;
	}

	_state.textDestination = 0;
	blank(2);
	const Phrase phrase = static_cast<Phrase>(kTravelNorth + command.direction);
	text(_resources.program().word(phrase, 2) + command.directionText + _resources.program().word(phrase, 3));
	endReply();
}

bool PerseeGame::confrontMedusa(const Common::String &word) {
	const int32 scene = _state.textScene;
	if (scene == kAndromedaMirror && _parser.has(word, kTakeMirror))
		_state.hasMirror = true;
	if (scene == kGorgonIsland && !_state.hasMirror) {
		followReply(kMedusaGaze);
		return true;
	}
	if (scene >= kGorgonsAwake && _parser.has(word, kLookAt) && _parser.has(word, kHead) &&
	    !_parser.hasAny(word, kAvoidLooking, 2)) {
		followReply(kTurnedToStone);
		return true;
	}
	return false;
}

bool PerseeGame::localReply(const Common::String &word, const Scene &scene) {
	if (_parser.has(word, kNegateReply))
		return false;

	for (uint i = 0; i < scene.replies.size(); ++i) {
		const Reply &reply = scene.replies[i];
		if (!word.contains(_resources.program().comparisonKey(reply.pattern)))
			continue;

		if (reply.pattern == _resources.program().word(kAthenaLimit, 0)) {
			if (_state.athenaCalls < 0x7fffffff)
				++_state.athenaCalls;
			if (_state.athenaCalls > 3) {
				blank(2);
				print(kAthenaLimit, 1);
				blank();
				followReply(_state.textDestination);
				return true;
			}
		}
		const bool athena = reply.pattern == _resources.program().word(kAthenaVisit);
		followReply(reply.destination, athena);
		return true;
	}
	return false;
}

void PerseeGame::fallback(const Common::String &word, const Scene &scene) {
	const int32 destination = _state.textDestination;
	if ((destination == kForest || destination == kBlindWoman || destination == kGraeae || destination == kGuardAtDoor) &&
	    _parser.hasAny(word, kGreet, 3)) {
		blank(2);
		print(kGreet, 3);
		followReply(scene.id);
		return;
	}
	followReply(scene.fallback);
}

bool PerseeGame::generic(const Common::String &word, const Scene &scene) {
	if (_parser.hasAffirmative(word, kZeus, 6)) {
		blank(2);
		for (uint i = 7; i <= 9; ++i)
			print(kZeus, i);
		death(true);
		return true;
	}
	if (_parser.hasAny(word, kExamine, 2) || _parser.exact(word, kExamine, 2)) {
		blank(2);
		look(scene);
		return true;
	}
	if (_parser.has(word, kCallAthena)) {
		blank(2);
		print(kCallAthena, 1);
		endReply();
		return true;
	}
	if (_state.textScene > kAndromedaMirror && _state.hasMirror && _parser.has(word, kDropMirror)) {
		blank();
		print(kDropMirror, 1);
		_state.hasMirror = false;
		followReply(_state.textDestination);
		return true;
	}
	if (_state.textScene > kSandalsReceived && _parser.has(word, kThrow)) {
		invalidDestination(5930);
		return true;
	}
	return false;
}

void PerseeGame::look(const Scene &scene) {
	const int32 id = scene.id;
	if (id >= kGorgonIsland && id <= kGorgonsAwake) {
		enterScene(kTurnedToStone);
		return;
	}
	if (id == kSeaMonster) {
		invalidDestination(kSwallowed);
		return;
	}

	const bool insideHouse = _state.brokeDoor && ((id >= kHouseDoor && id <= kLockedDoor) || (id >= kKeyInLock && id <= kStuckKey));
	const bool blocked = id == kFlyingSouth && !_state.textDestination;
	if (id == kBehindWall && _state.pickedFlowers)
		text(scene.description.substr(0, scene.description.find('\n')));
	else if (!insideHouse && !blocked && !scene.description.empty())
		text(scene.description, false);

	if (!_state.textDestination)
		_state.textDestination = _state.textScene;
	endReply();
}

} // namespace Persee

} // namespace Stos
