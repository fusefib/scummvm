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

struct Trade {
	RoomId room;
	ItemId offered;
	ItemId received;
	TextId reply;
	byte target;
	byte replacement; // Zero leaves the hotspot unchanged.
};

static const Trade kTrades[] = {
	{kRoomGents, kItemIceCream, kItemPagodaKey, kTextPagodaKey, 2, 0},
	{kRoomFishingPond, kItemMaggots, kItemBeer, kTextTradeMaggots, 2, 0},
	{kRoomClearing, kItemBeer, kItemOrb, kTextBeerOrb, 2, 0},
	{kRoomClearing, kItemPerfume, kItemMagazine, kTextPerfumeMagazine, 2, 0},
	{kRoomIceCreamVan, kItemPhotos, kItemIceCream, kTextPhotosForIceCream, 3, 22},
	{kRoomSideShow, kItemCookedSteak, kItemCloakroomKey, kTextSteakReward, 2, 0},
	{kRoomMainStreet, kItemSpider, kItemThinKey, kTextScareJenny, 2, 1}
};

// After trades, each character's last reply covers all other offers.
struct Offer {
	RoomId room;
	ItemId item;
	TextId reply;
};

static const Offer kOffers[] = {
	{kRoomGents, kItemPoundCoin, kTextQuentinMoney},
	{kRoomGents, kItemTenPence, kTextQuentinMoney},
	{kRoomGents, kItemTrowel, kTextQuentinTrowel},
	{kRoomGents, kItemMaggots, kTextQuentinMaggots},
	{kRoomGents, kItemMug, kTextQuentinMug},
	{kRoomGents, kItemHandcuffs, kTextQuentinMug},
	{kRoomGents, kItemBeer, kTextQuentinBeer},
	{kRoomGents, kItemCamera, kTextQuentinCamera},
	{kRoomGents, kItemFreePass, kTextQuentinPass},
	{kRoomGents, kItemMagazine, kTextQuentinMagazine},
	{kRoomGents, kItemPerfume, kTextQuentinPerfume},
	{kRoomGents, kItemNone, kTextNoThanks},
	{kRoomPark, kItemPoundCoin, kTextJakeMoney},
	{kRoomPark, kItemTenPence, kTextJakeMoney},
	{kRoomPark, kItemMug, kTextJakeMug},
	{kRoomPark, kItemMaggots, kTextJakeMug},
	{kRoomPark, kItemBeer, kTextJakeBeer},
	{kRoomPark, kItemCamera, kTextJakeCamera},
	{kRoomPark, kItemIceCream, kTextHateIceCream},
	{kRoomPark, kItemMagazine, kTextJakeMagazine},
	{kRoomPark, kItemNone, kTextJakeRefusal},
	{kRoomPagoda, kItemPoundCoin, kTextTouristMoney},
	{kRoomPagoda, kItemTenPence, kTextTouristMoney},
	{kRoomPagoda, kItemBeer, kTextTouristBeer},
	{kRoomPagoda, kItemOrb, kTextTouristOrb},
	{kRoomPagoda, kItemNone, kTextTouristRefusal},
	{kRoomFountain, kItemPoundCoin, kTextPoliceBribe},
	{kRoomFountain, kItemTenPence, kTextPoliceBribe},
	{kRoomFountain, kItemBeer, kTextPoliceBeer},
	{kRoomFountain, kItemCamera, kTextPoliceCamera},
	{kRoomFountain, kItemNone, kTextPoliceRefusal},
	{kRoomFishingPond, kItemPoundCoin, kTextFisherMoney},
	{kRoomFishingPond, kItemTenPence, kTextFisherMoney},
	{kRoomFishingPond, kItemMug, kTextFisherBait},
	{kRoomFishingPond, kItemPhotos, kTextFisherPhotos},
	{kRoomFishingPond, kItemIceCream, kTextFisherCold},
	{kRoomFishingPond, kItemMagazine, kTextFisherMagazine},
	{kRoomFishingPond, kItemNone, kTextFisherRefusal},
	{kRoomTicketOffice, kItemPoundCoin, kTextInsufficientFare},
	{kRoomTicketOffice, kItemTenPence, kTextInsufficientFare},
	{kRoomTicketOffice, kItemMug, kTextTicketTea},
	{kRoomTicketOffice, kItemMaggots, kTextTicketTea},
	{kRoomTicketOffice, kItemBeer, kTextTicketCoffee},
	{kRoomTicketOffice, kItemCamera, kTextTicketGuard},
	{kRoomTicketOffice, kItemMagazine, kTextTicketGuard},
	{kRoomTicketOffice, kItemPhotos, kTextTicketPretty},
	{kRoomTicketOffice, kItemIceCream, kTextHateIceCream},
	{kRoomTicketOffice, kItemFreePass, kTextAcceptPass},
	{kRoomTicketOffice, kItemNone, kTextTicketRefusal},
	{kRoomClearing, kItemPoundCoin, kTextTrampMoney},
	{kRoomClearing, kItemTenPence, kTextTrampMoney},
	{kRoomClearing, kItemCamera, kTextTrampCamera},
	{kRoomClearing, kItemHandcuffs, kTextUndercover},
	{kRoomClearing, kItemNone, kTextTrampRefusal},
	{kRoomWoods, kItemNone, kTextCoupleRefusal},
	{kRoomIceCreamVan, kItemPoundCoin, kTextIceCreamCost},
	{kRoomIceCreamVan, kItemTenPence, kTextIceCreamCost},
	{kRoomIceCreamVan, kItemNone, kTextIceCreamRefusal},
	{kRoomRoadworks, kItemPoundCoin, kTextCouncil},
	{kRoomRoadworks, kItemTenPence, kTextCouncil},
	{kRoomRoadworks, kItemBeer, kTextWorking},
	{kRoomRoadworks, kItemIceCream, kTextWorking},
	{kRoomRoadworks, kItemOrb, kTextPagodaOrb},
	{kRoomRoadworks, kItemMagazine, kTextNakedForm},
	{kRoomRoadworks, kItemNone, kTextCaretakerRefusal},
	{kRoomFunlandGate, kItemCamera, kTextGuardCash},
	{kRoomFunlandGate, kItemSmartCard, kTextGuardKey},
	{kRoomFunlandGate, kItemNone, kTextNoThanks},
	{kRoomSideShow, kItemSteak, kTextLadyOffer},
	{kRoomSideShow, kItemPumice, kTextLadyPumice},
	{kRoomSideShow, kItemNone, kTextLadyRefusal},
	{kRoomCircus, kItemNone, kTextRingmasterRefusal},
	{kRoomMainStreet, kItemRemote, kTextMissingItem},
	{kRoomMainStreet, kItemSmartCard, kTextControlKey},
	{kRoomMainStreet, kItemNone, kTextJennyRefusal},
	{kRoomGiftShop, kItemRemote, kTextPreferGuns},
	{kRoomGiftShop, kItemSmartCard, kTextControlKey},
	{kRoomGiftShop, kItemNone, kTextJennyRefusal},
};

