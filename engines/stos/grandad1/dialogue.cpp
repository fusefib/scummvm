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

#include "stos/grandad1/game.h"

#include "stos/presenter.h"

#include "engines/engine.h"

namespace Stos {

namespace Grandad1 {

struct Conversation {
	TextId prompt;
	TextId replies[3];
};

static const Conversation kConversations[] = {
	{kTextChildAsksForBall, {kTextChildOfferBall, kTextChildRefuseBall, kTextChildAskAboutVest}},
	{kTextLucyAsksForButter, {kTextLucyRefuseButter, kTextLucyGiveButter, kTextLucyMakeOffer}},
	{kTextLucyGreeting, {kTextLucyAskHowSheIs, kTextLucyAskAboutBoil, kTextLucyAskForWater}},
	{kTextNurseComplaint, {kTextNurseInsult, kTextNurseApologize, kTextNurseAskAboutVest}},
	{kTextNurseLeaving, {kTextNurseDismiss, kTextNurseMakeOffer, kTextNurseAskAgain}}
};

void Grandad1Game::conversation(ChoiceKind kind) {
	_panel = kQuestion;
	_choiceCursor = 0;
	_choiceKind = kind;
	_state.selectionIndex = 0;
	say(kConversations[kind - kChoiceChild].prompt);
}

int Grandad1Game::choiceCount() const {
	return _choiceKind == kChoiceEngineSaveConfirm || _choiceKind == kChoiceEngineLoadConfirm ? 2 : 3;
}

Common::String Grandad1Game::choiceText(int index) const {
	if (choiceCount() == 2)
		return index ? "Yes please" : "No thanks";
	return _text.get(kConversations[_choiceKind - kChoiceChild].replies[index]);
}

void Grandad1Game::acceptChoice() {
	// A second press in the same event batch can precede the redraw.
	if (_sceneDirty)
		return;
	_music.playPsgPreset();
	const ChoiceKind kind = _choiceKind;
	const int selected = _choiceCursor;
	_panel = kWalking;
	_choiceKind = kChoiceNone;
	_message.clear();
	if (kind == kChoiceEngineSaveConfirm || kind == kChoiceEngineLoadConfirm) {
		_sceneDirty = true;
		if (selected && g_engine) {
			// Remove the confirmation before the chooser captures its backdrop.
			render();
			_presenter->flush();
			if (kind == kChoiceEngineSaveConfirm)
				g_engine->saveGameDialog();
			else
				g_engine->loadGameDialog();
			_sceneDirty = true;
		}
		return;
	}
	_actionAwaitRelease = true;
	_state.selectionIndex = selected;
	resolveChoice(kind, selected);
}

void Grandad1Game::resolveChoice(ChoiceKind kind, int choice) {
	const TextId reply = kConversations[kind - kChoiceChild].replies[choice];
	switch (reply) {
	case kTextChildOfferBall:
		say(kTextChildTakesBall);
		_state.replaceHotspotCode(8, 4);
		_state.score -= 40;
		break;
	case kTextChildRefuseBall:
		say(kTextChildLeavesBall);
		_state.inventory.add(kItemTennisBall);
		_state.replaceHotspotCode(8, 4);
		_state.score += 5;
		_music.playTune(_musicBank, 1);
		break;
	case kTextChildAskAboutVest:
		say(kTextChildVestReply);
		break;

	case kTextLucyRefuseButter:
		say(kTextLucyRebuffed);
		_state.replaceHotspotCode(20, 9);
		_state.score -= 40;
		break;
	case kTextLucyGiveButter:
		say(kTextLucyThanks);
		_state.inventory.remove(kItemButter);
		_state.lucyFavourUnlocked = 1;
		_state.replaceHotspotCode(20, 9);
		_state.score += 10;
		break;
	case kTextLucyMakeOffer:
		say(kTextLucyAcceptsOffer);
		_choiceKind = kind;
		break;
	case kTextLucyAskHowSheIs:
		say(kTextLucyFine);
		_choiceKind = kind;
		break;
	case kTextLucyAskAboutBoil:
		say(kTextLucyDeclines);
		_state.retainLucyPicture = 0;
		_state.replaceHotspotCode(30, 9);
		_state.score -= 40;
		break;
	case kTextLucyAskForWater:
		say(kTextLucyFillsBucket);
		_state.retainLucyPicture = 0;
		_state.inventory.remove(kItemBucket);
		_state.inventory.add(kItemFullBucket);
		++_state.bucketFillCount;
		_state.replaceHotspotCode(30, 9);
		_state.score += 10;
		_music.playTune(_musicBank, 1);
		break;

	case kTextNurseInsult:
	case kTextNurseAskAboutVest:
		say(kTextNurseEnding);
		_fatalMode = true;
		break;
	case kTextNurseApologize:
		say(kTextNurseAcceptsApology);
		_state.replaceHotspotCode(6, 7);
		_state.score += 10;
		break;
	case kTextNurseDismiss:
	case kTextNurseMakeOffer:
		say(reply == kTextNurseDismiss ? kTextNurseGoodbye : kTextNurseDeclines);
		_state.score -= 40;
		break;
	case kTextNurseAskAgain:
		say(kTextNurseVestClue);
		_state.inventory.add(kItemWhiteKey);
		_state.score += 10;
		_music.playTune(_musicBank, 1);
		break;
	default:
		break;
	}

	if (kind == kChoiceNurseLeaving) {
		// Clear both rows occupied by the nurse, including the cell tested on re-entry.
		for (int x = 14; x <= 20; ++x)
			for (int y = 7; y <= 8; ++y)
				_state.setPersistentHotspot(kRoomToilet, x, y, 1);
	}
}

void Grandad1Game::acknowledgeDialogue() {
	if (_panel == kQuestion) {
		if (_choiceKind == kChoiceNurseApology)
			_state.inventory.remove(kItemGlasses);
		_panel = kReplies;
	} else if (_choiceKind == kChoiceLucyButter) {
		say(kTextLucyEnding);
		_fatalMode = true;
	} else if (_choiceKind == kChoiceLucyFavour) {
		// Lucy stays visible even when replaying the last replacement clears her cells.
		_state.replaceHotspotCode(_state.replacementFrom, _state.replacementTo);
		_state.retainLucyPicture = _state.roomHotspotGrid[kRoomBackGarden][20][5] != 30;
		_choiceKind = kChoiceNone;
		_message.clear();
	}
}

void Grandad1Game::acceptTextEntry() {
	_panel = kWalking;
	_messageWindow = kCodeReplyWindow;

	// The code comes from the first two bitplane words in the cellar picture.
	const byte *row = static_cast<const byte *>(_room.surface().getPixels());
	uint32 prefix = 0;
	for (int plane = 0; plane < 2; ++plane) {
		for (int x = 0; x < 16; ++x)
			prefix = (prefix << 1) | ((row[x] >> plane) & 1);
	}
	const uint32 magnitude = (prefix & 0x80000000U) ? 0U - prefix : prefix;
	const Common::String number = Common::String::format(" %u", magnitude);
	if (_textEntryBuffer.size() == 6 && number.hasSuffix(_textEntryBuffer)) {
		say(kTextCorrectCode);
		_state.replaceHotspotCode(51, kExitRight);
		_state.replaceHotspotCode(2, 4);
		_state.score += 20;
		_music.playTune(_musicBank, 2);
	} else {
		say(kTextIncorrectCode);
	}
	_textEntryBuffer.clear();
}

} // namespace Grandad1

} // namespace Stos
