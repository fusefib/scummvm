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

#ifndef STOS_GRANDAD2_GAME_H
#define STOS_GRANDAD2_GAME_H

#include "common/random.h"

#include "stos/game.h"
#include "stos/shared/grandad/input.h"
#include "stos/shared/grandad/panels.h"
#include "stos/shared/graphics/font.h"
#include "stos/shared/graphics/packed_picture.h"
#include "stos/shared/graphics/sprite_bank.h"
#include "stos/grandad2/ambient.h"
#include "stos/grandad2/amos_music.h"
#include "stos/grandad2/animation.h"
#include "stos/grandad2/data.h"
#include "stos/grandad2/maestro.h"
#include "stos/grandad2/state.h"
#include "stos/grandad2/text.h"
#include "stos/grandad2/title.h"

namespace Stos {

namespace Grandad2 {

struct Conversation {
	RoomId room;
	byte target;
	TextId introduction;
	TextId prompt;
	TextId options[3];
	TextId replies[3];
};

class Grandad2Game : public StosGame {
public:
	Grandad2Game(bool launchFromSave, Audio::Mixer *mixer);

	Common::Error initialize(StosPresenter &presenter) override;
	void handleEvent(const Common::Event &event) override;
	void tick() override;
	void render() override;
	void pause(bool paused) override;
	void getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) const override;
	bool canSaveState() const override;
	bool canLoadState() const override;
	bool saveState(Common::Serializer &serializer) override;
	bool loadState(Common::SeekableReadStream &stream) override;

private:
	enum Panel {
		kWalking, kMenu, kInventory, kRoomGet, kUse, kSaveConfirm, kLoadConfirm,
		kDialogue, kUserCode, kCommandCode,
		kFixedRowsMessage, kNoBadgeMessage, kParkConversation, kDialogueIntroduction,
		kPlateClueMessage, kExplicitRowsMessage, kFatalMessage, kRewindMessage
	};

	enum { kJakeAppears = 200, kJakePages = 3 };

	StosPresenter *_presenter;
	bool _launchFromSave;
	State _state;
	GameText _text;
	StosFont _font;
	StosSpriteBank _sprites;
	StosPackedPicture _title, _room, _roomMask;
	Graphics::ManagedSurface _screen, _back;
	Grandad::Panels _ui;
	AmosMusicBank _music;
	MaestroSampleBank _samples;
	Ambient _ambient;
	Common::RandomSource _ambientRandom;
	TitleSequence _opening;
	Animation _animation;

	bool _titleMode, _fatalMode, _endingMode;
	bool _paused, _hasFocus;
	bool _sceneDirty, _showActiveTarget, _annotationDirty, _refreshAfterMessage;
	bool _keepArrivalFrame;
	byte _animationVbl;
	int _spriteX, _spriteY, _spriteFrame, _spriteDepth;
	uint16 _directionKeys;
	byte _directionPad;
	byte _heldConfirmButtons;
	bool _modalPresented, _awaitConfirmRelease;

	Panel _panel;
	int _cursor;
	byte _menuItems[Grandad::Inventory::kSlots];
	int _menuItemCount;
	const Conversation *_conversation;
	int _conversationPage;
	Common::String _message;
	Common::String _userCode, _textEntryBuffer;

	bool loadEmbeddedAssets();
	bool loadRoomAssets(int room);
	void tickTitle();
	void finishTitle();
	void startNewGame();
	void resetTransientUi();
	bool enterCurrentRoom(bool newGame = false);
	bool enterRoom(RoomId room, int x, int y, Grandad::Direction facing);
	void startRoomPresentation();
	bool pollMovement();
	void faceDirection(byte stick);
	static Common::Point project(int x, int y);
	void dispatchExit(Grandad::Direction direction);
	bool touristEncounter(Grandad::Direction direction);
	void loseCamera(TextId message);
	void rewindTo(TextId message, RoomId room, int x, int y, Grandad::Direction facing);
	void advanceRecovery();

	void clearMovementInput();
	byte heldDirections() const;
	void interruptInput();
	bool handleInterruption(const Common::Event &event);
	void handlePlayInput(const Common::Event &event);
	void handleKey(Common::KeyCode key);
	void handleTerminalKey(Common::KeyCode key);
	void handleSelection(Common::KeyCode key, bool confirm);
	void navigateInventory(Common::KeyCode key);
	void navigateChoice(Common::KeyCode key);
	bool hasBlockingMessage() const;
	bool hasGuardedSelection() const;
	void say(TextId message, Panel panel = kFixedRowsMessage);
	void acknowledgeMessage(bool confirm, bool freshKey);
	void shortMessage(TextId message);
	void beginTextEntry(Panel panel);
	void acceptHostChoice();
	void executeMenuAction();
	void openInventory(Panel panel);
	void acceptInventory();
	void finishAction();

	static bool isPersonTarget(int target) {
		return target == 2 || target == 3 || target == 22 || target == 23;
	}
	bool checkAdmission();
	void lookOrTalk();
	void look();
	void talk();
	const Conversation *findConversation() const;
	static TextId jakePage(int page);
	void resolveChoice(int choice);
	void resolveTextEntry(const Common::String &value);
	bool usesGetSelector() const;
	void get();
	void takeItem(byte replacement, int points = 5);
	void useOrGive();
	bool usingItem(RoomId room, ItemId item, byte target) const {
		return _state.currentRoom == room && _state.selectedItem == item && _state.targetCode == target;
	}
	void use();
	void takePhoto();
	bool treasureTrail();
	void openTreasureChest();
	void takeSandwiches(byte replacement);
	void give();
	void offerAtParkEntrance();
	void developFilm();
	void returnCamera();
	void drainTank();
	void unlockDoor();
	void openCabinet();
	void shootLion();
	void openLionCage();
	void useAtCages();
	void collectGum();

	void captureSceneBackdrop();
	void drawRoomScene();
	void renderGameScene();
	void applyRoomVisualState();
	void drawForeground();
	void drawForegroundLayer(bool second);
	void copyMaskPatch(int sx1, int sy1, int sx2, int sy2, int dx, int dy, bool transparentZero);
	bool foregroundChanged(int previousPhase) const;
	bool annotationsVisible() const;
	const char *activeTargetName() const;
	void drawStatusAndMenus();
	void drawInventory();
	void drawAuthoredMessage();
	void drawDialogueChoices() const;
	void drawTerminal() const;
	void drawEnding();
	void drawMessageBox() const;
};

} // namespace Grandad2

} // namespace Stos

#endif // STOS_GRANDAD2_GAME_H
