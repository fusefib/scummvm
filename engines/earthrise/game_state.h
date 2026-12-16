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

#ifndef EARTHRISE_GAME_STATE_H
#define EARTHRISE_GAME_STATE_H

#include "common/scummsys.h"

namespace Earthrise {

static const uint kGameFlagCount = 71;
static const uint kInventorySlotCount = 26;
static const uint kScoreFlagCount = 66; // Unused index 0, native flags 1..65.
static const uint kDepthRowCount = 180;
static const uint kCommandStorageSize = 256;
static const uint kSayMaximumCharacters = 36;

// HEADER sets the default CHECKMOVE bounds, also used at surface crossings.
enum {
	kRoomLeft = 1,
	kRoomRight = 148,
	kRoomTop = 6,
	kRoomBottom = 145
};

// Native C.DIREC and C.LDIREC values. Keep the serialized fields as uint16.
enum MovementDirection {
	kDirectionNone = 0,
	kDirectionUp = 1,
	kDirectionDown = 2,
	kDirectionLeft = 3,
	kDirectionRight = 4,
	kDirectionUpRight = 5,
	kDirectionDownRight = 6,
	kDirectionDownLeft = 7,
	kDirectionUpLeft = 8,
	kDirectionCount = 9
};

// Native C.SPEED values; keep the serialized field as uint16.
enum MovementSpeed {
	kSpeedSlow = 8,
	kSpeedNormal = 9,
	kSpeedFast = 10
};

// C.BEEIN combines the bee's location with a running suffocation timer.
// Zero also represents the absence of a carried bee; see inventory.
// Values 1..39 count time in the cylinder; 40 triggers suffocation.
enum BeeInValue {
	kBeeInJar0 = 0,
	kBeeCylinderTimerStart1 = 1,
	kBeeCylinderSuffocation40 = 40,
	kBeeDeadInCylinder50 = 50,
	kBeeDeadInJar100 = 100
};

// The three-bit room attribute is contextual, not a global terrain type.
static const byte kSpecialNone = 0;

// DOS initializes flag 1 false and flag 7 true; their purposes are unknown.
// Other unnamed flags (13, 14, 18, 28, 29, 33, 34, 38, 39, 64..70) start false.
// Original F/INV positions are part of the save format; keep their values.
enum GameFlag {
	kFlagOnLadder = 0,
	kFlagKarikAlive = 2,
	kFlagTymakAlive = 3,
	kFlagGlittenAlive = 4, // Also cleared by the oxygen valve and checked by the tunnel oxygen warning.
	kFlagBreltPresent = 5,
	kFlagZeldAlive = 6,
	kFlagAntennaPowered = 8,
	kFlagAntennaBoxLocked = 9,
	kFlagAntennaBoxCoverAttached = 10,
	kFlagForcefieldsActive = 11,
	kFlagEngineCableRepaired = 12,
	kFlagSecurityDoorDamaged = 15,
	kFlagNavigationRepaired = 16,
	kFlagUnknown17 = 17, // Initialized by DOS; purpose unknown.
	kFlagLampOn = 19,
	kFlagMagnetOn = 20,
	kFlagVinesCut = 21,
	kFlagLadderChainsCut = 22,
	kFlagCrackBridged = 23,
	kFlagStationGateClosed = 24,
	kFlagGreenhouseDoorOpen = 25,
	kFlagSkylightBroken = 26,
	kFlagLabCabinetOpen = 27,
	kFlagHelmetCabinetOpen = 30,
	kFlagHelmetWorn = 31,
	kFlagShuttleBayOpen = 32,
	kFlagBeeUnavailable = 35, // Blocks bee transfers and examination; no known setter.
	kFlagProjectionMotorStopped = 36,
	kFlagWireStripped = 37,
	kFlagBadgeCabinetOpen = 40,
	kFlagMultiuse41 = 41, // Seating, pod occupancy, shuttle travel and hub elevation.
	kFlagMultiuse42 = 42, // Antenna panel state and bridge helmet examination.
	kFlagAntennaScrewPresent = 43,
	kFlagOuterAirlockOpen = 44,
	kFlagArchiveDoorOpen = 45,
	kFlagAirlockPressurized = 46,
	kFlagTorchCabinetOpen = 47,
	kFlagRoom88DoorOpen = 48,
	kFlagRoom91LeftDoorOpen = 49,
	kFlagRoom91RightDoorOpen = 50,
	kFlagRoom95LeftDoorOpen = 51,
	kFlagRoom95RightDoorOpen = 52,
	kFlagGunCaseOpen = 53,
	kFlagOxygenDoorOpen = 54,
	kFlagRoom117DoorOpen = 55,
	kFlagRoom111SmallDoorOpen = 56,
	kFlagMineHatchOpen = 57,
	kFlagRoom137DoorOpen = 58,
	kFlagMainEngineStarted = 59,
	kFlagMotorPanelOpen = 60,
	kFlagCakeEaten = 61,
	kFlagReturnToEarthActive = 62,
	kFlagSlimeAlive = 63
};

enum InventoryItem {
	kInventoryLadder = 0,
	kInventoryCake = 1,
	kInventoryHacksaw = 2,
	kInventoryBee = 3,
	kInventoryCylinder = 4,
	kInventoryLaser = 5,
	kInventoryLamp = 6,
	kInventoryRegularScrewdriver = 7,
	kInventoryPhillipsScrewdriver = 8,
	kInventoryGlasses = 9,
	kInventoryWrench = 10,
	kInventoryWire = 11,
	kInventoryCutters = 12,
	kInventoryHammer = 13,
	kInventoryKnife = 14,
	kInventoryHelmet = 15,
	kInventoryNugget = 17,
	kInventoryMagnet = 18,
	kInventoryTorch = 19,
	kInventoryOxygenBottle = 20,
	kInventoryGun = 21,
	kInventoryComb = 22,
	kInventorySock = 23,
	kInventoryBadge = 24,
	kInventoryJar = 25
};

// Original one-based SCORE indices; index 0 is unused.
enum ScoreFlag {
	kScoreRemoveAntennaBoxCover = 1,
	kScoreCutAntennaWires = 2,
	kScoreUnlockAntennaBox = 3,
	kScoreTakeRegularScrewdriver = 4,
	kScoreTakeNugget = 5,
	kScoreBreakSkylight = 6,
	kScoreOpenAntennaPanel = 7,
	kScoreTakePhillipsScrewdriver = 8,
	kScorePersonnelDecontamination = 9,
	kScoreTakeBadge = 10,
	kScoreOpenStationGate = 11,
	kScoreDamageSecurityDoor = 12,
	kScoreDisableForcefields = 13,
	kScoreReadSecurityMemo = 14,
	kScoreTerminalRecord1 = 15,
	kScoreTerminalRecord2 = 16,
	kScoreTerminalRecord3 = 17,
	kScoreTerminalRecord4 = 18,
	kScoreTerminalRecord5 = 19,
	kScoreTakeGlasses = 20,
	kScoreTakeBee = 21,
	kScoreDefeatKarik = 22,
	kScoreDriveOffBrelt = 23,
	kScoreReleaseOxygenValve = 24,
	kScoreLaunchShuttle = 25,
	kScoreTakeOxygenBottle = 26,
	kScoreBridgeCommunications = 27,
	kScoreTakeHelmet = 28,
	kScoreTakeTorch = 29,
	kScoreTakeComb = 30,
	kScoreTakeSock = 31,
	kScoreTakeHacksaw = 32,
	kScoreTakeHammer = 33,
	kScoreTakeGun = 34,
	kScoreDefeatZeldWithBee = 35,
	kScoreReturnBee = 36,
	kScoreTakeLadder = 37,
	kScoreTakeWrench = 38,
	kScoreCutLadderChains = 39,
	kScoreStopProjectionMotor = 40,
	kScoreRepairEngineCable = 41,
	kScoreRadioReport = 42,
	kScoreCutVines = 43,
	kScoreTakeLamp = 44,
	kScoreRepairNavigation = 45,
	kScoreTakeCutters = 46,
	kScoreTakeLaser = 47,
	kScoreDefeatTymak = 48,
	kScoreTakeMagnet = 49,
	kScoreTakeKnife = 50,
	kScoreTakeCylinder = 51,
	kScoreStartEngine = 52,
	kScoreRemoveAntennaScrew = 53,
	kScoreReadLabFiles = 54,
	kScoreOpenMotorPanel = 55,
	kScoreTakeCake = 56,
	kScoreEatCake = 57,
	kScoreInitiateReturnToEarth = 58,
	kScoreReturnOxygenBottle = 59,
	kScoreReturnHelmet = 60,
	kScoreFeedSlimeCake = 61,
	kScoreFinishMissionInPod = 62,
	kScoreBridgeCrack = 63,
	kScoreOpenShuttleBay = 64,
	kScoreFillOxygenBottle = 65
};

enum SoundCueCode {
	kSoundCueNone = 0,
	kSoundCueTaps,
	kSoundCueLaser,
	kSoundCueOpenLock,
	kSoundCueCloseLock,
	kSoundCueComputer,
	kSoundCueOpenNormal,
	kSoundCueCloseNormal,
	kSoundCueOpenCabinet,
	kSoundCueCloseCabinet,
	kSoundCueKarik,
	kSoundCueBreltFire,
	kSoundCueForcefield,
	kSoundCueScore,
	kSoundCueAudrey,
	kSoundCueRoom6Computer,
	kSoundCueRoom48Console,
	kSoundCueGlitten,
	kSoundCueTymak,
	kSoundCueBrelt,
	kSoundCueZeld,
	kSoundCueAlarm,
	kSoundCueWinter
};

/**
 * Verified fields of the original 359-byte CHARACTER record (global C).
 *
 * Names follow the TDINFO member names where they are unambiguous. X counts
 * packed pixel pairs and Y counts scanlines. These native 16-bit values can
 * wrap at room exits.
 */
struct CharacterState {
	uint16 x;              // C.PX
	uint16 y;              // C.PY
	uint16 room;           // C.PPOS
	uint16 direction;      // C.DIREC, 0..8
	uint16 lastDirection;  // C.LDIREC
	uint16 figureCount;    // C.FIGCOUNT
	uint16 keyPosition;    // C.KPOS
	uint16 speed;          // C.SPEED
	uint16 beeIn;          // C.BEEIN, see BeeInValue
	uint16 oxygen;         // C.O2
	uint16 lampPower;      // C.LPOW
	uint16 turns;          // C.TURNS
	uint16 combo;          // C.COMBO
	uint16 zeldCorpsePosition; // C.DMPOS
	uint16 magnetPower;    // C.MPOW
	uint16 deviceStep;     // C.DSTEP
	uint16 score;          // C.SCORE
	uint16 lastLocationX;  // C.LLX
	uint16 lastLocationY;  // C.LLY
	bool scored[kScoreFlagCount];
	byte commandString[kCommandStorageSize]; // C.COMSTR

