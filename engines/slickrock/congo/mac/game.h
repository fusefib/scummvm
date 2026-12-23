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

#ifndef SLICKROCK_CONGO_MAC_GAME_H
#define SLICKROCK_CONGO_MAC_GAME_H

#include "common/events.h"
#include "common/queue.h"
#include "common/random.h"
#include "engines/engine.h"
#include "graphics/surface.h"
#include "slickrock/congo/mac/resources.h"
#include "slickrock/congo/mac/screen.h"
#include "slickrock/congo/mac/sound.h"
#include "slickrock/congo/mac/state.h"
#include "video/smk_decoder.h"

namespace SlickRock {
namespace CongoMac {

class Game : public Engine {
public:
	explicit Game(OSystem *system);
	~Game() override;
	Common::Error run() override;
	bool hasFeature(EngineFeature feature) const override;
	void pauseEngineIntern(bool pause) override;
	void syncSoundSettings() override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;

private:
	Resources _res;
	Sound _sound;
	Common::RandomSource _random;
	Graphics::Surface _canvas;
	Screen _room;
	Screen _bar;
	Screen _tool;
	Item _visor;
	int _visImage;
	Common::Point _mouse;
	State _state;
	Item _icons[kGreyHand - kRaft + 1];
	int _held;
	bool _dragging;
	bool _transitions;
	int _view, _pending, _palette, _cursor;
	byte _colors[768];
	bool _dirty, _busy;
	uint32 _pauseStart, _pausedTime, _lastRefresh;
	int _hover;
	byte _choices[3], _choicesLeft;
	byte _gasStep, _campStep;
	uint32 _clacker;
	Gong _gong;
	uint32 _helpMinute;
	int _clue;
	byte _balls[9];
	int _from, _to;
	Analyzer _case;
	Flight _flight;
	uint32 _chargeTime;

	// Keep the opening, mines and endgame messages together for handle().
	enum Message {
		kNone, kIntro, kMenu, kMenuIdle, kShowButton, kNewGame, kPromo, kCredits, kNextCredit, kCreditMovie,

		kBridgeWarning, kBridgeExpires, kBridgeDown, kDartFalls, kGasPuff,
		kCamp, kAmyVisit, kRaiseGun, kGunRaised, kLava,

		kBallStopped, kBats, kDockKey, kDockOpen, kFire, kCloseGate,
		kGreyArrives, kGreyAtDoor, kGreyLeaves, kGreyCharge, kGreySwipe, kGreyDeath,
		kGuardReturns, kGuardPace, kGuardPoised, kGuardRest, kGuardGesture, kGuardRoar,
		kAmyIdle, kAmyRest, kAmyReply,
		kShowChoice, kRateChoice, kNextChoice,

		kBeachSprite, kBeachPause, kCaseWarning, kCaseExpired, kCloseCase, kCaseLight,
		kChopper, kChopperNear, kChopperFar, kResolveShot, kLastWords, kEscapeDeath,
		kRescue, kAmyRuns, kAmyGone, kFinish
	};
	Common::Queue<Message> _posts[2];
	int _posting;
	Message _alarm;
	Message _soundEnd;
	uint32 _deadline;
	Item *_animation;
	Message _finish;

	Video::SmackerDecoder _sprite;
	Common::Point _spritePos;
	const Graphics::Surface *_spriteFrame;
	Message _spriteEnd;

	uint32 now() const;
	int nextChoice();
	void post(Message msg) { _posts[_posting].push(msg); }
	void after(uint32 delay, Message msg);
	void animate(int id, Message finish);
	void tickAnimation();
	bool cycle(Screen &screen);
	bool animationBlocksInput() const { return _animation && _finish != kNone; }
	void handle(Message msg);
	void openingMessage(Message msg);
	void mineMessage(Message msg);
	void enter(int view);
	bool playing() const { return _view >= 1000 && _view < 6000; }
	void newGame();
	const byte *record(const Location &place) const;
	int viewFor(const Location &place) const;
	void go(int area, int room, int dir);
	void loadRoom();
	void forward();
	void action(int id);
	void loadJungle();
	bool jungle(int id);
	void river(int beach);
	void land(int area, int room, int dir);
	void spearTrap();
	void changeItem(int oldItem, int newItem);
	void loadZinj();
	void zinjEncounter();
	void camp();
	void gasPuff();
	void moveAmy(int from, int to);
	bool zinj(int id);
	const byte *gunInfo() const;
	bool machineGun(int id);
	void gunMessage(Message msg);
	void unloadGun(const byte *info);
	bool gunRising() const {
		return (_alarm == kRaiseGun && _deadline) || (_spriteEnd == kGunRaised && _sprite.isVideoLoaded());
	}
	void door(int id);
	bool mines(int id);
	void loadMines();
	void hallTransition(const byte *dest);
	void tunnel(int tube);
	void mineSwitch(int id);
	void tickClacker();
	void tickGong();
	void mineGate(bool open);
	void guardAttack();
	void cageAmy();
	void showClue(Message msg);
	void mineSprite(int offset, int index = 0, Message end = kNone);
	void mineTrap(int id);
	void setupBalls();
	void drawBalls();
	void rollBall(Common::Point pos);
	void ballStopped();
	void loadEnd();
	void lava();
	bool endgame(int id);
	void loadCase();
	void tickCase();
	void tickFlight();
	void analyzer(int id);
	void shoot(int id);
	void endMessage(Message msg);
	bool holdingLaser() const { return _held >= kLaser && _held <= kLaserReady; }
	void drawLaser();
	void eject(int id);
	void drawInventory();
	bool raftDeployed();
	bool pickUp(int id);
	void playInput(const Common::Event &event);
	void inventoryClick(int slot);
	int inventoryAt(Common::Point pos);
	void openPda();
	Common::Point mapPosition(int signal, int *layer = nullptr) const;
	void drawMap(Screen &map, int layer);
	void analyze(int index);
	void playRecording();
	void contact();
	void updateHelp();
	void repeatCall();
	void showCallFrame(uint32 duration);
	void transmit(int number);
	void pdaMovie(int number);
	void addPhoto(int image);
	int cameraImage(Common::Point pos) const;
	int visualizerImage() const;
	int microphone();
	void drawGadget();
	void useGadget();
	void controlPanel();
	void die(int restore = 0);
	void checkpoint(const State *saved = nullptr);
	void refresh(bool moved);
	bool pollModal(Common::Event &event, uint idleDelay = 10);
	void input(const Common::Event &event);
	void draw();
	void present();
	void palette(int id);
	void applyPalette(const byte *colors);
	void cursor(int id, int frame = 0);
	bool firstRun();
	void menuHover(int id);
	void menuIdle();
	void menuClick(int id);
	void startSprite(const Common::String &file, int x, int y, const char *folder = "SMKSPRIT", Message end = kNone);
	void stopSprite();
	void tickSprite();
	enum MovieMode { kPlayThrough, kAllowSkip, kOverlay };
	int movie(const char *folder, const Common::String &file, MovieMode mode, int x = 0, int y = 28,
			  int w = 0, int h = 0, int start = 1, const char *table = nullptr);
};

} // End of namespace CongoMac
} // End of namespace SlickRock

#endif // SLICKROCK_CONGO_MAC_GAME_H