static TextId offerReply(int room, int target, int item) {
	// The tourist and ice cream seller change target as their quests advance.
	const bool tourist = room == kRoomPagoda && target == 3;
	const bool seller = room == kRoomIceCreamVan && (target == 3 || target == 22);
	if (target != 2 && !tourist && !seller)
		return kTextNothingHappens;

	for (uint i = 0; i < ARRAYSIZE(kOffers); ++i) {
		const Offer &offer = kOffers[i];
		if (offer.room == room && (offer.item == item || offer.item == kItemNone))
			return offer.reply;
	}
	return kTextNothingHappens;
}

void Grandad2Game::returnCamera() {
	if (_state.cameraExposures != 20)
		return loseCamera(kTextStabbed);

	// Returning an unused camera reverses the five points for accepting it.
	_state.replaceHotspotCode(3, 2);
	_state.inventory.remove(kItemCamera);
	_state.selectedItem = kItemNone;
	_state.score -= 5;
	say(kTextReturnCamera);
}

void Grandad2Game::developFilm() {
	if (_state.cameraExposures > 0)
		return say(kTextNoChemicals);

	// The kiosk charges both coins, leaving the camera selected.
	if (!_state.inventory.contains(kItemPoundCoin) || !_state.inventory.contains(kItemTenPence))
		return say(kTextFilmPrice);
	_state.inventory.remove(kItemPoundCoin);
	_state.inventory.remove(kItemTenPence);
	_state.inventory.add(kItemPhotos);
	_state.score += 10;
	_samples.play(kG2SfxPloing);
	say(kTextDevelopFilm);
}

