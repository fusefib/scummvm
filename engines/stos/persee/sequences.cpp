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

#include "stos/persee/pacing.h"
#include "stos/presenter.h"
#include "stos/persee/renderer.h"

namespace Stos {

namespace Persee {

void PerseeGame::startTitle() {
	_phase = kTitle;
	_view = kSequenceView;
	_renderer->showPicture(_resources.introPicture(Resources::kTitle), Pacing::kTitleAppear, Renderer::kTitleDissolve);
	_cursor.show(false);
}

// Apply skips once per event batch before enabling destination controls.
void PerseeGame::tickSequence() {
	const SkipRequest skip = _skip;
	_skip = kNoSkip;
	if (skip == kSkipSequence) {
		if (_phase == kMainOpening) {
			_renderer->showPicture(_resources.picture(_state.selectedPicture));
			showFirstPicture();
		} else {
			startMain();
		}
		return;
	}

	if (_renderer->appearing()) {
		_renderer->advanceAppear(skip == kFinishEffect || _titleChoice != 0);
		if (!_renderer->appearing())
			finishAppear();
		if (!_titleChoice)
			return;
	}

	if (_phase == kTitle) {
		if (_titleChoice == 2)
			startMain();
		else if (_titleChoice)
			startIntroduction();
	} else if (_phase == kIntroduction) {
		tickIntroduction();
	} else {
		tickMainOpening();
	}
}

void PerseeGame::finishAppear() {
	if (_phase == kTitle)
		_renderer->startFlash(Renderer::kTitleFlash);
	else if (_phase == kIntroduction)
		startBoat();
	else if (_openingStage == kOpeningP1)
		showFirstPicture();
}

void PerseeGame::startBoat() {
	if (!_resources.boatSprites.image(24)) {
		startMain();
		return;
	}
	_renderer->startFlash(Renderer::kBoatFlash);
	_introFrame = 0;
	_introStage = kBoatArrival;
	_renderer->drawBoat(0, false);
}

void PerseeGame::startIntroduction() {
	_phase = kIntroduction;
	_introStage = kTitleWait;
	_delay = 50;
	_titleChoice = 0;
	_introCharacter = _introFrame = 0;
	_view = kSequenceView;
	_dirty = false;
}

void PerseeGame::tickNarration() {
	const Common::String &text = _resources.introNarration();
	if (_introCharacter < text.size()) {
		_renderer->introWindow().put(static_cast<byte>(text[_introCharacter++]));
		_renderer->renderIntroText(_introCharacter == 1);
		_delay = 2;
	} else {
		_renderer->introWindow().newline();
		_renderer->renderIntroText();
		_introStage = kNarrationEnd;
		_delay = 100;
	}
}

void PerseeGame::tickWalk() {
	if (++_introFrame > 11) {
		_introFrame = 8;
		--_introCoordinate;
	}
	if (_introCoordinate >= 80) {
		_renderer->setSprite(1, _introCoordinate, 56, _introFrame);
		_delay = 6;
	} else {
		_renderer->setSprite(1, 80, 56, 11);
		_introCoordinate = -20;
		_renderer->setSprite(2, 85, _introCoordinate, 18);
		_introStage = kRise;
		_delay = 4;
	}
}

void PerseeGame::tickIntroduction() {
	if (_delay && --_delay)
		return;
	switch (_introStage) {
	case kTitleWait:
		_renderer->stopFlash();
		_renderer->showPicture(_resources.introPicture(Resources::kMyth));
		_introStage = kMythPicture;
		_delay = 100;
		break;
	case kMythPicture:
		_renderer->showPicture(_resources.introPicture(Resources::kBard));
		_renderer->introWindow().clear();
		_introStage = kNarrationWait;
		_delay = 20;
		break;
	case kNarrationWait:
		if (!selectMusic(_resources.introMusic)) {
			startMain();
			return;
		}
		_music.play();
		_music.setTempo(18);
		_music.setTranspose(0);
		_introStage = kNarration;
		_introCharacter = 0;
		break;
	case kNarration:
		tickNarration();
		break;
	case kNarrationEnd:
		_renderer->showPicture(_resources.introPicture(Resources::kBoat), Pacing::kBoatAppear);
		break;
	case kBoatArrival:
		if (_renderer->drawBoat(++_introFrame, false)) {
			_introStage = kBoatWait;
			_delay = 400;
		}
		break;
	case kBoatWait:
		_introCoordinate = 94;
		_introFrame = 8;
		_renderer->setSprite(1, _introCoordinate, 56, _introFrame);
		_introStage = kWalk;
		_delay = 6;
		break;
	case kWalk:
		tickWalk();
		break;
	case kRise:
		if (++_introCoordinate <= 20) {
			_renderer->setSprite(2, 85, _introCoordinate, 18);
		} else {
			_introCoordinate = 85;
			_renderer->setSprite(2, _introCoordinate, 20, 18);
			_introStage = kStepLeft;
		}
		_delay = 4;
		break;
	case kStepLeft:
		if (--_introCoordinate >= 72) {
			_renderer->setSprite(2, _introCoordinate, 20, 18);
		} else {
			_introCoordinate = 20;
			_renderer->setSprite(2, 72, _introCoordinate, 12);
			_introStage = kDescend;
		}
		_delay = 4;
		break;
	case kDescend:
		if (++_introCoordinate <= 56) {
			_renderer->setSprite(2, 72, _introCoordinate, 12);
			_delay = 4;
		} else {
			_renderer->setSprite(1, 80, 56, 11);
			_introStage = kPoseWait;
			_delay = 25;
		}
		break;
	case kPoseWait:
		_renderer->setSprite(2, 72, 56, 15);
		_renderer->setSprite(1, 80, 56, 13);
		_introStage = kLiftWait;
		_delay = 20;
		break;
	case kLiftWait:
		_introCoordinate = 56;
		_renderer->setSprite(2, 72, _introCoordinate, 15);
		_introStage = kAscend;
		_delay = 4;
		break;
	case kAscend:
		if (--_introCoordinate >= -16) {
			_renderer->setSprite(2, 72, _introCoordinate, 15);
			_delay = 4;
		} else {
			_introFrame = 0;
			_introStage = kBoatDeparture;
		}
		break;
	case kBoatDeparture:
		if (_renderer->drawBoat(++_introFrame, true)) {
			_renderer->stopFlash();
			_introStage = kBeachWait;
			_delay = 180;
		}
		break;
	case kBeachWait:
		_renderer->hideSprites();
		_introStage = kIntroLastWait;
		_delay = 5;
		break;
	case kIntroLastWait:
		_renderer->showPicture(_resources.introPicture(Resources::kLast));
		_introStage = kIntroHandoff;
		_delay = Pacing::kIntroHandoffHold;
		break;
	case kIntroHandoff:
		startMain();
		break;
	}
}

void PerseeGame::startMain() {
	_state.reset();
	_input.clear();
	_questionMacro.clear();
	_titleChoice = 0;
	_mouseShape = -1;
	_initialPicture = true;
	_pictureMoved = false;
	_renderer->resetBook();
	_renderer->stopFlash();
	if (!selectMusic(_resources.mainMusic)) {
		stop();
		return;
	}
	_cursor.show(false);
	_view = kSequenceView;
	_phase = kMainOpening;
	_renderer->showPicture(_resources.picture(kPictureP0));
	_openingStage = kOpeningP0Before;
	_delay = Pacing::kOpeningPictureHold;
	_dirty = false;
}

void PerseeGame::tickMainOpening() {
	if (_delay && --_delay)
		return;
	switch (_openingStage) {
	case kOpeningP0Before:
		_renderer->showPicture(_resources.picture(kPictureA), Pacing::kAthenaAppear, Renderer::kAthenaDissolve);
		_openingStage = kOpeningAthena;
		_delay = 50;
		break;
	case kOpeningAthena:
		_renderer->showPicture(_resources.picture(kPictureP0), Pacing::kForestAppear);
		_openingStage = kOpeningP0After;
		_delay = Pacing::kOpeningPictureHold;
		break;
	case kOpeningP0After:
		_openingStage = kOpeningP1;
		_renderer->showPicture(_resources.picture(_state.selectedPicture), Pacing::kFirstPictureAppear);
		break;
	case kOpeningP1:
		break;
	}
}

void PerseeGame::showFirstPicture() {
	_state.selectedPicture = _resources.program().scene(_state.scene)->picture;
	commitPicture();
	_delay = 0;
	_music.play();
	_music.setTempo(28);
	_music.setTranspose(0);
	_view = kPictureView;
	_phase = kPicture;
	warpMouse(Common::Point(163, 175));
	updateCursor();
	_dirty = false;
}

void PerseeGame::startEndingMusic() {
	// F.PRO starts the tune both before and after TEMPO and TRANSPOSE.
	_music.play();
	_music.setTempo(10);
	_music.setTranspose(-5);
	_music.play();
	_endingIndex = 0;
}

void PerseeGame::tickEnding() {
	if (_delay && --_delay)
		return;
	if (_phase == kEndingLead) {
		_endingExitRequested = false;
		_questionMacro.clear();
		if (!selectMusic(_resources.endingMusic)) {
			stop();
			return;
		}
		startEndingMusic();
		_phase = kEnding;
	} else if (_endingExitRequested) {
		// A key takes effect only after the current picture has finished.
		stop();
		return;
	} else if (++_endingIndex >= _resources.endingPictures().size()) {
		_music.stop();
		startEndingMusic();
	}
	_music.setTempo(10 + _endingIndex);
	_renderer->showPicture(_resources.picture(_resources.endingPictures()[_endingIndex]));
	_delay = 200;
	_view = kSequenceView;
	_dirty = false;
}

} // namespace Persee

} // namespace Stos
