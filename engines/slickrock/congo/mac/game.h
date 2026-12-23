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
#include "video/smk_decoder.h"

namespace SlickRock {
namespace CongoMac {

enum Area { kJungle, kZinj, kMaze, kHall, kEnd };
enum Direction { kNorth, kEast, kSouth, kWest };
enum InventoryID {
	kRaft = 4151, kCamera, kDart, kPoisonDart, kBlowgun, kIdol, kTwoClips, kClip, kChip,
	kMic, kMug, kStake, kRemote, kStone1, kStone2, kStone3, kStone4, kStone5, kStone6,
	kBentStick, kHook, kRopeStick, kBeacon, kSap, kVisualizer, kRope, kID, kFemur,
	kPack, kGlasses, kBrokenGlasses, kLighter, kKey, kKnife, kLaser, kLaserDiamond,
	kLaserChip, kLaserReady, kStone, kDiamond, kCharge, kLoadedGun, kPoisonGun, kStalagmite, kGreyHand
};

struct Location {
	int16 area, room, dir;
};

struct State {
	Location place;
	uint16 amy;
	uint16 photos[10];
	uint16 recording;
	byte transmission, nextPhoto;
	byte traps[3];
	uint16 slots[22];
	byte flags[748];

	bool has(int flag) const { return (uint)flag < sizeof(flags) * 8 && (flags[flag / 8] & (1 << (flag & 7))) != 0; }
	void set(int flag, bool on = true);
	int slot(int id) const;
	bool give(int id);
	void remove(int id);
};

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
	bool _transitions;
	int _view, _pending, _palette, _cursor;
	byte _colors[768];
	bool _dirty, _busy;
	uint32 _pauseStart, _pausedTime;
	int _hover;
	uint32 _clacker;
	int _clue;
	byte _balls[9];
	int _rolling, _from, _to;
	int _sample;
	uint32 _chargeTime;

	enum Message {
		kNone, kIntro, kMenu, kNewGame, kPromo, kCredits, kNextCredit, kCreditMovie,
		kBridgeExpires, kBridgeDown, kDartFalls, kGasDeath, kAmyVisit, kRaiseGun, kGunRaised, kBallStopped,
		kLava, kBats, kCloseGate, kGuardReturns, kGreyArrives, kGreyLeaves,
		kShowChoice, kRateChoice, kNextChoice,
		kCaseWarning, kCaseExpired, kCloseCase, kRejectStone,
		kChopper, kChopperNear, kChopperFar, kEscapeDeath, kRescue, kAmyRuns, kFinish
	};
	Common::Queue<Message> _posts[2];
	int _posting;
	Message _alarm;
	uint32 _deadline;
	Item *_animation;
	uint32 _frameTime, _interval;
	Message _finish;

	Video::SmackerDecoder _sprite;
	Common::Point _spritePos;
	const Graphics::Surface *_spriteFrame;
	Message _spriteEnd;

	uint32 now() const;
	void post(Message msg) { _posts[_posting].push(msg); }
	void after(uint32 delay, Message msg);
	void animate(int id, Message finish);
	void tickAnimation();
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
	void changeItem(int oldItem, int newItem);
	void loadZinj();
	void moveAmy(int from, int to);
	bool zinj(int id);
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
	void mineGate(bool open);
	void guardAttack();
	void showClue(Message msg);
	void mineSprite(int offset, int index = 0);
	void mineTrap(int id);
	void setupBalls();
	void drawBalls();
	void rollBall(Common::Point pos);
	void ballStopped();
	void loadEnd();
	void lava();
	bool endgame(int id);
	void loadCase();
	void analyzer(int id);
	void shoot(int id);
	void endMessage(Message msg);
	bool holdingLaser() const { return _held >= kLaser && _held <= kLaserReady; }
	void drawLaser();
	void eject(int id);
	void drawInventory();
	void playInput(const Common::Event &event);
	void inventoryClick(int slot);
	int inventoryAt(Common::Point pos) const;
	void openPda();
	void drawMap(Screen &map, int layer);
	void analyze(int index);
	void playRecording();
	void contact();
	void transmit(int number);
	void pdaMovie(int number);
	void addPhoto(int image);
	int cameraImage(Common::Point pos) const;
	int visualizerImage() const;
	int microphone();
	void drawGadget();
	void useGadget();
	void controlPanel();
	void checkpoint(const State *saved = nullptr);
	void input(const Common::Event &event);
	void draw();
	void palette(int id);
	void cursor(int id, int frame = 0);
	bool firstRun();
	void menuHover(int id);
	void menuClick(int id);
	void startSprite(const Common::String &file, int x, int y, const char *folder = "SMKSPRIT", Message end = kNone);
	void stopSprite();
	void tickSprite();
	enum MovieMode { kPlayThrough, kAllowSkip };
	int movie(const char *folder, const Common::String &file, MovieMode mode, int x = 0, int y = 28,
			  int w = 0, int h = 0, int start = 1, const char *table = nullptr);
};

} // End of namespace CongoMac
} // End of namespace SlickRock

#endif // SLICKROCK_CONGO_MAC_GAME_H