void Grandad2Game::offerAtParkEntrance() {
	const int item = _state.selectedItem;
	const bool money = item == kItemPoundCoin || item == kItemTenPence;
	if (_state.targetCode == 22) {
		if (money)
			return say(kTextKioskMoney);
		if (item == kItemIceCream)
			return say(kTextKioskIceCream);
		if (item == kItemMug)
			return say(kTextKioskMug);
		if (item == kItemCamera)
			return developFilm();
		return say(kTextKioskRefusal);
	}
	if (money)
		return say(kTextReaderMoney);
	if (item == kItemMug && _state.targetCode == 3)
		return say(kTextReaderReturnsMug);
	return say(kTextReaderRefusal);
}

void Grandad2Game::give() {
	const int room = _state.currentRoom;
	const int item = _state.selectedItem;
	const int target = _state.targetCode;

	// The GIVE label appears one phase before Jake accepts anything.
	if (room == kRoomPark && target == 2 && _animation.phase <= kJakeAppears)
		return say(kTextNothingHappens);
	if (room == kRoomParkEntrance && (target == 2 || target == 3 || target == 22))
		return offerAtParkEntrance();
	if (usingItem(kRoomPagoda, kItemCamera, 3))
		return returnCamera();

	for (uint i = 0; i < ARRAYSIZE(kTrades); ++i) {
		const Trade &trade = kTrades[i];
		if (trade.room != room || trade.target != target || trade.offered != item)
			continue;

		_state.inventory.remove(trade.offered);
		_state.inventory.add(trade.received);
		// Only Quentin's exchange clears the selection.
		if (item == kItemIceCream)
			_state.selectedItem = kItemNone;
		if (trade.replacement)
			_state.replaceHotspotCode(target, trade.replacement);
		_state.score += 10;
		_samples.play(kG2SfxPloing);
		return say(trade.reply);
	}

	if (usingItem(kRoomFountain, kItemMagazine, 2)) {
		say(kTextMagazinePolice);
		_state.replaceHotspotCode(2, 8);
		_state.inventory.remove(kItemMagazine);
		_state.score += 10;
		return;
	}
	if (usingItem(kRoomFunlandGate, kItemMedallion, 2)) {
		say(kTextMedallionReward);
		_state.inventory.remove(kItemMedallion);
		_state.inventory.add(kItemSilverKey);
		_state.inventory.add(kItemSteak);
		_state.score += 10;
		_samples.play(kG2SfxPloing);
		return;
	}
	if (usingItem(kRoomCircus, kItemTopHat, 2)) {
		say(kTextReturnHat);
		_state.inventory.remove(kItemTopHat);
		_state.replaceHotspotCode(2, 1);
		_state.fillRoomRect(kRoomCircus, 10, 0, 10, 0, 60);
		_state.score += 10;
		return;
	}
	if (usingItem(kRoomGiftShop, kItemRayGun, 2)) {
		say(kTextTradeGun);
		_state.inventory.remove(kItemRayGun);
		_state.inventory.add(kItemTopHat);
		_state.replaceHotspotCode(2, 3);
		_state.score += 10;
		return;
	}

	say(offerReply(room, target, item));
}

} // namespace Grandad2

} // namespace Stos