	void setPosition(uint16 xPacked, uint16 yPixels) {
		x = xPacked;
		y = yPixels;
	}

	void setPositionAndDirection(uint16 xPacked, uint16 yPixels, uint16 heading) {
		setPosition(xPacked, yPixels);
		direction = lastDirection = heading;
	}
};

// The DOS save also holds ten user key definitions, owned by UserKeys.
struct SavedGameData {
	CharacterState character;
	// F[41] is reused for seating, pod occupancy, and travel selection. Its
	// meaning belongs to the active room rather than a global seated flag.
	bool flags[kGameFlagCount];
	bool inventory[kInventorySlotCount];
};

struct GameState : SavedGameData {
	byte depth[kDepthRowCount];

	uint16 roomNumber;     // RN: room procedure currently executing
	uint16 left;           // LEF
	uint16 right;          // RIG
	uint16 top;            // TOP
	uint16 bottom;         // BOT

	uint16 previousX;          // LX
	uint16 previousY;          // LY
	uint16 turnCounter;        // TURNCOUNTER
	uint16 moveCounter;        // MCOUNT
	uint16 beeCounter;         // BEECOUNT
	uint16 decompressionCount; // POPCOUNT
	uint16 specialCode;        // SCODE, interpreted by the active room

	int16 commandCursor; // CUR, independent of C.COMSTR's Pascal length
	bool gameOver;     // GAMEOVER, observed by the current room before the postgame menu.
	bool restored;     // RESTORED
	bool moved;        // MOVED: cadence pulse, not coordinate inequality
	bool initialRun;   // INITIALRUN
	bool inHub;        // INHUB
	bool falling;      // Shuttle takeoff, docking and landing, or falling through the mine shaft.

	bool soundOn;
	uint32 pendingComputerSeed; // transient construction input, valid for Computer cue
	bool pendingScoreFeedback; // transient SHOWSCORE status request
	uint32 randomSeed;

	// ROOM5 and resident tunnel panels use TC3/TC4.
	uint16 panelCounter;
	uint16 panelFrame;

	// VOL0C
	uint16 room6ComputerACounter; // native TC3
	uint16 room6ComputerAFrame;   // native TC4
	uint16 room6ComputerBCounter; // native TC5
	uint16 room6ComputerBFrame;   // native TC6
	uint16 computerSoundCountdown;
};

/** Reset the verified state to the original INITIALIZE/HEADER defaults. */
void resetGameState(GameState &state, bool initialRun = true);
void initializePlayer(GameState &state);

/** Restore the absolute room bounds written by SOLUS:MAIN before dispatch. */
void resetRoomBoundaries(GameState &state);
bool isRoomPressurized(uint16 room, const GameState &state);

/** Original HEADER direction-vector tables, indexed by C.DIREC (0..8). */
int16 directionDeltaX(uint16 direction);
int16 directionDeltaY(uint16 direction);

} // End of namespace Earthrise

#endif // EARTHRISE_GAME_STATE_H
