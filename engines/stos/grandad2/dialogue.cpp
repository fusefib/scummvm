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

#include "stos/grandad2/game.h"
#include "stos/grandad2/audio_ids.h"

#include "common/util.h"

namespace Stos {

namespace Grandad2 {

static const Conversation kConversations[] = {
	{kRoomGents, 2, kTextQuentin, kTextYouReply,
		{kTextAskSandwiches, kTextDismissQuentin, kTextAskCigarette},
		{kTextQuentinSandwiches, kTextBeaten, kTextQuentinCigarette}},
	{kRoomParkEntrance, 2, kTextReaderIntroduction, kTextYouReply,
		{kTextAskSandwiches, kTextAskPaper, kTextAskMug},
		{kTextReaderNo, kTextReaderPaper, kTextReaderMug}},
	{kRoomParkEntrance, 22, kTextKioskIntroduction, kTextYouSay,
		{kTextOrderTea, kTextOrderPaper, kTextAskPark},
		{kTextSoldOut, kTextSoldOut, kTextAssistantIgnorant}},
	{kRoomPagoda, 2, kTextTourist, kTextYouReply,
		{kTextAskSandwiches, kTextAskFondle, kTextAcceptPhoto},
		{kTextTouristSandwiches, kTextTouristPython, kTextAcceptCamera}},
	{kRoomFountain, 2, kTextPoliceman, kTextYouReply,
		{kTextComplimentUniform, kTextSmellPork, kTextCatchCriminals},
		{kTextPoliceAngry, kTextFramed, kTextPoliceDismiss}},
	{kRoomFishingPond, 2, kTextFisherman, kTextYouReply,
		{kTextAskCatch, kTextAskRod, kTextInsultFisherman},
		{kTextPoorCatch, kTextKeepRod, kTextFisherAngry}},
	{kRoomTicketOffice, 2, kTextTicketMan, kTextYouSay,
		{kTextRipOff, kTextDemandTicket, kTextPleadPoverty},
		{kTextAgree, kTextRejectDemand, kTextRejectPlea}},
	{kRoomClearing, 2, kTextTramp, kTextYouSay,
		{kTextAskParcel, kTextAskFood, kTextAskCash},
		{kTextParcelReply, kTextFoodReply, kTextCashReply}},
	{kRoomIceCreamVan, 2, kTextIceCreamMan, kTextYouSay,
		{kTextIceCreamPrice, kTextAskCredit, kTextFlavours},
		{kTextPriceReply, kTextDaughterQuest, kTextFlavourReply}},
	{kRoomRoadworks, 2, kTextCaretaker, kTextYouSay,
		{kTextHair, kTextAskCaretaker, kTextLazyCaretaker},
		{kTextTimes, kTextSorryDude, kTextChill}},
	{kRoomFunlandGate, 2, kTextGuard, kTextYouSay,
		{kTextJewellery, kTextGuardSandwiches, kTextInsultFunland},
		{kTextGuardUniform, kTextGuardNo, kTextGuardThanks}},
	{kRoomSideShow, 2, kTextAnticlimax, kTextYouSay,
		{kTextMiddleFigure, kTextFakeBeard, kTextInhibitions},
		{kTextMiddleReply, kTextBeardReply, kTextCareer}},
	{kRoomCircus, 2, kTextRingmaster, kTextYouSay,
		{kTextNextShow, kTextAskElephant, kTextWar},
		{kTextNoShowReply, kTextNoddyReply, kTextDangerReply}},
	{kRoomMainStreet, 2, kTextJenny, kTextYouSay,
		{kTextBand, kTextMarching, kTextEntertainment},
		{kTextJennyBand, kTextJennyMarch, kTextJennyEntertainment}},
	{kRoomGiftShop, 2, kTextAssistant, kTextYouSay,
		{kTextAskHelp, kTextShopWork, kTextScale},
		{kTextAssistantSorry, kTextAssistantJob, kTextAssistantScale}},
};

TextId Grandad2Game::jakePage(int page) {
	static const TextId kPages[kJakePages] = {
		kTextJakeIntroduction, kTextJakeReply, kTextJakeApology
	};
	return kPages[page];
}

const Conversation *Grandad2Game::findConversation() const {
	// The shop assistant remains available after giving away his hat.
	const int room = _state.currentRoom;
	const int target = room == kRoomGiftShop && _state.targetCode == 3 ? 2 : _state.targetCode;
	for (uint i = 0; i < ARRAYSIZE(kConversations); ++i) {
		const Conversation &entry = kConversations[i];
		if (entry.room == room && entry.target == target)
			return &entry;
	}
	return nullptr;
}

void Grandad2Game::talk() {
	const int room = _state.currentRoom;
	const int target = _state.targetCode;
	if (room == kRoomPark && target == 2) {
		if (_animation.phase < kJakeAppears)
			return say(kTextPrettyPark);
		return say(jakePage(0), kParkConversation);
	}
	if (room == kRoomGents && target != 2)
		return shortMessage(kTextNothingHappens);
	if (room == kRoomParkEntrance && target == 3)
		return say(kTextReaderIgnores);
	if (room == kRoomWoods && target == 2)
		return say(kTextCouple);
	if (room == kRoomPagoda && target == 3)
		return say(kTextWaitingTourist);
	if (room == kRoomIceCreamVan) {
		if (target == 3)
			return say(_state.roomInitialized[kRoomWoods] ? kTextDaughterFound : kTextDaughterMissing);
		if (target == 22)
			return say(kTextRefusesTalk);
	}

	_conversation = findConversation();
	if (!_conversation)
		return say(kTextNothingHappens);
	say(_conversation->introduction, kDialogueIntroduction);
}

void Grandad2Game::resolveChoice(int choice) {
	_state.choiceIndex = choice;
	const TextId reply = _conversation->replies[choice];
	switch (_conversation->options[choice]) {
	case kTextDismissQuentin:
		return rewindTo(reply, kRoomGents, 2, 6, Grandad::kDirRight);
	case kTextSmellPork:
		return rewindTo(reply, kRoomFountain, 4, 0, Grandad::kDirLeft);
	case kTextAcceptPhoto:
		_state.replaceHotspotCode(2, 3);
		_state.inventory.add(kItemCamera);
		_state.score += 5;
		_samples.play(kG2SfxPloing);
		break;
	case kTextAskCredit:
		_state.replaceHotspotCode(2, 3);
		break;
	default:
		// Any reply to the reader reveals the mug.
		if (_conversation->introduction == kTextReaderIntroduction)
			_state.addRoomItem(kItemMug);
		break;
	}
	say(reply);
}

} // namespace Grandad2

} // namespace Stos
