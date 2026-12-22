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

#ifndef STOS_GRANDAD1_GAME_H
#define STOS_GRANDAD1_GAME_H

#include "stos/game.h"
#include "stos/shared/audio/music.h"
#include "stos/shared/graphics/font.h"
#include "stos/shared/graphics/packed_picture.h"
#include "stos/shared/graphics/sprite_bank.h"
#include "stos/grandad1/state.h"
#include "stos/grandad1/text.h"

namespace Stos {

namespace Grandad1 {

enum ChoiceKind {
	kChoiceNone,
	kChoiceChild,
	kChoiceLucyButter,
	kChoiceLucyFavour,
	kChoiceNurseApology,
	kChoiceNurseLeaving,
	kChoiceEngineSaveConfirm,
	kChoiceEngineLoadConfirm
};

class Grandad1Game : public StosGame {
public:
	Grandad1Game(bool launchFromSave, Audio::Mixer *mixer);

	Common::Error initialize(StosPresenter &presenter) override;
	void handleEvent(const Common::Event &event) override;
	void tick() override;
	void render() override;
	void pause(bool paused) override;
	void getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) const override;
	bool canSaveState() const override;
	bool canLoadState() const override { return _presenter != nullptr; }
	bool saveState(Common::Serializer &serializer) override;
	bool loadState(Common::SeekableReadStream &stream) override;

private:
	enum Panel { kWalking, kMenu, kInventory, kQuestion, kReplies, kSecurityCode };
	enum MessageWindow { kSayWindow, kShockWindow, kCodeReplyWindow };
	enum TitlePhase { kTitleWaitInput, kTitleWaitSwap, kTitleWaitCopy, kTitleHold };
	static const int kShockSteps = 40;

	StosPresenter *_presenter;
	bool _launchFromSave;
	State _state;
	GameText _text;
	StosFont _font;
	StosSpriteBank _sprites;
	StosPackedPicture _title, _titleMask;
	StosPackedPicture _room, _roomMask;
	Graphics::ManagedSurface _screen;
	Common::Array<byte> _musicBank;
	StosMusicPlayer _music;

	TitlePhase _titlePhase;
	int _titleFrame;
	int _titleHoldTicks;
	bool _titleMode;
	bool _showActiveTarget;
	bool _titlePresented;
	bool _titleSpacePending;
	bool _paused;
	bool _sceneDirty;

	Panel _panel;
	MessageWindow _messageWindow;
	ChoiceKind _choiceKind;
	Common::String _message;
	Common::String _textEntryBuffer;
	int _menuIndex;
	int _inventoryCursor;
	int _choiceCursor;
	byte _fireButtons;
	uint16 _directionKeys;
	bool _spaceHeld;
	bool _actionAwaitRelease;
	bool _inventoryPresented;
	bool _fatalMode;
	bool _endingMode;
	bool _liftArrival;
	int _introTick;
	bool _narrativePresented;
	bool _narrativeAwaitRelease;
	int _shockStep;
	bool _shockPresented;
	bool _shockAwaitRelease;

	bool loadEmbeddedAssets();
	bool loadRoomAssets(int room);
	void resetTransientUi();
	void startNewGame();
	void beginTitle();
	void tickTitle();
	void renderTitle();
	void returnToTitle();
	void tickPlay();
	bool checkBattery();
	void electricShock(bool animate = true);

	bool enterRoom(bool newGame = false);
	void initializeRoom();
	void presentLiftDeparture(int fromRoom);
	void rideManualLift(TextId text, int room, int x, int y, int frame);
	void move(Direction direction, int vertical = 0);
	void moveDiagonal(Direction horizontal, Direction vertical);
	void moveStep(Direction direction, bool allowTransition);
	bool takeExit(Direction direction);
	bool crossMazeCell(Direction direction);

	void beginRoomFrame();
	void renderGameScene();
	void drawMaskPatch(int sx1, int sy1, int sx2, int sy2, int dx, int dy);
	void drawMazeExits();
	void applyRoomVisualState();
	void drawRoomForeground();
	void drawLiftArrival();
	void drawLucyEnding();
	void drawStatusAndMenus();
	bool canShowHotspots() const;
	const char *activeTargetName() const;
	void drawGameUi();
	void drawGameMessage();
	void drawInventory();
	void drawNarrative();
	void cellText(const Common::String &text, int x, int y, byte ink = 14, int columns = 40);
	void window(int x1, int y1, int x2, int y2);
	void bar(int x1, int y1, int x2, int y2, byte color);

	void resetHeldInput();
	uint16 updateHeldInput(Common::Event &event);
	void moveFromKeypad();
	bool handleShockEvent(const Common::Event &event);
	bool handleGameMessage(const Common::Event &event);
	bool handleInventoryEvent(const Common::Event &event);
	bool handleNarrativeEvent(const Common::Event &event);
	void handleKey(Common::KeyCode key);
	void handleTextEntryKey(Common::KeyCode key);
	void handleChoiceKey(Common::KeyCode key);
	void handleMenuKey(Common::KeyCode key);
	void openMenu();
	void executeMenuAction();
	void beginInventory(Verb verb);
	void acceptInventory();
	const byte *inventoryItems() const;
	int inventorySize() const;
	int firstInventorySlot() const;

	void say(TextId text);
	void conversation(ChoiceKind kind);
	int choiceCount() const;
	Common::String choiceText(int index) const;
	void acceptChoice();
	void resolveChoice(ChoiceKind kind, int choice);
	void acknowledgeDialogue();
	void acceptTextEntry();

	void executeRoomAction(Verb verb);
	void look();
	void get();
	void takeItem(byte item);
	void use();
	bool useCarriedItem();
	void consumeItem();
	void findKey(ItemId key, TextId text);
	void useFuseBox();
	void useManualLift();
	void useCellarLift();
	void useKeyhole();
	void useSwitch();
	void usePanel();
	void useHeavyChest();
	void useRope();

	void tearBookCover();
	void lookAtBasket();
	void lookAtDrainpipe();
	void digUpNote();
	void lookAtPainting();
	void lookAtPlant();

	void enterMaze();
	void refreshMazeCell();
	void afterMazeMove();
	void lookInMaze();
	void useInMaze();
};

} // namespace Grandad1

} // namespace Stos

#endif
