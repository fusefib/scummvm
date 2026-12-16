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

#ifndef EARTHRISE_ROUTE_H
#define EARTHRISE_ROUTE_H

#include "earthrise/figures.h"
#include "earthrise/game_data.h"
#include "earthrise/parser.h"
#include "common/rect.h"

namespace Earthrise {

// Door routines use these native approach codes. Other rooms can interpret
// the same values as exits, ladder transitions or hazards.
enum DoorApproachCode {
	kFirstDoorCode = 1,
	kSecondDoorCode = 2,
	kRoom99DoorApproachCode = 6,
	kDoorApproachCode = 7
};

class EarthriseEngine;
class Opening;

class Route {
public:
	Route(EarthriseEngine &host, ResourceManager &resources, PlayerFigureSet &figures, GameState &state);
	static bool supportsRoom(uint16 room);
	bool enter(uint16 room, uint16 from, bool restore);
	bool move(bool voiceActive);
	bool advanceTimedTunnelDoor(bool voiceActive);
	uint16 tunnelDoorDelay() const;
	bool moveActor();
	bool decompressing() const { return _state.decompressionCount >= 30; }
	bool decompress();
	bool hasEntrySequence() const { return inTransit() || _state.falling || (_state.roomNumber == 78 && _state.flags[kFlagBreltPresent]) || _state.roomNumber == 101 || _state.roomNumber == 139 || _state.roomNumber == 146; }
	bool playEntrySequence();
	bool busy() const { return hasEntrySequence() || _door || _bottle != kNoBottleAction || _tunnelPhase != kTunnelNoDoor; }
	int sayTopRow() const { return _bottle != kNoBottleAction ? 2 : -1; }
	bool command(ParsedCommand &parsed);
	bool dismiss();
	void restoreLiveFromWork(const Common::Rect &rect);
	bool pauseGame();
	bool showWatch();
	Common::Rect eraseActor(Common::Array<byte> &frame) const;
	SoundCueCode takeCue();
	bool takeClearTunes();
	const Common::Array<byte> &frame() const { return _live; }

private:
	friend class Opening;
	struct Tunnel {
		byte room, left, right;
		char label[5];
		// X coordinates use packed pixel pairs.
		byte panelX, panelY;
		byte doorX, doorY;
		bool leftDoor() const { return doorX != 0 && doorX < panelX; }
	};
	static const Tunnel *findTunnel(uint16 room);
	struct SurfaceRoom;
	static const SurfaceRoom *findSurfaceRoom(uint16 room);
	void placeHubActor(uint16 from);
	bool finishHubMove();
	void setDepthBands(uint firstRow, uint last8, uint last6 = kDepthRowCount - 1, uint last4 = kDepthRowCount - 1);
	bool prepareRoom(uint16 from, bool restore);
	void placePassageActor(bool fromWest, bool fromEast);
	bool drawRoomEntry(byte code);
	bool prepareElevator(uint16 from);
	bool elevatorCommand(ParsedCommand &parsed);
	bool prepareMineAccess(uint16 from);
	bool moveMineAccess();
	bool mineStoreCommand(const ParsedCommand &parsed);
	bool prepareMine(uint16 from);
	bool drawMineEntry(byte code);
	bool updateMineWork();
	bool moveMine(bool voiceActive);
	bool mineCommand(const ParsedCommand &parsed);
	bool operateMineHatch();
	bool shineLampOnTymak();
	bool tymakAttack();
	bool prepareKarik();
	bool drawKarikPhase();
	bool moveKarikHall();
	bool karikCommand(const ParsedCommand &parsed);
	bool faceKarik(bool shooting);
	bool shootKarik();
	bool karikAttack();
	bool prepareTorchRoom(uint16 from);
	bool prepareDarkProjection(uint16 from);
	bool prepareBreltPassage();
	bool drawBreltPassage();
	bool enterBreltPassage(uint16 from, bool restore);
	bool moveBreltPassage();
	bool breltPassageCommand(ParsedCommand &parsed);
	bool faceBrelt();
	bool driveOffBrelt();
	bool dieFromDarts();
	bool prepareProjection(uint16 from);
	bool moveProjection();
	bool drawProjectionWater(bool publish);
	bool moveDarkProjection();
	bool drawTorchRoomEntry();
	bool torchRoomCommand(const ParsedCommand &parsed);
	void advanceAirlockStars();
	bool prepareAirlock(uint16 from);
	bool drawAirlockEntry(byte code);
	bool updateAirlockStars();
	void publishAirlockStars();
	bool finishAirlockMove();
	bool airlockCommand(const ParsedCommand &parsed);
	bool runOuterAirlock(bool opening);
	bool setAirlockPressure(bool flood);
	bool runCabinetDoor(bool opening);
	bool transferHelmet(bool take);
	struct HeldImage {
		char name[9]; // Eight archive characters and the terminator.
		IconData icon;
	};
	struct Door {
		uint bank;
		int x, y, width, height; // X and width are packed pairs.
		byte code;
		byte frameCount;
	};
	bool loadValidatedIcon(IconData &icon, const Common::String &name, const char *archive,
			uint width, uint height, byte variant, bool opaque, ImageUsage usage = kImageScene);
	bool loadHeldImage(HeldImage &image, const Common::String &name, const char *archive,
			uint width, uint height, byte variant, bool opaque);
	enum TunnelDoorPhase { kTunnelNoDoor, kTunnelMovingDoor, kTunnelEntryDelay, kTunnelOpening, kTunnelClosing };
	void beginTunnelEntry(uint16 from, byte code);
	enum { kTunnelPanelFrames = 6, kTopDoorFrames = 5 };
	bool prepareTunnelPanels(uint16 from);
	bool prepareStationAccess();
	void enterStationAccess(uint16 from);
	bool finishStationAccessMove(bool voiceActive);
	bool prepareStationGate(uint16 from);
	bool drawStationGateEntry(byte code);
	bool moveStationGate();
	bool finishStationGateMove();
	bool prepareObservatory(uint16 from);
	bool drawObservatoryEntry(byte code);
	bool moveObservatory();
	bool finishObservatoryMove();
	bool observatoryCommand(const ParsedCommand &parsed);
	bool operateStationGateDoor(bool opening);
	bool stationGateCommand(ParsedCommand &parsed);
	bool preparePersonnelOffice(uint16 from);
	bool drawPersonnelOfficeEntry(byte code);
	bool movePersonnelOffice();
	bool finishPersonnelOfficeMove();
	bool operateBadgeCabinet(bool open);
	bool personnelOfficeCommand(ParsedCommand &parsed);
	bool runDecontamination(bool equipment);
	bool decontaminationTone(uint frequencyHz, uint durationMs, uint nextFrequencyHz = 0, uint nextDurationMs = 0);
	bool prepareSecurityOffice(uint16 from);
	bool drawSecurityOfficeEntry(byte code);
	bool updateSecurityConsole();
	bool moveSecurityOffice();
	bool finishSecurityOfficeMove();
	bool securityOfficeCommand(ParsedCommand &parsed);
	bool useSecurityChair(bool sit);
	bool readSecurityMemo();
	bool useSecurityTerminal();
	// Restore the dialog rectangle from room work before acknowledging it.
	bool sayOverRoomWork(GameTextId first, uint count = 1, int row = 0, bool accent = false);
	bool commonCommand(const ParsedCommand &parsed);
	bool fallbackReply(const ParsedCommand &parsed);
	bool selectVolume();
	class BeeFlight;
	bool prepareGlittenHall(uint16 from, bool restore);
	bool drawGlittenHall();
	bool finishGlittenEntry(uint16 from);
	bool updateGlittenWork();
	bool moveGlittenHall();
	bool glittenAttack();
	bool glittenCommand(const ParsedCommand &parsed);
	enum {
		kRadioDisplayFrames = 8, kRadioDoorFrames = 9,
		kRadioLeftDoorBank = 3 * kRadioDisplayFrames, kRadioRightDoorBank = kRadioLeftDoorBank + kRadioDoorFrames
	};
	bool prepareRadioRoom(uint16 from);
	bool updateRadioRoom();
	bool moveRadioRoom();
	bool radioRoomCommand(ParsedCommand &parsed);
	bool prepareSpiderRoom(uint16 from);
	bool updateSpider();
	bool moveSpiderRoom();
	bool spiderAttack();
	bool prepareZeldRoom(uint16 from);
	bool drawZeldRoomEntry();
	bool updateZeldRoom();
	bool moveZeldRoom();
	bool prepareShaftControl(uint16 from);
	bool drawShaftControlEntry(byte code);
	bool moveShaftControl();
	bool toggleShaftControlDoor();
	bool prepareLadderRoom(uint16 from);
	bool drawLadderEntry();
	bool moveLadderRoom();
	bool jumpPose(const IconData &pose, int xPacked, int y, uint milliseconds);
	bool jumpToRungs();
	bool ladderRoomCommand(const ParsedCommand &parsed);
	bool prepareCrackedPassage();
	bool drawCrackedPassageEntry();
	bool moveCrackedPassage();
	bool crackCommand(const ParsedCommand &parsed);
	bool bridgeOrJumpCrack(bool ladder);
	bool fallOntoPipes();
	bool prepareMachinery(uint16 from);
	bool drawMachineryEntry(byte code);
	bool updateMachinery();
	bool moveMachinery();
	bool machineryCommand(ParsedCommand &parsed);
	void prepareMaintenancePassage(uint16 from);
	bool moveMaintenancePassage();
	bool drawRepairedCable();
	bool weldCable();
	bool holdWeldingFrame(const IconData &frame, uint milliseconds);
	bool cableCommand(const ParsedCommand &parsed);
	bool prepareNavigationRoom(uint16 from);
	bool drawNavigationEntry(byte code);
	bool updateNavigationComputer();
	void publishNavigationComputer();
	bool moveNavigationRoom();
	bool navigationCommand(ParsedCommand &parsed);
	void advanceComputerSound(bool powered);
	bool oxygenValveCommand(const ParsedCommand &parsed);
	bool prepareMotorRoom(uint16 from);
	bool prepareMagnetRoom(uint16 from);
	bool drawMagnetRoomEntry(byte code);
	bool moveMagnetRoom();
	bool magnetRoomCommand(const ParsedCommand &parsed);
	bool magnetCommand(const ParsedCommand &parsed, bool &handled);
	bool drawMotorRoomEntry(byte code);
	bool drawMotorTile(uint tile, bool publish);
	bool moveMotorRoom();
	bool openMotorPanel();
	bool cutMotorWire();
	bool motorRoomCommand(ParsedCommand &parsed);
	bool prepareEngineControl(uint16 from);
	bool drawEngineControlEntry(byte code);
	bool updateControlBeams();
	void publishControlBeams();
	bool loadControlDoor(bool left);
	bool moveEngineControl();
	bool engineControlCommand(ParsedCommand &parsed);
	bool prepareOperationsAccess(uint16 from);
	bool moveOperationsAccess();
	bool operateTopDoor(int xPacked, int y, bool opening, bool timed);
	bool operateArchiveDoor(bool opening);
	bool zeldCommand(const ParsedCommand &parsed);
	bool releaseBee();
	bool zeldAttack();
	bool showZeldFace(const IconData faces[], byte &step, bool final);
	bool prepareKitchen(uint16 from);
	bool moveKitchen();
	bool kitchenCommand(const ParsedCommand &parsed);
	bool kitchenItemCommand(const ParsedCommand &parsed, bool take);
	bool prepareGreenhouse(uint16 from);
	bool moveGreenhouse();
	bool greenhouseCommand(const ParsedCommand &parsed);
	bool gardenDoorCommand(const ParsedCommand &parsed);
	enum {
		kLabCabinetFrames = 6, kLabEmptyCabinetBank = kLabCabinetFrames,
		kLabFullCabinetOpen = kLabCabinetFrames - 1,
		kLabEmptyCabinetOpen = kLabEmptyCabinetBank + kLabCabinetFrames - 1
	};
	bool prepareLaboratory(uint16 from);
	bool moveLaboratory();
	bool finishLaboratoryMove();
	bool laboratoryCommand(ParsedCommand &parsed);
	bool runLabCabinet(bool open);
	bool waitOverRoomWork(int row, bool accent, SoundCueCode cue = kSoundCueNone);
	enum LaserTarget { kGlass, kDoorLock, kForcefieldPanel };
	bool fireSecurityLaser(LaserTarget target);
	bool closeTimedTunnelDoor(bool voiceActive);
	bool moveTunnel(bool voiceActive);
	bool drawTunnelDoorFrame(bool commit = false);
	bool finishTunnelIteration(bool voiceActive);
	struct Star { byte x, y; };
	bool drawStars(uint count, const IconData &icon, bool repair);
	void publishStars(uint count);
	enum { kBridgePanelFrames = 6, kBridgeDoorFrames = 7 };
	bool prepareBridge(uint16 from);
	bool drawBridgeEntry(byte code);
	bool updateBridge();
	void publishBridge();
	enum {
		kFlightDeckDoorFrames = 7, kFlightDeckPanelFrames = 11,
		kFlightDeckStarBank = kFlightDeckDoorFrames + kFlightDeckPanelFrames, kFlightDeckStars = 30
	};
	bool prepareFlightDeck(uint16 from);
	bool prepareTransit();
	bool driftOutOfAirlock();
	bool podCommand(const ParsedCommand &parsed);
	bool usePod(bool enter);
	bool restorePodExit();
	void finishPodExit();
	bool playEnding();
	bool waitForEndingKey(bool scoreWindow);
	bool inTransit() const { return _state.roomNumber == 64 || _state.roomNumber == 65; }
	bool runSurfaceArrival();
	bool flyShuttle(bool departing);
	bool prepareSurface();
	bool drawSurfaceEntry();
	bool finishSurfaceEntry(uint16 from, bool restore);
	bool moveSurface();
	bool antennaBoxCommand(ParsedCommand &parsed);
	enum BoxAction { kUnlockBox = 1, kRemoveCover, kCutWires };
	uint antennaBoxStage() const;
	bool changeAntennaBox(BoxAction action, GameTextId reply, ScoreFlag award);
	bool inspectAntennaBox(bool lock);
	bool moveCommunicationsAirlock();
	bool prepareAntenna(uint16 from);
	bool drawAntennaEntry();
	bool updateAntennaWork();
	bool moveAntenna();
	bool showAntennaStatus();
	bool removeAntennaScrew();
	bool openAntennaPanel();
	bool takePhillips();
	bool caughtInAntenna();
	bool antennaCommand(ParsedCommand &parsed);
	bool prepareResidencePassage(uint16 from);
	bool moveResidencePassage();
	bool prepareQuarters(uint16 from);
	bool quartersAttributes(bool left, bool opening, bool resetWork);
	bool drawQuartersEntry();
	bool enterApartmentHall(uint16 from);
	bool moveQuarters();
	bool operateQuartersDoor(bool left);
	bool pressQuartersButton();
	struct Bedroom {
		byte room, hall;
		byte exitY;
		byte entryX, entryY;
		byte lastDepth10, lastDepth8;
		byte mirrorX, mirrorY;
		bool sideMirror() const { return room == 93 || room == 98; }
		bool exitsAtTop() const { return room == 93 || room == 98; }
	};
	static const Bedroom *findBedroom(uint16 room);
	bool prepareBedroom(uint16 from);
	bool drawBedroomEntry();
	bool drawBedroomMirror();
	bool bedroomCommand(ParsedCommand &parsed);
	bool dresserCommand(const ParsedCommand &parsed);
	// Present the patched scene and run MOVE before returning to the item command.
	bool applyBedroomItemPatch(const char *name, int xPacked, int y, uint widthPixels, uint height);
	enum { kMachineryGooBank = 24 };
	bool dissolveInGoo();
	bool seaMonster();
	bool deepWater();
	bool waterFrame(const IconData *image, int xPacked, int y, int widthPacked, int height, uint milliseconds);
	bool skylightCommand(const ParsedCommand &parsed);
	bool smashSkylight();
	bool showSkylightCrack(const IconData &frame, uint delay);
	bool scatterSkylightGlass();
	bool prepareExcavation();
	bool prepareEnginePit(uint16 from);
	bool moveEnginePit();
	bool landInEngineBay();
	bool landInCave();
	bool fall(int xPacked, int y, int endY, byte depth, uint figure);
	bool drawExcavationEntry();
	bool drawExcavationField();
	void publishExcavationField();
	void updateFieldContact(bool voiceActive);
	bool excavationCommand(const ParsedCommand &parsed);
	bool updateLandingSlime();
	bool slimeAttack();
	bool walkManually(uint16 direction, uint steps);
	bool showSlimeFrames(const IconData frames[], uint count,
			int xPacked, int y, int widthPacked, int height, uint milliseconds);
	bool throwCake();
	bool landingDoor(bool opening);
	bool landingCommand(const ParsedCommand &parsed);
	bool drawOrbitFrame(int frame, int x, int y);
	bool flyOrbitVertical(bool departing);
	bool flyOrbitAcross(bool departing);
	bool flyPodArc(bool down);
	bool drawFlightDeckEntry(byte code);
	bool loadFlightDeckBank();
	bool shuttleCommand(ParsedCommand &parsed);
	bool useShuttleChair(bool sit);
	bool playShuttleFrames(uint first, uint count, bool reverse,
			int xPacked, int y, SoundCueCode cue);
	bool updateFlightDeck();
	void publishFlightDeck();
	bool drawRoomIcon(const char *name, int xPacked, int y);
	// The outer loop waits for the text to be dismissed before the final MOVE.
	enum BottleAction { kNoBottleAction, kFillBottle, kTakeBottle, kReturnBottle };
	bool bridgeCommand(ParsedCommand &parsed);
	bool bridgeConsoleCommand(ParsedCommand &parsed);
	bool useBridgeCouch(bool down);
	bool showBridgePanel();
	bool pressBridgeButton(uint button);
	bool dismissRackBottle();
	bool finishRackBottle();
	GameTextId farText();
	bool publishCue(SoundCueCode cue);
	void scoreOnce(uint points, uint index);
	bool scoreAndPublish(uint points, uint index);
	bool loadFrames(const char *archive, const char *prefix, IconData *frames, uint count, uint first = 1);
	bool loadHeldImages(const char *prefix, uint count, uint width, uint height, byte variant, bool opaque,
			const char *archive = nullptr);
	const IconData *held(const Common::String &name) const;
	bool draw(Common::Array<byte> &plane, const IconData &icon, int xPacked, int y, byte depth = 0);
	bool drawHeld(Common::Array<byte> &plane, const Common::String &name, int xPacked, int y);
	bool showRoomPatch(const IconData &patch, int xPacked, int y, int widthPacked, int height);
	void resetWorkFromRoom();
	static void copyPlane(const Common::Array<byte> &src, Common::Array<byte> &dst);
	// Arguments use native packed X/width; the returned rectangle uses pixels.
	static Common::Rect copy(const Common::Array<byte> &src, Common::Array<byte> &dst,
			int xPacked, int y, int widthPacked, int height);
	byte attribute(int xPacked, int y) const;
	int footOffset() const { return _state.inHub ? 9 : 32; }
	byte actorSpecial() const;
	bool atPosition(uint16 xPacked, uint16 y, int radius) const;
	bool canWalk(int x, int foot, uint16 direction) const;
	uint advancePanel(uint16 period, int limit, uint16 reset = 0);
	uint nextStationPanel();
	bool drawPanel(Common::Rect &panel, uint frame, int xPacked, int y, int widthPacked, int height);
	bool updateScenery(Common::Rect &panel);
	bool updateLadder();
	bool startDoor(byte code);
	bool beginDoor(const Door &door, bool opening);
	bool updateProximityDoor(byte code, const Door &door);
	bool updateDoorPair(byte code, uint bank, uint count, int x1, int y1, int x2, int y2);
	bool playDoorToCompletion(uint bank, uint count, int x, int y, bool opening, SoundCueCode sound,
			int width = -1, int height = -1, uint holdMs = 0);
	bool loadRoomAttributes(const char *name, bool resetWork = false);
	bool drawAttributes(const IconData &icon, int xPacked, int y);
	bool drawDoor(bool commit = false);
	bool finishShipMove();
	bool changeRoom(uint16 destination);
	bool changeRoom();
	bool waitForStep();
	bool finishRoomMove();
	bool daemon();
	bool outOfOxygen();
	bool batteryWarning(bool lamp);
	bool showEquipmentWarning(int row);
	bool updateBee(bool pressurized);
	bool beeCommand(const ParsedCommand &parsed, bool &handled);
	bool examineInventory(const ParsedCommand &parsed, bool &handled);
	bool examineGlasses();
	bool showCarriedItem(GameTextId figureNameId, GameTextId first, uint count, int row, bool textFirst = false);
	bool appendItemPower(uint16 power);
	bool loadItemFigure(GameTextId name, IconData &figure);
	bool showItemFigure(const IconData &figure, int row);
	bool drawDecompressionFrame(const IconData &frame, byte depth);
	EarthriseEngine &_host;
	ResourceManager &_resources;
	PlayerFigureSet &_figures;
	GameState &_state;
	RoomData _room;
	RoomScriptData _script;
	Common::Array<byte> _work;
	Common::Array<byte> _live;
	Common::Array<HeldImage> _images;
	enum { kTymakBank = 19 };
	int16 _tymakX, _tymakY;
	byte _tymakFrame;
	byte _karikDelay;
	byte _karikPhase;
	byte _antennaCount;
	byte _antennaFrame;
	byte _antennaSpinner;
	byte _antennaGear;
	const Door *_door;
	const Tunnel *_tunnel;
	uint16 _tunnelRight;
	const SurfaceRoom *_surface;
	const Bedroom *_bedroom;
	TunnelDoorPhase _tunnelPhase;
	byte _tunnelCode;
	int _doorFrame, _doorStep;
	Star _stars[30];
	uint16 _starCounter;
	bool _starFlip;
	byte _fieldFrames[3];
	byte _fieldContact;
	byte _consoleTopPulse;
	byte _consoleBodyPulse;
	byte _forcefieldPulse;
	byte _tapeIdle;
	byte _tapeSteps;
	byte _tapeFrame;
	byte _flashY;
	int8 _tapeDirection;
	Common::Point _beam, _beamStep;
	byte _enginePulse;
	byte _machineAFrame, _machineBFrame;
	uint16 _zeldX, _zeldY;
	byte _zeldPulse;
	int _radiationFrame, _radiationStep;
	int _glitterCounter;
	int _edgeCounter;
	byte _doorCode;
	bool _projectionWaterNotice;
	bool _breltPanel;
	BottleAction _bottle;
	bool _ready;
	bool _clearTunes;
	Common::Array<SoundCueCode> _cues;
};

} // End of namespace Earthrise

#endif // EARTHRISE_ROUTE_H
