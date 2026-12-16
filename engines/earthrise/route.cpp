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

#include "earthrise/route.h"
#include "earthrise/earthrise.h"
#include "earthrise/audio.h"
#include "earthrise/random.h"
#include "common/util.h"

namespace Earthrise {

namespace {

// Shared movement also handles room-specific checks and animation during
// nested door and scripted actions. These small constants belong to that
// shared pass; their values are not global terrain or resource identities.
// Room/routine-specific values of the native special attribute.
enum {
	kLadderMountCode = 1,
	kLadderExitCode = 2,
	kLadderDropCode = 3,
	kLadderBlockedCode = 4,
	kForcefieldBarrierCode = 4,
	kDisintegratorGooCode = 1,
	kSecurityBarrierCode = 2
};

// Entry fills consecutive native image slots. MOVE reuses their decoded pixels.
// ROOM5 loads R5D(7), R5PAN(6), R5OPEN(5), in that order.
// ROOM6 loads R6DL(7), R6DR(7), R6CPB(6), R6CPA(4), in that order.
enum {
	kRoom5PanelBank = 7,
	kRoom6ComputerBBank = 14,
	kRoom6ComputerABank = 20
};

// The resident FAR routine compares signed word distances after a 16-bit NEG.
int16 wordDistance(uint16 a, uint16 b) {
	uint16 difference = a - b;
	return (int16)((difference & 0x8000) ? (uint16)(0 - difference) : difference);
}

void nextFrame(uint16 &counter, uint16 &frame, uint16 period, int limit, uint16 reset = 0) {
	if (++counter >= period) {
		counter = reset;
		if ((int16)++frame > limit)
			frame = 1;
	}
}

bool isCrewQuarters(uint16 room) {
	return room == 88 || room == 91 || room == 95 || room == 148;
}

} // End of anonymous namespace

Route::Route(EarthriseEngine &host, ResourceManager &resources, PlayerFigureSet &figures, GameState &state)
	: _host(host), _resources(resources), _figures(figures), _state(state), _door(nullptr),
	  _tunnel(nullptr), _tunnelRight(0), _surface(nullptr), _bedroom(nullptr), _tunnelPhase(kTunnelNoDoor), _tunnelCode(0),
	  _doorFrame(0), _doorStep(0), _bottle(kNoBottleAction), _ready(false), _clearTunes(false) {
}

bool Route::supportsRoom(uint16 room) {
	// ROOM147 has a resource assignment but no room procedure in SOLUS.
	return room != 147 && roomResourceArchive(room);
}

const IconData *Route::held(const Common::String &name) const {
	for (uint i = 0; i < _images.size(); ++i)
		if (name == _images[i].name)
			return &_images[i].icon;
	return nullptr;
}

bool Route::loadFrames(const char *archive, const char *prefix, IconData *frames, uint count, uint first) {
	for (uint i = 0; i < count; ++i) {
		if (!_resources.loadIcon(archive, numberedResourceName(prefix, first + i), frames[i]))
			return false;
	}
	return true;
}

bool Route::loadValidatedIcon(IconData &icon, const Common::String &name, const char *archive,
		uint width, uint height, byte variant, bool opaque, ImageUsage usage) {
	if (!_resources.loadIcon(archive, name, icon, usage) || icon.width != width ||
			icon.height != height || icon.variant != variant || icon.pixels.size() != width * height)
		return false;
	if (opaque) {
		for (uint p = 0; p < icon.pixels.size(); ++p)
			if (icon.pixels[p] > 15)
				return false;
	}
	return true;
}

bool Route::loadHeldImage(HeldImage &image, const Common::String &name, const char *archive,
		uint width, uint height, byte variant, bool opaque) {
	if (Common::strlcpy(image.name, name.c_str(), sizeof(image.name)) >= sizeof(image.name))
		return false;
	return loadValidatedIcon(image.icon, name, archive, width, height, variant, opaque);
}

bool Route::loadHeldImages(const char *prefix, uint count, uint width, uint height, byte variant, bool opaque,
		const char *archive) {
	if (!archive)
		archive = roomResourceArchive(_state.roomNumber);
	_images.reserve(_images.size() + count);
	for (uint i = 1; i <= count; ++i) {
		_images.resize(_images.size() + 1);
		if (!loadHeldImage(_images.back(), count == 1 ? Common::String(prefix) : numberedResourceName(prefix, i),
				archive, width, height, variant, opaque))
			return false;
	}
	return true;
}

bool Route::draw(Common::Array<byte> &plane, const IconData &icon, int xPacked, int y, byte depth) {
	if (plane.size() != kScreenWidth * kScreenHeight || icon.pixels.size() != uint(icon.width) * icon.height)
		return false;
	const int x = 2 * xPacked;
	for (int sy = MAX(0, -y); sy < MIN<int>(icon.height, kScreenHeight - y); ++sy) {
		for (int sx = MAX(0, -x); sx < MIN<int>(icon.width, kScreenWidth - x); ++sx) {
			const byte color = icon.pixels[sy * icon.width + sx];
			if (color != kFigureTransparent && (!depth || depth <= _room.priorityAt(x + sx, y + sy)))
				plane[(y + sy) * kScreenWidth + x + sx] = color;
		}
	}
	return true;
}

bool Route::drawHeld(Common::Array<byte> &plane, const Common::String &name, int xPacked, int y) {
	const IconData *icon = held(name);
	return icon && draw(plane, *icon, xPacked, y);
}

bool Route::drawAttributes(const IconData &icon, int xPacked, int y) {
	if (_room.attributes.size() != kRoomPlaneSize || (icon.width & 1) ||
			icon.pixels.size() != (uint)icon.width * icon.height)
		return false;
	// ATR decoding retains the DOS nibbles in both graphics modes. Transparent
	// halves leave the corresponding collision or depth nibble untouched.
	const int first = MAX(0, -xPacked), end = MIN<int>(icon.width / 2, kScreenWidth / 2 - xPacked);
	for (int sy = MAX(0, -y); sy < MIN<int>(icon.height, kScreenHeight - y); ++sy) {
		const int row = y + sy;
		const uint offset = (row & 3) * 8192 + (row >> 2) * 160;
		for (int sx = first; sx < end; ++sx) {
			const byte left = icon.pixels[sy * icon.width + 2 * sx];
			const byte right = icon.pixels[sy * icon.width + 2 * sx + 1];
			byte &pair = _room.attributes[offset + xPacked + sx];
			pair = (left == kFigureTransparent ? pair & 0xF0 : left << 4) |
					(right == kFigureTransparent ? pair & 0x0F : right);
		}
	}
	return true;
}

bool Route::loadRoomAttributes(const char *name, bool resetWork) {
	IconData mask;
	if (!_resources.loadIcon(roomResourceArchive(_state.roomNumber), name, mask))
		return false;
	if (resetWork)
		resetWorkFromRoom();
	return drawAttributes(mask, mask.x / 2, mask.y);
}

bool Route::drawRoomIcon(const char *name, int xPacked, int y) {
	IconData icon;
	return _resources.loadIcon(roomResourceArchive(_state.roomNumber), name, icon) &&
			draw(_room.pixels, icon, xPacked, y);
}

bool Route::showRoomPatch(const IconData &patch, int xPacked, int y, int widthPacked, int height) {
	if (!draw(_room.pixels, patch, xPacked, y))
		return false;
	// MOVE redraws the actor before the changed rectangle goes live.
	copy(_room.pixels, _work, xPacked, y, widthPacked, height);
	if (!_host.roomMove())
		return false;
	copy(_work, _live, xPacked, y, widthPacked, height);
	return true;
}

void Route::resetWorkFromRoom() {
	copyPlane(_room.pixels, _work);
}

void Route::copyPlane(const Common::Array<byte> &src, Common::Array<byte> &dst) {
	dst.resize(src.size());
	if (!src.empty())
		memcpy(dst.data(), src.data(), src.size());
}

Common::Rect Route::copy(const Common::Array<byte> &src, Common::Array<byte> &dst,
		int xPacked, int y, int widthPacked, int height) {
	const int left = MAX(0, 2 * xPacked), right = MIN<int>(kScreenWidth, 2 * (xPacked + widthPacked));
	const int top = MAX(0, y), bottom = MIN<int>(kScreenHeight, y + height);
	if (left >= right || top >= bottom)
		return Common::Rect();
	for (int row = top; row < bottom; ++row) {
		const int offset = row * kScreenWidth + left;
		memcpy(dst.begin() + offset, src.begin() + offset, right - left);
	}
	return Common::Rect(left, top, right, bottom);
}

byte Route::attribute(int xPacked, int y) const {
	const byte row = (byte)y;
	const uint offset = (row & 3) * 8192 + (row >> 2) * 160 + (byte)xPacked;
	return offset < _room.attributes.size() ? _room.attributes[offset] : 0xFF;
}

byte Route::actorSpecial() const {
	return (attribute(_state.character.x + 4, _state.character.y + footOffset()) >> 1) & 7;
}

bool Route::atPosition(uint16 xPacked, uint16 y, int radius) const {
	return wordDistance(_state.character.x, xPacked) <= radius && wordDistance(_state.character.y, y) <= radius;
}

void Route::setDepthBands(uint firstRow, uint last8, uint last6, uint last4) {
	for (uint row = firstRow; row < kDepthRowCount; ++row)
		_state.depth[row] = row <= last8 ? 8 : row <= last6 ? 6 : row <= last4 ? 4 : 2;
}

bool Route::prepareRoom(uint16 from, bool restore) {
	const uint16 room = _state.roomNumber;
	const uint16 entryFrom = restore ? 0 : from;
	CharacterState &actor = _state.character;
	if (room == 101) {
		_images.resize(12);
		for (uint i = 0; i < _images.size(); ++i)
			if (!_resources.loadIcon(roomResourceArchive(101), numberedResourceName("R101S", i + 1), _images[i].icon))
				return false;
	} else if (room == 4) {
		return prepareEnginePit(entryFrom);
	} else if (room == 31) {
		setDepthBands(1, 134);
		if (!loadHeldImages("R31GOO", 4, 50, 21, 1, true))
			return false;
		_state.top = 38;
		if (!restore && from == 29)
			actor.setPosition(89, 39);
	} else if (room == 86) {
		setDepthBands(0, 112, 124);
	} else if (room == 39) {
		return prepareAntenna(entryFrom);
	} else if (_bedroom) {
		return prepareBedroom(entryFrom);
	} else if (isCrewQuarters(room)) {
		return prepareQuarters(entryFrom);
	} else if (room == 99 || room == 100) {
		return prepareResidencePassage(entryFrom);
	} else if (room == 36) {
		setDepthBands(1, 128, 131, 138);
		if (!loadHeldImages("R36D", 10, 22, 61, 1, true) || !loadHeldImages("R36S", 4, 6, 14, 1, true))
			return false;
		_state.top = 21;
		_state.right = 113;
		if (!restore && (from == 15 || from == 35))
			actor.setPosition(from == 15 ? 74 : 113, from == 15 ? 22 : 97);
	} else if (room == 38) {
		memset(_state.depth, 7, sizeof(_state.depth));
		_state.top = 4;
		if (!restore && (from == 15 || from == 39))
			actor.setPosition(77, from == 15 ? 142 : 5);
	} else if (room == 149) {
		_state.top = 4;
		_state.bottom = 146;
		memset(_state.depth, 6, sizeof(_state.depth));
	} else if (room == 146) {
		memset(_state.depth + 1, 7, sizeof(_state.depth) - 1);
	} else if (inTransit()) {
		return prepareTransit();
	} else if (_surface) {
		return prepareSurface();
	} else if (room == 1) {
		return prepareBridge(entryFrom);
	} else if (room == 2) {
		return prepareAirlock(entryFrom);
	} else if (room == 3) {
		return prepareFlightDeck(entryFrom);
	} else if (_state.inHub) {
		if (!restore)
			placeHubActor(from);
		memset(_state.depth, 7, sizeof(_state.depth));
	} else if (room == 75) {
		return prepareElevator(entryFrom);
	} else if (room == 37) {
		return prepareKarik();
	} else if (room == 73) {
		return prepareTorchRoom(entryFrom);
	} else if (room >= 140 && room <= 144) {
		return prepareDarkProjection(entryFrom);
	} else if (room >= 79 && room <= 83) {
		return prepareProjection(entryFrom);
	} else if (room == 77 || room == 78) {
		return prepareBreltPassage();
	} else if (room == 129 || room == 131) {
		return prepareMineAccess(entryFrom);
	} else if (room == 130) {
		return prepareMine(entryFrom);
	} else if (room == 40) {
		return prepareStationAccess();
	} else if (room == 50 || room == 52) {
		return prepareObservatory(entryFrom);
	} else if (room == 125) {
		return prepareShaftControl(entryFrom);
	} else if (room == 126) {
		return prepareLadderRoom(entryFrom);
	} else if (room == 115) {
		return prepareCrackedPassage();
	} else if (room == 117) {
		return prepareMachinery(entryFrom);
	} else if (room >= 118 && room <= 122) {
		prepareMaintenancePassage(entryFrom);
	} else if (room == 113) {
		return prepareNavigationRoom(entryFrom);
	} else if (room == 109) {
		_state.left = 2;
		_state.right = 149;
		memset(_state.depth, 7, sizeof(_state.depth));
	} else if (room == 112) {
		memset(_state.depth + 1, 7, sizeof(_state.depth) - 1);
		if (!loadHeldImages("R112O2", 1, 36, 51, 0, false))
			return false;
		_state.bottom = 141;
		if (!restore && from == 125)
			actor.setPosition(89, 141);
	} else if (room == 84) {
		return prepareMotorRoom(entryFrom);
	} else if (room == 105) {
		return prepareMagnetRoom(entryFrom);
	} else if (room == 111) {
		return prepareEngineControl(entryFrom);
	} else if (room == 68) {
		return prepareOperationsAccess(entryFrom);
	} else if (room == 110) {
		return prepareGlittenHall(from, restore);
	} else if (room == 35) {
		return prepareRadioRoom(entryFrom);
	} else if (room == 70 || room == 71) {
		return prepareZeldRoom(entryFrom);
	} else if (room >= 136 && room <= 138) {
		return prepareKitchen(entryFrom);
	} else if (room == 57) {
		return prepareSpiderRoom(entryFrom);
	} else if (room == 55 || room == 56 || room == 59) {
		return prepareGreenhouse(entryFrom);
	} else if (room == 62 || room == 63) {
		return prepareLaboratory(entryFrom);
	} else if (room == 41) {
		return prepareStationGate(entryFrom);
	} else if (room == 42) {
		return preparePersonnelOffice(entryFrom);
	} else if (room == 48) {
		return prepareSecurityOffice(entryFrom);
	} else if (_tunnel) {
		if (!restore && from == _tunnel->left) {
			actor.x = _state.left;
			actor.direction = actor.lastDirection = kDirectionRight;
		} else if (!restore && from == _tunnelRight) {
			actor.x = _state.right;
			actor.direction = actor.lastDirection = kDirectionLeft;
		}
		actor.y = 95;
		const char *door = _tunnel->leftDoor() ? "TDOORL" :
				isRoomPressurized(_tunnelRight, _state) ? "TDOORR" : "TDOORRX";
		if (_tunnel->doorX && !loadHeldImages(door,
				kTopDoorFrames, 12, 54, 1, true, "VOLUMEX"))
			return false;
	} else if (room == 5) {
		setDepthBands(1, 137);
		if (!loadHeldImages("R5D", 7, 16, 72, 1, false) || !loadHeldImages("R5PAN", 6, 18, 7, 1, false) ||
				!loadHeldImages("R5OPEN", 5, 54, 20, 1, false))
			return false;
		_state.right = 128;
		_state.top = 19;
		if (!restore && from == 6)
			actor.setPosition(127, 103);
		if (!restore && from == 1)
			actor.setPosition(80, 20);
	} else if (room == 6 || room == 7) {
		if (room == 6) {
			_state.room6ComputerACounter = _state.room6ComputerAFrame = 1;
			_state.room6ComputerBCounter = _state.room6ComputerBFrame = 1;
			if (!loadHeldImages("R6DL", 7, 16, 69, 0, true) || !loadHeldImages("R6DR", 7, 16, 69, 0, true) ||
					!loadHeldImages("R6CPB", 6, 92, 14, 0, true) || !loadHeldImages("R6CPA", 4, 16, 7, 0, true))
				return false;
			_state.left = 20;
			_state.right = 127;
			if (!restore && from == 5)
				actor.setPosition(21, 102);
			if (!restore && from == 7)
				actor.setPosition(126, 102);
		} else {
			if (!loadHeldImages("R7D", 7, 18, 72, 0, true) || !loadHeldImages("R7FILL", 1, 22, 37, 1, true))
				return false;
			_state.left = 18;
			_state.top = 15;
			if (!restore && from == 6)
				actor.setPosition(19, 102);
			if (!restore && from == 4)
				actor.setPosition(104, 16);
		}
		setDepthBands(1, 136);
	}
	return true;
}

bool Route::drawRoomEntry(byte code) {
	const uint16 room = _state.roomNumber;
	if (_surface) {
		return drawSurfaceEntry();
	} else if (room == 39) {
		return drawAntennaEntry();
	} else if (_bedroom) {
		return drawBedroomEntry();
	} else if (isCrewQuarters(room)) {
		return drawQuartersEntry();
	} else if (room == 99 || room == 100) {
		const bool west = room == 99;
		if (((west ? code != kRoom99DoorApproachCode : code == kSpecialNone) && !draw(_room.pixels, _images[5].icon, west ? 36 : 78, west ? 68 : 79)) ||
				!draw(_room.pixels, _images[6].icon, west ? 96 : 54, west ? 88 : 83))
			return false;
	} else if (room == 36) {
		if (!_state.inventory[kInventoryBadge]) {
			if (!loadRoomAttributes("R36ATRL"))
				return false;
		} else if (code == kDoorApproachCode && !draw(_room.pixels, _images[0].icon, 104, 74)) {
			return false;
		}
	} else if (room == 75) {
		return draw(_room.pixels, _images[_state.flags[kFlagMultiuse41] ? 6 : 7].icon, 61, 86);
	} else if (room == 37) {
		if ((!_state.flags[kFlagKarikAlive] && !drawRoomIcon("R37POW14", 61, 84)) ||
				!draw(_room.pixels, _images[0].icon, 110, 90))
			return false;
	} else if (room == 129) {
		if ((code != kFirstDoorCode && !draw(_room.pixels, _images[8].icon, 21, 73)) ||
				(code != kSecondDoorCode && !draw(_room.pixels, _images[17].icon, 123, 72)))
			return false;
	} else if (room == 130) {
		return drawMineEntry(code);
	} else if (room == 73) {
		return drawTorchRoomEntry();
	} else if (room == 141 || room == 144) {
		if (code != kFirstDoorCode && !draw(_room.pixels, _images[5].icon, room == 141 ? 140 : 129, room == 141 ? 105 : 121))
			return false;
	} else if (room == 80 || room == 83) {
		if (code != kFirstDoorCode && !draw(_room.pixels, _images[5].icon, room == 80 ? 146 : 149, room == 80 ? 103 : 100))
			return false;
	} else if (room == 77 || room == 78) {
		return drawBreltPassage();
	} else if (room == 131) {
		if ((_state.inventory[kInventoryCutters] && !draw(_room.pixels, _images[0].icon, 52, 92)) ||
				(_state.inventory[kInventoryLaser] && !draw(_room.pixels, _images[1].icon, 64, 82)))
			return false;
	} else if (room == 1) {
		return drawBridgeEntry(code);
	} else if (room == 2) {
		return drawAirlockEntry(code);
	} else if (room == 3) {
		return drawFlightDeckEntry(code);
	} else if (room == 125) {
		return drawShaftControlEntry(code);
	} else if (room == 126) {
		return drawLadderEntry();
	} else if (room == 115) {
		return drawCrackedPassageEntry();
	} else if (room == 117) {
		return drawMachineryEntry(code);
	} else if (room == 120) {
		return drawRepairedCable();
	} else if (room == 113) {
		return drawNavigationEntry(code);
	} else if (room == 84) {
		return drawMotorRoomEntry(code);
	} else if (room == 105) {
		return drawMagnetRoomEntry(code);
	} else if (room == 111) {
		return drawEngineControlEntry(code);
	} else if (room == 68) {
		if ((code != kFirstDoorCode && !draw(_room.pixels, _images[5].icon, 138, 98)) ||
				!draw(_room.pixels, _images.back().icon, 10, 72) || !draw(_room.pixels, _images[6].icon, 54, 83))
			return false;
	} else if (room == 110) {
		return drawGlittenHall();
	} else if (room == 35) {
		if ((code == kFirstDoorCode && !draw(_room.pixels, _images[kRadioLeftDoorBank].icon, 22, 81)) ||
				(code == kSecondDoorCode && !draw(_room.pixels, _images[kRadioRightDoorBank].icon, 123, 80)))
			return false;
	} else if (room == 70 || room == 71) {
		return drawZeldRoomEntry();
	} else if (room == 136) {
		if ((code != kFirstDoorCode && !draw(_room.pixels, _images[4].icon, 72, 136)) ||
				(code != kSecondDoorCode && !draw(_room.pixels, _images[9].icon, 145, 68)))
			return false;
	} else if (room == 137) {
		if (!_state.flags[kFlagRoom137DoorOpen] && (!draw(_room.pixels, _images[11].icon, 71, 43) ||
				!drawAttributes(_images[14].icon, 70, 87)))
			return false;
		if (_state.inventory[kInventoryKnife] && !draw(_room.pixels, _images[12].icon, 91, 109))
			return false;
	} else if (room == 138) {
		if (_state.inventory[kInventoryCylinder] && !draw(_room.pixels, _images[0].icon, 101, 98))
			return false;
	} else if (room == 55) {
		if (code != kFirstDoorCode && !draw(_room.pixels, _images[9].icon, 14, 65))
			return false;
	} else if (room == 56) {
		if (!_state.flags[kFlagGreenhouseDoorOpen] && (!draw(_room.pixels, _images[9].icon, 128, 65) || !drawAttributes(_images[11].icon, 128, 105)))
			return false;
		if (!_state.flags[kFlagVinesCut] && !draw(_room.pixels, _images[10].icon, 133, 72))
			return false;
	} else if (room == 59) {
		if (_state.inventory[kInventoryLamp] && !draw(_room.pixels, _images[0].icon, 58, 91))
			return false;
	} else if (room == 62) {
		return draw(_room.pixels, _images[code == kFirstDoorCode ? 0 : 5].icon, 83, 61);
	} else if (room == 63) {
		if (_state.flags[kFlagLabCabinetOpen] && !draw(_room.pixels,
				_images[_state.inventory[kInventoryBee] ? kLabEmptyCabinetOpen : kLabFullCabinetOpen].icon, 142, 90))
			return false;
	} else if (room == 41) {
		return drawStationGateEntry(code);
	} else if (room == 50 || room == 52) {
		return drawObservatoryEntry(code);
	} else if (room == 42) {
		return drawPersonnelOfficeEntry(code);
	} else if (room == 48) {
		return drawSecurityOfficeEntry(code);
	} else if (_tunnel) {
		if (_tunnel->doorX && !draw(_room.pixels, _images.back().icon, _tunnel->doorX, _tunnel->doorY))
			return false;
		return draw(_room.pixels, _images.front().icon, _tunnel->panelX, _tunnel->panelY);
	} else if (room == 5) {
		if ((code != kDoorApproachCode && !drawHeld(_room.pixels, "R5D7", 120, 68)) ||
				(_state.flags[kFlagMultiuse41] && !drawHeld(_room.pixels, "R5OPEN5", 32, 118)))
			return false;
	} else if (room == 6) {
		if ((code != kFirstDoorCode && !drawHeld(_room.pixels, "R6DL7", 24, 70)) ||
				(code != kSecondDoorCode && !drawHeld(_room.pixels, "R6DR7", 120, 69)))
			return false;
	} else if (room == 7 && code != kDoorApproachCode && !drawHeld(_room.pixels, "R7D7", 24, 66)) {
		return false;
	}
	return true;
}

void Route::placePassageActor(bool fromWest, bool fromEast) {
	if (fromWest || fromEast)
		_state.character.setPositionAndDirection(fromWest ? 3 : 148, 95, fromWest ? kDirectionRight : kDirectionLeft);
	else
		_state.character.y = 95;
}

bool Route::enter(uint16 room, uint16 from, bool restore) {
	_ready = false;
	_door = nullptr;
	_tunnelPhase = kTunnelNoDoor;
	_bottle = kNoBottleAction;
	_images.resize(0);
	_cues.clear();
	_clearTunes = false;
	_tunnel = findTunnel(room);
	_surface = findSurfaceRoom(room);
	_bedroom = findBedroom(room);
	if (!_tunnel && !_surface && !supportsRoom(room))
		return false;
	_state.inHub = room == 45 || room == 108;
	if (room >= 5 && room <= 7)
		_images.reserve(room == 6 ? 24 : room == 5 ? 18 : 8);
	resetRoomBoundaries(_state);
	const uint16 entryFrom = restore ? 0 : from;
	if (_tunnel && _tunnel->label[0] && !prepareTunnelPanels(entryFrom))
		return false;
	_state.roomNumber = _state.character.room = room;
	uint16 &x = _state.character.x;
	uint16 &y = _state.character.y;
	const uint16 savedY = y;
	if (!_state.inHub && !inTransit())
		_state.panelCounter = _state.panelFrame = 1;
	if (!prepareRoom(from, restore))
		return false;

	const char *archive = roomResourceArchive(room);
	const HallwayOverlayContract *hallway;
	if (!_resources.loadRoom(archive, resourceNameForRoom(room, hallway), _room) ||
			_room.pixels.size() != kScreenWidth * kScreenHeight || _room.attributes.size() != kRoomPlaneSize)
		return false;
	const byte code = actorSpecial();
	if (!drawRoomEntry(code))
		return false;

	// Shared room artwork does not change the WDS script number.
	if (!_resources.loadRoomScript(archive, (byte)room, _script))
		return false;
	if (room == 52 && !_state.inventory[kInventoryGlasses] && !drawRoomIcon("R52BIN", 79, 113))
		return false;
	if (hallway) {
		IconData icon;
		if (!_resources.loadIcon("VOLUMEX", hallway->resourceName, icon) ||
				!draw(_room.pixels, icon, hallway->xPacked, hallway->y))
			return false;
	}
	resetWorkFromRoom();
	if (room == 110 && _state.flags[kFlagGlittenAlive] && !draw(_work, _images[6].icon, 65, 85))
		return false;
	if (room == 3 && _state.flags[kFlagShuttleBayOpen] && !drawStars(kFlightDeckStars, _images[kFlightDeckStarBank].icon, false))
		return false;
	copyPlane(_work, _live);
	_state.previousX = x;
	_state.previousY = y;
	if (room == 109 && !restore) {
		placePassageActor(from == 34, from == 110);
	} else if (room == 149 && !restore && _state.flags[kFlagOnLadder]) {
		x = 72;
		if (from == 24 || from == 126)
			y = from == 24 ? 5 : 145;
	}
	if (room == 115 && !restore)
		placePassageActor(from == 114, from == 116);
	if (room == 37) {
		if (_state.flags[kFlagKarikAlive] && !draw(_live, _images[6].icon, 70, 88))
			return false;
		if (!restore)
			placePassageActor(from == 66, from == 67);
		if (_state.flags[kFlagKarikAlive])
			_cues.push_back(kSoundCueKarik);
	}
	if (_surface && !finishSurfaceEntry(from, restore))
		return false;
	if (room == 6 || room == 48)
		_state.computerSoundCountdown = 40;
	if (room == 130 && _state.flags[kFlagTymakAlive] && !(from == 85 && _state.falling))
		_cues.push_back(kSoundCueTymak);
	_ready = true;
	if (room == 110)
		return finishGlittenEntry(entryFrom);
	if (room == 85 && _state.falling && !restore) {
		_host._status.clear();
		_host.present();
		if (!fall((int16)x, _state.top, _state.bottom, 8, 12))
			return false;
		copyPlane(_room.pixels, _live);
		_host.present();
		return changeRoom(130);
	}
	if (room == 86 && from == 4 && !restore) {
		_host._status.clear();
		return landInEngineBay();
	} else if (room == 36) {
		if (!restore && from == 15) {
			_host._status.clear();
			if (!sayOverRoomWork(kTextRoom36VerticalAirlockFirst, 2))
				return false;
		}
		_doorCode = actorSpecial();
	} else if (room == 88) {
		if (!enterApartmentHall(entryFrom))
			return false;
	} else if (room == 40) {
		enterStationAccess(entryFrom);
	} else if (room == 77 || room == 78) {
		if (!enterBreltPassage(from, restore))
			return false;
	} else if (_tunnel) {
		beginTunnelEntry(entryFrom, code);
		// A public load reapplies the saved actor after TUNNEL samples its entrance.
		if (restore)
			y = _state.previousY = savedY;
	} else if (!_state.inHub && !inTransit()) {
		if (room == 70 && _state.flags[kFlagZeldAlive])
			_cues.push_back(kSoundCueZeld);
		_doorCode = room == 2 || room == 70 || room == 111 || room == 117 || room == 126 ? actorSpecial() : code;
		if (room == 68 && !restore && from == 67 && code == kDoorApproachCode) {
			_host._status.clear();
			if (!_host.roomHold(500) || !operateTopDoor(10, 72, true, true))
				return false;
		}
	}
	return _ready;
}

bool Route::canWalk(int x, int foot, uint16 direction) const {
	const bool right = direction >= kDirectionRight && direction <= kDirectionDownRight;
	const int left = direction < kDirectionLeft ? 2 : right ? 4 : 0;
	const int last = direction < kDirectionLeft || right ? 7 : 3;
	for (int dx = left; dx <= last; ++dx)
		if (attribute(x + dx, foot) & 1)
			return false;
	if (direction >= kDirectionUpRight && direction <= kDirectionUpLeft) {
		const int edge = foot + (direction == kDirectionUpRight || direction == kDirectionUpLeft ? -1 : 1);
		return !(attribute(x, edge) & 1) && !(attribute(x + 5, edge) & 1) && !(attribute(x + 10, edge) & 1);
	}
	return true;
}

bool Route::drawStars(uint count, const IconData &icon, bool repair) {
	for (uint i = 0; i < count; ++i) {
		const int x = _stars[i].x, y = _stars[i].y;
		if (repair)
			copy(_room.pixels, _work, x - 1, y, 2, 1);
		if (_room.priorityAt(2 * x, y) == 15 && !draw(_work, icon, x, y))
			return false;
	}
	return true;
}

void Route::publishStars(uint count) {
	for (uint i = 0; i < count; ++i)
		copy(_work, _live, _stars[i].x - 1, _stars[i].y, 2, 1);
}

uint Route::advancePanel(uint16 period, int limit, uint16 reset) {
	nextFrame(_state.panelCounter, _state.panelFrame, period, limit, reset);
	return _state.panelFrame - 1;
}

uint Route::nextStationPanel() {
	return advancePanel(4, kTunnelPanelFrames, 1);
}

bool Route::drawPanel(Common::Rect &panel, uint frame, int xPacked, int y, int widthPacked, int height) {
	// Some panels publish a larger rectangle than the artwork after MOVEIT draws the actor.
	panel = Common::Rect(2 * xPacked, y, 2 * (xPacked + widthPacked), y + height);
	return draw(_work, _images[frame].icon, xPacked, y);
}

bool Route::updateScenery(Common::Rect &panel) {
	if (_state.roomNumber == 77 || _state.roomNumber == 78) {
		const bool outer = _state.roomNumber == 77;
		return !_breltPanel || drawPanel(panel, nextStationPanel(), outer ? 96 : 56, outer ? 88 : 89, 12, 10);
	}
	if (_state.roomNumber == 126)
		return drawPanel(panel, 15 + advancePanel(5, 4, 1), 28, 110, 5, 11);
	if (_state.roomNumber == 37 || _state.roomNumber == 115)
		return drawPanel(panel, nextStationPanel(), 110, 90, 12, 10);
	if (_state.roomNumber == 79 || _state.roomNumber == 81 || _state.roomNumber == 82)
		return drawProjectionWater(false);
	if (_state.roomNumber == 117)
		return updateMachinery();
	if (_state.roomNumber == 113)
		return updateNavigationComputer();
	if (_state.roomNumber == 84 && !_state.flags[kFlagProjectionMotorStopped] && _state.flags[kFlagMotorPanelOpen])
		return drawPanel(panel, 11 + advancePanel(5, 4), 49, 138, 3, 11);
	if (_state.roomNumber == 111)
		return updateControlBeams();
	if (_state.roomNumber == 39)
		return updateAntennaWork();
	if (_bedroom)
		return drawBedroomMirror();
	if (_state.roomNumber == 88 || _state.roomNumber == 95) {
		const bool hall = _state.roomNumber == 88;
		return drawPanel(panel, (hall ? 12 : 18) + nextStationPanel(), hall ? 126 : 106, 89, 11, 9);
	}
	if (_state.roomNumber == 99 || _state.roomNumber == 100) {
		const bool west = _state.roomNumber == 99;
		return drawPanel(panel, 6 + nextStationPanel(), west ? 96 : 54, west ? 88 : 83, 11, 9);
	}
	if (_state.roomNumber == 36)
		return drawPanel(panel, 10 + advancePanel(5, 4, 1), 115, 100, 3, 14);
	if (_state.roomNumber == 31)
		return drawPanel(panel, advancePanel(5, 4), 100, 130, 25, 21);
	if (_state.roomNumber == 130)
		return updateMineWork();
	if (_state.roomNumber == 4)
		return drawPanel(panel, advancePanel(5, 5), 31, 95, 7, 14);
	if (_state.roomNumber == 19 && _state.flags[kFlagForcefieldsActive])
		return drawExcavationField();
	if (_state.roomNumber == 110)
		return updateGlittenWork();
	if (_state.roomNumber == 35)
		return updateRadioRoom();
	if (_state.roomNumber == 57)
		return updateSpider();
	if (_state.roomNumber == 70 || _state.roomNumber == 71)
		return updateZeldRoom();
	if (_state.roomNumber == 62) {
		const uint frame = advancePanel(5, 5, 1);
		return draw(_work, _images[6 + frame].icon, 16, 114) && draw(_work, _images[11 + frame].icon, 140, 113);
	}
	if (_state.roomNumber == 48)
		return updateSecurityConsole();
	if (_state.roomNumber == 12)
		return updateLandingSlime();
	if (_state.roomNumber == 3)
		return updateFlightDeck();
	if (_state.roomNumber == 2)
		return updateAirlockStars();
	if (_state.roomNumber == 1)
		return updateBridge();
	if (_tunnel)
		return drawPanel(panel, nextStationPanel(), _tunnel->panelX, _tunnel->panelY, 12, 10);
	if (_state.roomNumber == 50 || _state.roomNumber == 68)
		return drawPanel(panel, 6 + nextStationPanel(), 54, 83, 12, 10);
	if (_state.roomNumber == 52) {
		const uint frame = advancePanel(5, 6);
		return draw(_work, _images[6 + frame].icon, 122, 122) && draw(_work, _images[12 + frame].icon, 131, 129);
	}
	if (_state.roomNumber == 5)
		return drawPanel(panel, kRoom5PanelBank + advancePanel(5, 6), 67, 94, 9, 7);
	if (_state.roomNumber != 6)
		return true;
	nextFrame(_state.room6ComputerACounter, _state.room6ComputerAFrame, 11, 4);
	if (!_state.room6ComputerACounter && _state.room6ComputerAFrame == 4) {
		_clearTunes = true;
		_cues.push_back(kSoundCueRoom6Computer);
	}
	if (!draw(_work, _images[kRoom6ComputerABank + _state.room6ComputerAFrame - 1].icon, 89, 110))
		return false;
	nextFrame(_state.room6ComputerBCounter, _state.room6ComputerBFrame, 6, 6);
	if (!draw(_work, _images[kRoom6ComputerBBank + _state.room6ComputerBFrame - 1].icon, 72, 86))
		return false;
	const GraphicsColors &colors = _resources.colors();
	for (uint i = 0; i < 6; ++i) {
		const int x = 155 + 2 * turboRandom(_state.randomSeed, 6);
		const int y = 102 + 2 * turboRandom(_state.randomSeed, 8);
		_room.pixels[y * kScreenWidth + x] = turboRandom(_state.randomSeed, 2) ?
				colors.canonicalIndicatorOff : colors.canonicalIndicatorOn;
	}
	copy(_room.pixels, _work, 77, 102, 7, 16);
	return true;
}

bool Route::moveActor() {
	if (!_ready)
		return false;
	CharacterState &character = _state.character;
	const uint16 dir = character.direction < kDirectionCount ? character.direction : (uint16)kDirectionNone;
	// Native MOVE cadence: one at fast, two at normal, three at slow.
	const uint16 cadence = character.speed < 11 ? 11 - character.speed : 0;
	_state.moved = ++_state.moveCounter >= cadence;
	if (_state.moved) {
		_state.moveCounter = 0;
		if (character.beeIn > kBeeInJar0 && character.beeIn < kBeeDeadInCylinder50)
			++_state.beeCounter;
	}
	const int x = character.x + directionDeltaX(dir), y = character.y + directionDeltaY(dir);
	const int sample = dir < kDirectionLeft ? 5 : dir >= kDirectionRight && dir <= kDirectionDownRight ? 7 : 2;
	const int foot = y + footOffset();
	_state.specialCode = (attribute(x + sample, foot) >> 1) & 7;
	const bool blocked = _state.flags[kFlagOnLadder] ? _state.specialCode == kLadderBlockedCode : !canWalk(x, foot, dir);
	if (blocked ||
			(_state.roomNumber == 19 && _state.flags[kFlagForcefieldsActive] && _state.specialCode == kForcefieldBarrierCode) ||
			(_state.specialCode == kSecurityBarrierCode && ((_state.roomNumber == 41 && _state.flags[kFlagStationGateClosed]) ||
			(_state.roomNumber == 42 && !_state.inventory[kInventoryBadge])))) {
		character.direction = kDirectionNone;
	} else if (_state.moved) {
		character.setPosition(x, y);
	}
	// COMSUBS repairs the previous actor before modifying room work, then
	// publishes the player followed by the updated room rectangles.
	const int oldX = (int16)_state.previousX - 1, oldY = (int16)_state.previousY - 2;
	copy(_room.pixels, _work, oldX, oldY, 13, 37);
	if (wordDistance(_state.previousX, character.x) > 1 || wordDistance(_state.previousY, character.y) > 2)
		copy(_room.pixels, _live, oldX, oldY + 1, 13, 36);
	_state.previousX = character.x;
	_state.previousY = character.y;
	Common::Rect panel;
	if (!updateScenery(panel))
		return false;
	if (character.direction && _state.moved && ++character.figureCount > (_state.inHub ? 8 : 7))
		character.figureCount = 1;
	if (!renderPlayerFigure(_figures, _state, _room, _work))
		return false;
	if (_state.roomNumber == 130 && _state.flags[kFlagTymakAlive] &&
			!compositeFigure3D(_room, _images[kTymakBank + _tymakFrame - 1].icon, _tymakX, _tymakY, 7, _work))
		return false;
	copy(_work, _live, (int16)character.x - 1, (int16)character.y - 2, 12, 37);
	if (!panel.isEmpty()) {
		restoreLiveFromWork(panel);
	} else if (_state.roomNumber == 79 || _state.roomNumber == 81 || _state.roomNumber == 82) {
		return drawProjectionWater(true);
	} else if (_state.roomNumber == 117) {
		copy(_work, _live, 125, 113, 10, 16);
		copy(_work, _live, 79, 33, 13, 13);
		copy(_work, _live, 144, 1, 8, 64);
	} else if (_state.roomNumber == 113) {
		publishNavigationComputer();
	} else if (_state.roomNumber == 111) {
		publishControlBeams();
	} else if (_state.roomNumber == 130) {
		copy(_work, _live, 151, 83, 3, 11);
		if (_state.flags[kFlagTymakAlive])
			copy(_work, _live, _tymakX - 1, _tymakY - 2, 24, 19);
	} else if (_state.roomNumber == 1) {
		publishBridge();
	} else if (_bedroom) {
		copy(_work, _live, _bedroom->mirrorX, _bedroom->mirrorY, _bedroom->sideMirror() ? 7 : 10, _bedroom->sideMirror() ? 31 : 24);
	} else if (_state.roomNumber == 39 && _state.flags[kFlagAntennaPowered]) {
		copy(_work, _live, 94, 109, 11, 14);
		if (_state.flags[kFlagMultiuse42])
			copy(_work, _live, 35, 100, 24, 46);
	} else if (_state.roomNumber == 19 && _state.flags[kFlagForcefieldsActive]) {
		publishExcavationField();
	} else if (_state.roomNumber == 48) {
		copy(_work, _live, 57, 73, 38, 6);
		copy(_work, _live, 58, 79, 35, 18);
	} else if (_state.roomNumber == 12 && _state.flags[kFlagMainEngineStarted] && _state.flags[kFlagSlimeAlive]) {
		copy(_work, _live, 86, 94, 14, 7);
	} else if (_state.roomNumber == 3) {
		publishFlightDeck();
	} else if (_state.roomNumber == 2) {
		publishAirlockStars();
	} else if (_state.roomNumber == 110) {
		if (_state.flags[kFlagGlittenAlive])
			copy(_work, _live, 65, 85, 29, 49);
		copy(_work, _live, 96, 88, 12, 10);
	} else if (_state.roomNumber == 70 || _state.roomNumber == 71) {
		const bool hall = _state.roomNumber == 70;
		if (hall && _state.flags[kFlagZeldAlive] && _zeldY)
			copy(_work, _live, _zeldX - 1, _zeldY - 1, 30, 36);
		copy(_work, _live, hall ? 96 : 63, hall ? 88 : 89, 12, 10);
	} else if (_state.roomNumber == 62) {
		copy(_work, _live, 16, 114, 7, 15);
		copy(_work, _live, 140, 113, 18, 20);
	} else if (_state.roomNumber == 52) {
		copy(_work, _live, 122, 122, 15, 4);
		copy(_work, _live, 131, 129, 6, 6);
	} else if (_state.roomNumber == 35) {
		copy(_work, _live, 75, 75, 8, 18);
		copy(_work, _live, 42, 98, 3, 21);
		copy(_work, _live, 11, 120, 9, 26);
	} else if (_state.roomNumber == 6) {
		copy(_work, _live, 89, 110, 8, 7);
		copy(_work, _live, 72, 86, 46, 14);
		copy(_work, _live, 77, 102, 7, 16);
	}
	return true;
}

bool Route::walkManually(uint16 direction, uint steps) {
	if (!steps)
		return true;
	_state.character.direction = _state.character.lastDirection = direction;
	// MOVEMANUAL runs MOVEIT without MOVE's input or speed delay.
	// Pace its drawing so intermediate poses reach the display.
	while (steps--) {
		do {
			if (!_host.waitRoomDeadline(_host._screenDeadline) || !moveActor())
				return false;
			_host.advanceScreenDeadline(_host.gameTime());
			_host.present();
		} while (!_state.moved);
	}
	_state.character.direction = kDirectionNone;
	return true;
}

bool Route::updateLadder() {
	CharacterState &character = _state.character;
	if (!_state.flags[kFlagOnLadder] && _state.specialCode == kLadderMountCode) {
		character.y -= 2;
		_state.flags[kFlagOnLadder] = true;
	} else if (_state.flags[kFlagOnLadder] && _state.specialCode == kLadderExitCode) {
		character.x += directionDeltaX(character.direction) * 8;
		character.y += directionDeltaY(character.direction) * 8;
		_state.flags[kFlagOnLadder] = false;
	} else if (_state.flags[kFlagOnLadder] && _state.specialCode == kLadderDropCode) {
		character.y += 4;
		character.direction = kDirectionNone;
		character.lastDirection = kDirectionDown;
		_state.flags[kFlagOnLadder] = false;
	} else {
		return true;
	}
	return moveActor();
}

bool Route::drawDoor(bool commit) {
	const IconData &frame = _images[_door->bank + _doorFrame - 1].icon;
	if (!commit && !_door->width)
		return draw(_live, frame, _door->x, _door->y);
	return draw(_room.pixels, frame, _door->x, _door->y) && draw(_work, frame, _door->x, _door->y);
}

bool Route::startDoor(byte code) {
	static const Door kShipDoors[] = {
		{0, 120, 68, 8, 72, kDoorApproachCode, 7},
		{0, 24, 70, 8, 69, kFirstDoorCode, 7},
		{7, 120, 69, 8, 69, kSecondDoorCode, 7},
		{0, 24, 66, 9, 72, kDoorApproachCode, 7},
		{kBridgePanelFrames, 119, 60, 10, 72, kDoorApproachCode, kBridgeDoorFrames},
		{0, 12, 70, 9, 70, kFirstDoorCode, kFlightDeckDoorFrames}
	};
	const bool opening = _doorCode == kSpecialNone;
	const byte edge = opening ? code : _doorCode;
	if (_state.roomNumber == 6 && (edge == kFirstDoorCode || edge == kSecondDoorCode))
		return beginDoor(kShipDoors[edge], opening);
	if (_state.roomNumber == 1 && edge == kDoorApproachCode)
		return beginDoor(kShipDoors[4], opening);
	if (_state.roomNumber == 3 && edge == kFirstDoorCode)
		return beginDoor(kShipDoors[5], opening);
	if ((_state.roomNumber == 5 || _state.roomNumber == 7) && edge == kDoorApproachCode)
		return beginDoor(kShipDoors[_state.roomNumber == 5 ? 0 : 3], opening);
	return true;
}

bool Route::beginDoor(const Door &door, bool opening) {
	_door = &door;
	_doorStep = opening ? -1 : 1;
	_doorFrame = opening ? door.frameCount - 1 : 2;
	_cues.push_back(opening ? kSoundCueOpenNormal : kSoundCueCloseNormal);
	return drawDoor();
}

bool Route::updateProximityDoor(byte code, const Door &door) {
	const bool opening = _doorCode == kSpecialNone && code == door.code;
	if (opening || (_doorCode == door.code && code == kSpecialNone)) {
		const SoundCueCode sound = opening ? kSoundCueOpenNormal : kSoundCueCloseNormal;
		if (!playDoorToCompletion(door.bank, door.frameCount, door.x, door.y, opening, sound, door.width, door.height))
			return false;
	}
	_doorCode = code;
	return true;
}

bool Route::updateDoorPair(byte code, uint bank, uint count, int x1, int y1, int x2, int y2) {
	// Only crossing between the floor and a door operates it.
	if (code != _doorCode && (!code || !_doorCode)) {
		const byte door = code ? code : _doorCode;
		if ((door == kFirstDoorCode || door == kSecondDoorCode) &&
				!playDoorToCompletion(door == kFirstDoorCode ? bank : bank + count, count,
						door == kFirstDoorCode ? x1 : x2, door == kFirstDoorCode ? y1 : y2, code != kSpecialNone,
						code ? kSoundCueOpenNormal : kSoundCueCloseNormal))
			return false;
	}
	_doorCode = code;
	return true;
}

bool Route::playDoorToCompletion(uint bank, uint count, int x, int y, bool opening, SoundCueCode sound,
		int width, int height, uint holdMs) {
	if (!publishCue(sound))
		return false;
	for (uint step = 1; step < count; ++step) {
		const IconData &frame = _images[bank + (opening ? count - 1 - step : step)].icon;
		// A native zero-width door draws live before MOVE. Other doors
		// update the scene and publish their work rectangle after MOVE.
		if (!width) {
			if (!draw(_live, frame, x, y))
				return false;
		} else if (!draw(_room.pixels, frame, x, y) || !draw(_work, frame, x, y)) {
			return false;
		}
		if (!(holdMs ? _host.roomHold(holdMs) : waitForStep()))
			return false;
		if (width)
			copy(_work, _live, x, y, width < 0 ? frame.width / 2 : width, height < 0 ? frame.height : height);
	}
	const IconData &last = _images[bank + (opening ? 0 : count - 1)].icon;
	return draw(_room.pixels, last, x, y) && draw(_work, last, x, y);
}

bool Route::finishShipMove() {
	const uint16 room = _state.roomNumber;
	CharacterState &character = _state.character;
	if (room == 1) {
		if (!_state.flags[kFlagMultiuse41] && (int16)character.x > (int16)_state.right)
			character.room = 2;
		if (_state.flags[kFlagOnLadder] && (int16)character.y > (int16)_state.bottom)
			character.room = 5;
	} else if (room == 5 && !_state.flags[kFlagMultiuse41]) {
		if ((int16)character.x > (int16)_state.right)
			character.room = 6;
		if ((int16)character.y < (int16)_state.top)
			character.room = 1;
	} else if (room == 6) {
		if ((int16)character.x < (int16)_state.left)
			character.room = 5;
		if ((int16)character.x > (int16)_state.right)
			character.room = 7;
	} else if (room == 7) {
		if ((int16)character.x < (int16)_state.left)
			character.room = 6;
		if ((int16)character.y < (int16)_state.top)
			character.room = 4;
	}
	return (character.room == room && !_state.restored) || changeRoom();
}

bool Route::changeRoom(uint16 destination) {
	_state.character.room = destination;
	return changeRoom();
}

bool Route::changeRoom() {
	if (_state.gameOver)
		return true;
	// Native LOAD resumes the caller, but the destination has no predecessor.
	const uint16 from = _state.restored ? 0 : _state.roomNumber;
	_state.restored = false;
	_state.specialCode = kSpecialNone;
	_host.clearTunes(_host.gameTime());
	return enter(_state.character.room, from, false);
}

bool Route::waitForStep() {
	do {
		if (!_host.roomMove())
			return false;
		if (_state.restored) {
			// F6 suspends movement. Waiting for MOVED here can stall forever.
			// Unwind the old action before it can modify the restored game.
			_host._status.clear();
			if (changeRoom() && _host.publishRoomEffects())
				_host._roomReplaced = true;
			return false;
		}
	} while (!_state.moved);
	return true;
}

bool Route::finishRoomMove() {
	if (_state.restored || _state.character.room != _state.roomNumber)
		return changeRoom();
	return daemon();
}

bool Route::daemon() {
	if (++_state.turnCounter >= 50) {
		_state.turnCounter = 0;
		++_state.character.turns;
		if (_state.flags[kFlagHelmetWorn]) {
			const int16 oxygen = --_state.character.oxygen;
			if (oxygen <= 0)
				return outOfOxygen();
			if (oxygen == 250 || oxygen == 150) {
				const GameTextId lines[] = {
					kTextDaemonOxygenLowPrefix,
					oxygen == 250 ? kTextDaemonOxygen250 : kTextDaemonOxygen150
				};
				if (!_host.readRoomLines(lines, ARRAYSIZE(lines)) || !showEquipmentWarning(0))
					return false;
			} else if (oxygen == 60) {
				if (!_host.readRoomPassage(kTextDaemonOxygen60First, 3) || !showEquipmentWarning(0))
					return false;
			}
		}
		// Each battery warning returns from DEAMONS after its acknowledgment.
		if (_state.flags[kFlagMagnetOn]) {
			const uint16 power = --_state.character.magnetPower;
			if (power == 20 || power == 0)
				return batteryWarning(false);
		}
		if (_state.flags[kFlagLampOn]) {
			const uint16 power = --_state.character.lampPower;
			if (power == 20 || power == 0)
				return batteryWarning(true);
		}
	}
	const bool pressurized = isRoomPressurized(_state.character.room, _state);
	if (_state.flags[kFlagHelmetWorn] || pressurized) {
		_state.decompressionCount = 0;
	} else {
		if (!_state.decompressionCount)
			_state.decompressionCount = 1;
		if (_state.moved)
			_state.decompressionCount += _state.character.room == 130 ? 3 : 1;
		if (decompressing())
			return true;
	}
	return updateBee(pressurized);
}

bool Route::move(bool voiceActive) {
	if (!_ready)
		return false;
	if (_tunnel)
		return moveTunnel(voiceActive);
	if (_bottle == kTakeBottle || _bottle == kReturnBottle)
		return finishRackBottle();
	if (_bottle == kFillBottle) {
		_bottle = kNoBottleAction;
		return _state.restored || moveActor();
	}
	if (!_state.restored && !moveActor())
		return false;
	if (_door) {
		if (_state.restored)
			return changeRoom();
		if (!_state.moved)
			return true;
		copy(_work, _live, _door->x, _door->y, _door->width, _door->height);
		if (_doorFrame == (_doorStep < 0 ? 1 : _door->frameCount)) {
			if (!drawDoor(true))
				return false;
			if (_state.roomNumber != 52)
				_doorCode = _doorStep < 0 ? _door->code : 0;
			_door = nullptr;
			if (_state.roomNumber == 50 || _state.roomNumber == 52)
				return finishObservatoryMove();
			if (_state.roomNumber == 41)
				return finishStationGateMove();
			if (_state.roomNumber == 42)
				return finishPersonnelOfficeMove();
			if (_state.roomNumber == 48)
				return finishSecurityOfficeMove();
			if (_state.roomNumber == 62)
				return finishLaboratoryMove();
			if (_state.roomNumber == 2 || _state.roomNumber == 3)
				return true; // These rooms resume the command tail after the door.
			return finishShipMove();
		}
		_doorFrame += _doorStep;
		return drawDoor();
	}
	if (_state.restored || _state.character.room != _state.roomNumber) {
		if (_state.roomNumber == 75)
			_state.flags[kFlagMultiuse41] = false;
		return changeRoom();
	}
	if (_state.inHub)
		return finishHubMove();
	if (_state.roomNumber == 130)
		return moveMine(voiceActive);
	if (_state.roomNumber == 37)
		return moveKarikHall();
	if ((_state.roomNumber >= 79 && _state.roomNumber <= 83) ||
			(_state.roomNumber >= 140 && _state.roomNumber <= 144))
		return moveProjection();
	if (_state.roomNumber == 77 || _state.roomNumber == 78)
		return moveBreltPassage();
	if (_state.roomNumber == 75) {
		if ((int16)_state.character.y < (int16)_state.top) {
			_state.character.room = _state.flags[kFlagMultiuse41] ? 45 : 108;
			_state.flags[kFlagMultiuse41] = false;
			return changeRoom();
		}
		return daemon();
	}
	if (_state.roomNumber == 39)
		return moveAntenna();
	if (_bedroom) {
		const int16 y = _state.character.y;
		if (_bedroom->exitsAtTop() ? y < (int16)_state.top : y > (int16)_state.bottom)
			return changeRoom(_bedroom->hall);
		return daemon();
	}
	if (isCrewQuarters(_state.roomNumber))
		return moveQuarters();
	if (_state.roomNumber == 99 || _state.roomNumber == 100)
		return moveResidencePassage();
	if (_state.roomNumber == 36)
		return moveCommunicationsAirlock();
	if (_state.roomNumber == 38) {
		CharacterState &actor = _state.character;
		if (actor.y > _state.bottom || actor.y < _state.top)
			return changeRoom(actor.y > _state.bottom ? 15 : 39);
		return daemon();
	}
	if (_state.roomNumber == 31) {
		if (_state.character.y <= _state.top)
			return changeRoom(29);
		return daemon() && (decompressing() || _state.specialCode != kDisintegratorGooCode || dissolveInGoo());
	}
	if (_state.roomNumber == 86)
		return daemon();
	if (_state.roomNumber == 125)
		return moveShaftControl();
	if (_state.roomNumber == 126)
		return moveLadderRoom();
	if (_state.roomNumber == 115)
		return moveCrackedPassage();
	if (_state.roomNumber == 117)
		return moveMachinery();
	if (_state.roomNumber >= 118 && _state.roomNumber <= 122)
		return moveMaintenancePassage();
	if (_state.roomNumber == 109 || _state.roomNumber == 112) {
		CharacterState &actor = _state.character;
		if (_state.roomNumber == 109) {
			if ((int16)actor.x < (int16)_state.left)
				actor.room = 34;
			if ((int16)actor.x > (int16)_state.right)
				actor.room = 110;
		} else if ((int16)actor.y > (int16)_state.bottom) {
			actor.room = 125;
		}
		return actor.room == _state.roomNumber ? daemon() : changeRoom();
	}
	if (_state.roomNumber == 84)
		return moveMotorRoom();
	if (_state.roomNumber == 110)
		return moveGlittenHall();
	if (_state.roomNumber == 70 || _state.roomNumber == 71)
		return moveZeldRoom();
	if (_state.roomNumber == 62 || _state.roomNumber == 63)
		return moveLaboratory();
	if (_state.roomNumber == 41)
		return moveStationGate();
	if (_state.roomNumber == 50 || _state.roomNumber == 52)
		return moveObservatory();
	if (_state.roomNumber == 42)
		return movePersonnelOffice();
	if (_surface) {
		if (_state.roomNumber == 19 && _state.flags[kFlagForcefieldsActive])
			updateFieldContact(voiceActive);
		return moveSurface();
	}
	if (_state.roomNumber == 6 || _state.roomNumber == 48)
		advanceComputerSound(true);
	if (_state.roomNumber == 48)
		return moveSecurityOffice();

	// These rooms service the daemon before checking exits and doors.
	const uint16 room = _state.roomNumber;
	if ((room == 1 || room == 5 || room == 7 || room == 149) && !updateLadder())
		return false;
	if (!daemon())
		return false;
	if (decompressing())
		return true;

	if (room == 2)
		return finishAirlockMove();
	if (room == 4)
		return moveEnginePit();
	if (room == 35)
		return moveRadioRoom();
	if (room == 55 || room == 56 || room == 59)
		return moveGreenhouse();
	if (room == 57)
		return moveSpiderRoom();
	if (room == 68)
		return moveOperationsAccess();
	if (room == 73)
		return (int16)_state.character.y >= (int16)_state.top || changeRoom(71);
	if (room == 105)
		return moveMagnetRoom();
	if (room == 111)
		return moveEngineControl();
	if (room == 113)
		return moveNavigationRoom();
	if (room == 129 || room == 131)
		return moveMineAccess();
	if (room >= 136 && room <= 138)
		return moveKitchen();
	if (room == 149) {
		CharacterState &actor = _state.character;
		if (actor.y <= _state.top)
			actor.room = 24;
		else if (actor.y >= _state.bottom)
			actor.room = 126;
		return actor.room == 149 || changeRoom();
	}
	if (room == 3 && (int16)_state.character.x < (int16)_state.left)
		return changeRoom(2);
	const byte code = actorSpecial();
	if (!_doorCode || !code) {
		if (!startDoor(code))
			return false;
		if (_door)
			return true;
	}
	_doorCode = code;
	return finishShipMove();
}

SoundCueCode Route::takeCue() {
	if (_cues.empty())
		return kSoundCueNone;
	SoundCueCode cue = _cues.front();
	_cues.remove_at(0);
	return cue;
}

bool Route::takeClearTunes() {
	const bool result = _clearTunes;
	_clearTunes = false;
	return result;
}

GameTextId Route::farText() {
	static const GameTextId kTooFarReplies[] = { kTextFarSayFirst, kTextFarSaySecond, kTextFarSayThird };
	return kTooFarReplies[turboRandom(_state.randomSeed, ARRAYSIZE(kTooFarReplies))];
}

void Route::advanceComputerSound(bool powered) {
	if (--_state.computerSoundCountdown)
		return;
	_state.computerSoundCountdown = 50 + turboRandom(_state.randomSeed, 50);
	if (powered) {
		_state.pendingComputerSeed = _host.sampleSeed();
		_state.randomSeed = SoundCueLibrary::generateComputerNotes(_state.pendingComputerSeed, nullptr);
		_cues.push_back(kSoundCueComputer);
	}
}

bool Route::publishCue(SoundCueCode cue) {
	if (cue != kSoundCueNone)
		_cues.push_back(cue);
	return _host.publishRoomEffects();
}

bool Route::scoreAndPublish(uint points, uint index) {
	scoreOnce(points, index);
	return _host.publishRoomEffects();
}

void Route::scoreOnce(uint points, uint index) {
	if (!_state.character.scored[index]) {
		_state.character.scored[index] = true;
		_state.character.score += points;
		_state.pendingScoreFeedback = true;
		_cues.push_back(kSoundCueScore);
	}
}

bool Route::fallbackReply(const ParsedCommand &parsed) {
	// A room may display a reply and still fall through to the script.
	if (!_host._lines.empty() || busy())
		return true;
	GameTextId reply;
	if (parsed.matches("EAT")) {
		reply = (GameTextId)(kTextFallbackEatFirst + turboRandom(_state.randomSeed, 3));
	} else if (parsed.matches("EXAM")) {
		reply = (GameTextId)(kTextFallbackExamineFirst + turboRandom(_state.randomSeed, 3));
	} else if (parsed.matches("TAKE")) {
		reply = (GameTextId)(kTextFallbackTakeFirst + turboRandom(_state.randomSeed, 3));
	} else if (parsed.matches("GO") ||
			parsed.matches("CLIMB") || parsed.matches("SWIM")) {
		reply = kTextFallbackDoItYourself;
	} else {
		reply = (GameTextId)(kTextFallbackGeneralFirst + turboRandomRealScaled(_state.randomSeed, 5));
	}
	return _host.readRoomPassage(reply, 1);
}

bool Route::command(ParsedCommand &parsed) {
	_host._lines.clear();
	if (!_ready || busy())
		return false;
	const CharacterState &character = _state.character;
	// ROOM40 calls CHECKCOM directly, even for the pressure panel.
	const bool tunnelCommands = _tunnel && _state.roomNumber != 40;
	if (_state.roomNumber == 1) {
		return bridgeCommand(parsed);
	} else if (_state.roomNumber == 2) {
		return airlockCommand(parsed);
	} else if (_state.roomNumber == 5) {
		return podCommand(parsed);
	} else if (_state.roomNumber == 12) {
		return landingCommand(parsed);
	} else if (_state.roomNumber == 39) {
		return antennaCommand(parsed);
	} else if (_state.roomNumber == 15) {
		return antennaBoxCommand(parsed);
	} else if (_state.roomNumber == 3) {
		return shuttleCommand(parsed);
	} else if (_state.roomNumber == 4) {
		if (parsed.matches("LOOK PANEL") || parsed.matches("LOOK STATUS"))
			return sayOverRoomWork(kTextRoom4PanelStatusFirst, 3);
	} else if (isCrewQuarters(_state.roomNumber)) {
		if (parsed.matches("PRESS BUTTON"))
			return pressQuartersButton();
	} else if (_bedroom) {
		return bedroomCommand(parsed);
	} else if (_state.roomNumber == 86) {
		if (_state.flags[kFlagReturnToEarthActive] && (parsed.matchesExactly("LOOK") ||
				parsed.matches("LOOK AROUND") || parsed.matches("LOOK ROOM")))
			return sayOverRoomWork(kTextRoom86LookRoomFirst, 5);
		if (parsed.matches("LOOK ENGINES"))
			return sayOverRoomWork(kTextRoom86LookEngines);
	} else if (_state.roomNumber == 31) {
		if (parsed.matches("PRESS BUTTON") &&
				!parsed.matches("UP") && !parsed.matches("DOWN")) {
			byte selection;
			if (!_host.roomMenu(kTextRoom31ButtonMenuFirst, kTextRoom31ButtonMenuSecond, 2, 5, 5, selection))
				return false;
			if (!selection)
				return true;
			if (!parsed.addWord(selection == 1 ? "UP" : "DOWN"))
				return false;
		}
	} else if (_state.roomNumber == 21) {
		return skylightCommand(parsed);
	} else if (_state.roomNumber == 19) {
		return excavationCommand(parsed);
	} else if (_state.roomNumber == 41) {
		return stationGateCommand(parsed);
	} else if (_state.roomNumber == 75) {
		return elevatorCommand(parsed);
	} else if (_state.roomNumber == 131) {
		return mineStoreCommand(parsed);
	} else if (_state.roomNumber == 37) {
		return karikCommand(parsed);
	} else if (_state.roomNumber == 73) {
		return torchRoomCommand(parsed);
	} else if (_state.roomNumber == 141 || _state.roomNumber == 144) {
		if (parsed.matchesExactly("LOOK")) {
			const bool east = _doorCode == kFirstDoorCode;
			const GameTextId first = _state.roomNumber == 141 ?
					(east ? kTextRoom141LookVisibleFirst : kTextRoom141LookHidden) :
					(east ? kTextRoom144LookVisibleFirst : kTextRoom144LookHidden);
			return sayOverRoomWork(first, east ? 2 : 1);
		}
	} else if (_state.roomNumber == 80 || _state.roomNumber == 83) {
		if (parsed.matches("LOOK DOOR")) {
			const bool visible = _doorCode == kFirstDoorCode;
			const GameTextId first = _state.roomNumber == 80 ?
					(visible ? kTextRoom80DoorCodeOneFirst : kTextRoom80DoorOtherCodeFirst) :
					(visible ? kTextRoom83DoorCodeOneFirst : kTextRoom83DoorOtherCodeFirst);
			return sayOverRoomWork(first, 2);
		}
	} else if (_state.roomNumber == 77 || _state.roomNumber == 78) {
		return breltPassageCommand(parsed);
	} else if (_state.roomNumber == 130) {
		return mineCommand(parsed);
	} else if (_state.roomNumber == 52) {
		return observatoryCommand(parsed);
	} else if (_state.roomNumber == 42) {
		return personnelOfficeCommand(parsed);
	} else if (_state.roomNumber == 125 && parsed.matches("PRESS BUTTON")) {
		return toggleShaftControlDoor();
	} else if (_state.roomNumber == 126) {
		return ladderRoomCommand(parsed);
	} else if (_state.roomNumber == 115) {
		return crackCommand(parsed);
	} else if (_state.roomNumber == 117) {
		return machineryCommand(parsed);
	} else if (_state.roomNumber == 120) {
		return cableCommand(parsed);
	} else if (_state.roomNumber == 113) {
		return navigationCommand(parsed);
	} else if (_state.roomNumber == 109 || _state.roomNumber == 112) {
		return oxygenValveCommand(parsed);
	} else if (_state.roomNumber == 84) {
		return motorRoomCommand(parsed);
	} else if (_state.roomNumber == 105) {
		return magnetRoomCommand(parsed);
	} else if (_state.roomNumber == 111) {
		return engineControlCommand(parsed);
	} else if (_state.roomNumber == 110) {
		return glittenCommand(parsed);
	} else if (_state.roomNumber == 35) {
		return radioRoomCommand(parsed);
	} else if (_state.roomNumber == 70 || _state.roomNumber == 71) {
		return zeldCommand(parsed);
	} else if (_state.roomNumber >= 136 && _state.roomNumber <= 138) {
		return kitchenCommand(parsed);
	} else if (_state.roomNumber == 55 || _state.roomNumber == 56 || _state.roomNumber == 59) {
		return greenhouseCommand(parsed);
	} else if (_state.roomNumber == 62 || _state.roomNumber == 63) {
		return laboratoryCommand(parsed);
	} else if (_state.roomNumber == 48) {
		return securityOfficeCommand(parsed);
	} else if (tunnelCommands && parsed.matches("LOOK WALL")) {
		return _host.readRoomPassage(kTextTunnelWallFirst, 2);
	} else if (tunnelCommands && _tunnel->doorX && parsed.matches("LOOK AIRLOCK")) {
		return _host.readRoomPassage(kTextTunnelAirlock, 1);
	} else if (tunnelCommands && parsed.matches("LOOK PANEL")) {
		if (!atPosition(_tunnel->panelX, 90, 8))
			return _host.readRoomPassage(farText(), 1);
		const bool pressurized = isRoomPressurized(character.room, _state);
		const GameTextId panel[] = {
			kTextTunnelPanelPrefix,
			pressurized ? kTextTunnelPressurized : kTextTunnelVacuum,
			character.room == 34 && !_state.flags[kFlagGlittenAlive] ? kTextTunnelRoom34OxygenWarning :
					pressurized ? kTextTunnelPressureSuffix : kTextTunnelVacuumSuffix
		};
		if (!_host.readRoomLines(panel, ARRAYSIZE(panel)))
			return false;
		for (const char *p = _tunnel->label; *p; ++p)
			_host._lines[0].push_back(*p);
		return true;
	} else if (_state.roomNumber == 7 && (parsed.matches("TAKE OXYGEN") ||
			parsed.matches("FILL BOTTLE") || parsed.matches("CONNECT BOTTLE VALVE"))) {
		if (!_state.inventory[kInventoryOxygenBottle])
			return _host.readRoomPassage(kTextRoom7MissingBottle, 1);
		if (!atPosition(42, 117, 5))
			return _host.readRoomPassage(farText(), 1);
		if (_state.flags[kFlagHelmetWorn])
			return _host.readRoomPassage(kTextRoom7HelmetRefusalFirst, 4);
		eraseActor(_live);
		const GameTextId fill[] = {
			kTextRoom7FillPrefix,
			(int16)character.oxygen < 1000 ? kTextRoom7FilledBottle : kTextRoom7FullBottle
		};
		if (!drawHeld(_live, "R7FILL", 40, 113) || !_host.readRoomLines(fill, ARRAYSIZE(fill)))
			return false;
		scoreOnce(8, kScoreFillOxygenBottle);
		_bottle = kFillBottle;
		return true;
	}
	return commonCommand(parsed);
}

bool Route::commonCommand(const ParsedCommand &parsed) {
	const CharacterState &character = _state.character;
	if (parsed.matchesExactly("WEAR HELMET") || parsed.matches("PUT HELMET ON"))
		return _host.helmet(true);
	if (parsed.matchesExactly("REMOVE HELMET") || parsed.matches("TAKE HELMET OFF"))
		return _host.helmet(false);
	if (parsed.matches("SOUND")) {
		const bool on = parsed.matchesExactly("SOUND ON");
		const bool off = parsed.matchesExactly("SOUND OFF");
		_state.soundOn = on || (!off && !_state.soundOn);
		if (off)
			_host.clearTunes(_host.gameTime());
		const GameTextId status = on ? kTextGlobalSoundOn : off ? kTextGlobalSoundOff :
				_state.soundOn ? kTextGlobalSoundToggleOn : kTextGlobalSoundToggleOff;
		if (!_host.text(status, _host._status))
			return false;
		if (!on && !off && !_state.soundOn)
			_host.clearTunes(_host.gameTime());
		return true;
	}
	if (parsed.matchesExactly("SCORE"))
		return _host.formatScoreStatus();
	if (parsed.matchesExactly("VOLUME"))
		return selectVolume();
	if (parsed.matches("EAT CAKE")) {
		if (!_state.inventory[kInventoryCake])
			return sayOverRoomWork(kTextGlobalEatCakeMissing);
		if (_state.flags[kFlagHelmetWorn])
			return sayOverRoomWork(kTextGlobalEatCakeHelmetFirst, 5);
		if (_state.flags[kFlagCakeEaten])
			return sayOverRoomWork(kTextGlobalEatCakeRepeatFirst, 5);
		if (!_host.readRoomPassage(kTextGlobalEatCakeFirst, 8))
			return false;
		_state.flags[kFlagCakeEaten] = true;
		if (!waitOverRoomWork(0, false))
			return false;
		if (_state.flags[kFlagCakeEaten] && _state.inventory[kInventoryCake]) {
			_state.inventory[kInventoryCake] = false;
			scoreOnce(5, kScoreEatCake);
		}
		return true;
	}
	if (parsed.matches("STRIP WIRE")) {
		if (!_state.inventory[kInventoryWire])
			return _host.readRoomPassage(kTextGlobalStripWireMissing, 1);
		if (!_state.inventory[kInventoryCutters])
			return _host.readRoomPassage(kTextGlobalActionRefusal, 2);
		if (_state.flags[kFlagWireStripped])
			return _host.readRoomPassage(kTextGlobalWireAlreadyStripped, 1);
		if (!_host.readRoomPassage(kTextGlobalStripWireFirst, 3))
			return false;
		_state.flags[kFlagWireStripped] = true;
		return true;
	}
	const bool lampOn = parsed.matches("TURN LAMP ON");
	if (lampOn || parsed.matches("TURN LAMP OFF")) {
		GameTextId message;
		uint count = 1;
		if (!_state.inventory[kInventoryLamp]) {
			message = kTextGlobalLampMissing;
		} else if (lampOn && _state.flags[kFlagLampOn]) {
			message = kTextGlobalLampAlreadyOn;
		} else if (lampOn && !character.lampPower) {
			message = kTextGlobalLampDepleted;
		} else if (lampOn) {
			message = kTextGlobalLampOnFirst;
			count = 3;
		} else {
			message = _state.flags[kFlagLampOn] ? kTextGlobalLampOff : kTextGlobalLampAlreadyOff;
		}
		if (!_host.readRoomPassage(message, count))
			return false;
		if (message == kTextGlobalLampOnFirst || message == kTextGlobalLampOff)
			_state.flags[kFlagLampOn] = lampOn;
		return true;
	}
	bool handled = false;
	if (!magnetCommand(parsed, handled))
		return false;
	if (handled)
		return true;
	if (!beeCommand(parsed, handled))
		return false;
	if (handled)
		return true;
	if (parsed.matches("SHOOT") && !parsed.matches("LASER") &&
			!parsed.matches("GUN"))
		return sayOverRoomWork(kTextGlobalShootUnspecifiedFirst, 2);
	if (parsed.matches("LOAD GUN")) {
		const GameTextId refusal[] = {kTextGlobalActionRefusal, kTextGlobalLoadGunRefusal};
		return _host.readRoomLines(refusal, ARRAYSIZE(refusal)) && waitOverRoomWork(0, false);
	}
	if (parsed.matches("CLIP GUN"))
		return sayOverRoomWork(kTextGlobalClipGunRefusal);
	if (!examineInventory(parsed, handled))
		return false;
	if (handled)
		return true;
	bool matched;
	const RoomResponseData *response = parsed.executeRoom(_script, (int16)character.x, (int16)character.y, matched);
	if (!response)
		return fallbackReply(parsed);
	if (matched) {
		const Common::Array<byte> &text = response->text;
		uint start = 0;
		for (uint i = 0; i <= text.size(); ++i) {
			if (i < text.size() && text[i] != '\n')
				continue;
			if (i > start)
				_host._lines.push_back(Common::Array<byte>(text.data() + start, i - start));
			start = i + 1;
		}
		return fallbackReply(parsed);
	}
	return _host.readRoomPassage(farText(), 1);
}

Common::Rect Route::eraseActor(Common::Array<byte> &frame) const {
	if (!_ready || frame.size() != _room.pixels.size())
		return Common::Rect();
	return copy(_room.pixels, frame, (int16)_state.character.x, (int16)_state.character.y, 10, 33);
}

bool Route::dismiss() {
	if (_bottle == kTakeBottle || _bottle == kReturnBottle)
		return dismissRackBottle();
	if (_bottle == kFillBottle) {
		_state.character.oxygen = 1000;
		copy(_room.pixels, _live, 40, 113, 11, 37);
	}
	return true;
}

} // End of namespace Earthrise
