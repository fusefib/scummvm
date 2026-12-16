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

#include "earthrise/opening.h"

#include "earthrise/earthrise.h"
#include "earthrise/game_data.h"
#include "earthrise/game_state.h"
#include "earthrise/input.h"
#include "earthrise/resident_ui.h"
#include "earthrise/route.h"

#include "audio/audiostream.h"
#include "audio/mixer.h"
#include "common/system.h"
#include "common/util.h"

// ROOM5 suspended-animation pod, opening pages and return to the pod.

namespace Earthrise {

namespace {

void publish(OSystem &system, const Common::Array<byte> &frame, bool changed = true) {
	if (changed)
		system.copyRectToScreen(frame.data(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
	system.updateScreen();
}

bool quitEvent(const Common::Event &event) {
	return event.type == Common::EVENT_QUIT || event.type == Common::EVENT_RETURN_TO_LAUNCHER;
}

int halfEven(uint length) {
	const uint half = length / 2;
	return half + (length % 2 && half % 2 ? 1 : 0);
}

} // End of anonymous namespace

bool drawBootstrapNotice(Common::Array<byte> &frame, const ResidentUIRenderer &ui,
		const GraphicsColors &colors, const GameTextCatalog &catalog) {
	Common::Array<byte> text;
	if (!ui.loaded() || frame.size() != kScreenWidth * kScreenHeight ||
			!catalog.read(kTextBootstrapNotice, text) ||
			text.size() != 14)
		return false;
	for (uint i = 0; i < text.size(); ++i)
		ui.drawGlyph(frame, text[i], 13 + i, 6, colors.statusText, 0);
	return true;
}

Common::Rect drawSayWindow(Common::Array<byte> &frame, const ResidentUIRenderer &ui,
		const Common::Array<Common::Array<byte> > &lines, const SayColors &colors, int topRow) {
	uint length = 0;
	for (uint i = 0; i < lines.size(); ++i)
		length = MAX(length, MIN<uint>(lines[i].size(), kSayMaximumCharacters));
	const int left = 18 - halfEven(length);
	const int top = topRow > 0 ? topRow : 11 - halfEven(lines.size());
	const int width = length + 4;
	const int height = lines.size() + 2;
	if (!ui.loaded() || frame.size() != kScreenWidth * kScreenHeight ||
			left < 0 || top < 0 || left + width > 40 || top + height > 25)
		return Common::Rect();
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			byte glyph = ' ';
			byte color = colors.border;
			if (y == 0) {
				glyph = x == 0 ? 0xC9 : x == width - 1 ? 0xBB : 0xCD;
			} else if (y == height - 1) {
				glyph = x == 0 ? 0xC8 : x == width - 1 ? 0xBC : 0xCD;
			} else if (x == 0 || x == width - 1) {
				glyph = 0xBA;
			} else {
				color = colors.foreground;
				if (x >= 2 && x < width - 2 && (uint)(x - 2) < lines[y - 1].size())
					glyph = lines[y - 1][x - 2];
			}
			ui.drawGlyph(frame, glyph, left + x, top + y, color, colors.background);
		}
	}
	return Common::Rect(left * 8, top * 8, (left + width) * 8, (top + height) * 8);
}

OpeningResult Opening::poll(Common::EventManager &events, Common::Queue<Common::Event> &keys,
		bool *accepted, PollMode mode) {
	Common::Event event;
	for (;;) {
		const bool haveEvent = events.pollEvent(event);
		if (haveEvent && quitEvent(event))
			return kOpeningQuit;
		if (haveEvent && (!_active || mode == kKeepKeys) && isMovementInput(event))
			keys.push(event);
		// A synchronous host load may replace ROOM5 even on an empty poll.
		if (!_active)
			return kOpeningReplaced;
		if (!haveEvent)
			return kOpeningCompleted;
		if (!accepted)
			continue;
		byte ascii;
		uint16 scanCode;
		if (mode == kNotice ? isMovementInput(event) && !event.kbdRepeat :
				readModalKey(event, ascii, scanCode) && acceptsSayItInput(ascii, scanCode)) {
			*accepted = true;
			return kOpeningCompleted;
		}
	}
}

OpeningResult Opening::runRoom5(Route &route, OSystem &system, Audio::Mixer *mixer,
		Audio::SoundHandle &handle, const SoundCueLibrary &cues,
		SoundSequencer &sequencer, SoundOutputMode mode, Common::Queue<Common::Event> &keys,
		const ResidentUIRenderer &ui, const GameTextCatalog &catalog, uint32 noticeDeadline) {
	GameState &state = route._state;
	const ResourceManager &resources = route._resources;
	if (state.roomNumber != 5 || !state.initialRun || !state.flags[kFlagMultiuse41] ||
			route._live.size() != kScreenWidth * kScreenHeight ||
			route._work.size() != route._live.size() || route._room.pixels.size() != route._live.size())
		return kOpeningFailed;
	const byte black = canonicalBlack(resources.graphicsProfile());
	memset(route._live.data(), black, route._live.size());
	// VOL0C:04C8..0589 loads every OFF before drawing at its stored origin.
	{
		static const byte kOffImageWidths[] = {24, 128, 22, 4, 16};
		static const byte kOffImageHeights[] = {7, 3, 7, 3, 13};
		IconData off[5];
		for (uint i = 0; i < ARRAYSIZE(off); ++i) {
			if (!route.loadValidatedIcon(off[i], numberedResourceName("R5OFF", i + 1), "VOLUME0",
					kOffImageWidths[i], kOffImageHeights[i], 1, false))
				return kOpeningFailed;
		}
		for (uint i = 0; i < ARRAYSIZE(off); ++i) {
			if (!route.draw(route._live, off[i], off[i].x / 2, off[i].y))
				return kOpeningFailed;
		}
	}
	IconData spinners[6];
	for (uint i = 0; i < ARRAYSIZE(spinners); ++i) {
		if (!route.loadValidatedIcon(spinners[i], numberedResourceName("R5PD", i + 1), "VOLUME0", 8, 7, 1, false))
			return kOpeningFailed;
	}

	static const byte kLinesPerPage[] = {2, 3, 3, 1, 1};
	route._doorCode = 1;
	uint textIndex = 0;
	Common::Array<byte> display;
	_active = true;
	OpeningResult result = kOpeningCompleted;
	bool dismissed = false;
	for (;;) {
		result = poll(*system.getEventManager(), keys, &dismissed, kNotice);
		if (result != kOpeningCompleted)
			return result;
		const int32 remaining = (int32)(noticeDeadline - system.getMillis());
		if (dismissed || remaining <= 0)
			break;
		system.delayMillis(MIN<int32>(10, remaining));
	}

	for (uint page = 0; page < ARRAYSIZE(kLinesPerPage); ++page) {
		if (page == 3) {
			route.restoreLiveFromWork(Common::Rect(0, 0, kScreenWidth, 180));
		} else if (page == 4) {
			sequencer.clearTunes();
			if (mixer)
				mixer->stopHandle(handle);
		}
		Common::Array<Common::Array<byte> > lines(kLinesPerPage[page]);
		for (uint i = 0; i < lines.size(); ++i) {
			if (!catalog.read((GameTextId)(kTextRoom5WakeupFirst + textIndex++), lines[i])) {
				result = kOpeningFailed;
				break;
			}
		}
		if (result != kOpeningCompleted)
			break;
		if (page == 3) {
			if (!sequencer.start(cues, kSoundCueAlarm, mode)) {
				result = kOpeningFailed;
				break;
			}
			if (mixer) {
				Audio::AudioStream *alarm = makeSoundStream(sequencer.timeline(), 22050);
				if (!alarm) {
					result = kOpeningFailed;
					break;
				}
				mixer->stopHandle(handle);
				mixer->playStream(Audio::Mixer::kSFXSoundType, &handle, alarm);
			}
		}
		bool accepted = false;
		result = poll(*system.getEventManager(), keys, nullptr);
		if (result != kOpeningCompleted)
			break;
		Route::copyPlane(route._live, display);
		const Common::Rect window = drawSayWindow(display, ui, lines, resources.colors().accentSay, 1);
		if (window.isEmpty()) {
			result = kOpeningFailed;
			break;
		}
		// Draw an empty opening prompt without changing COMSTR or CUR.
		for (int x = 0; x < 40; ++x) {
			ui.drawGlyph(display, x == 0 ? '>' : x == 1 ? '_' : ' ', x, 23, 15, 0);
			if (x)
				ui.drawGlyph(display, ' ', x, 24, resources.colors().statusText, 0);
		}
		uint elapsed = 0;
		bool changed = true;
		while (!accepted) {
			result = poll(*system.getEventManager(), keys, &accepted);
			if (result != kOpeningCompleted || accepted)
				break;
			elapsed += 10;
			if (elapsed == 100) {
				elapsed = 0;
				if (++route._doorCode == 7)
					route._doorCode = 1;
				if (!route.draw(route._live, spinners[route._doorCode - 1], 68, 94)) {
					result = kOpeningFailed;
					break;
				}
				route.copy(route._live, display, 68, 94, 4, 7);
				changed = true;
			}
			sequencer.advance(10);
			publish(system, display, changed);
			changed = false;
			system.delayMillis(10);
		}
		if (result != kOpeningCompleted)
			break;
		route.restoreLiveFromWork(window);
	}
	display.clear();
	if (result != kOpeningCompleted) {
		_active = false;
		sequencer.stop();
		if (mixer)
			mixer->stopHandle(handle);
		return result;
	}
	// VOL0C:025A..039B reverses the five pod frames, holding each for
	// 100 ms without consuming the key belonging to the following MOVE.
	IconData scratch;
	if (!route.loadValidatedIcon(scratch, "R5IN", "VOLUME0", 50, 16, 1, false))
		return kOpeningFailed;
	for (int frame = 5; frame >= 1; --frame) {
		const IconData *pod = route.held(numberedResourceName("R5OPEN", frame));
		if (!pod || !route.draw(route._live, *pod, 32, 118))
			return kOpeningFailed;
		for (int elapsed = 0; elapsed < 100; elapsed += 10) {
			result = poll(*system.getEventManager(), keys, nullptr, kKeepKeys);
			if (result != kOpeningCompleted)
				return result;
			publish(system, route._live, elapsed == 0);
			system.delayMillis(10);
			sequencer.advance(10);
		}
	}
	if (!route.restorePodExit())
		return kOpeningFailed;
	if (mixer)
		mixer->stopHandle(handle);
	return kOpeningCompleted;
}

bool Opening::finishAfterMove(Route &route) {
	if (!_active || route._state.roomNumber != 5)
		return false;
	route.finishPodExit();
	route._state.initialRun = false;
	_active = false;
	return true;
}

bool Route::restorePodExit() {
	IconData out;
	if (!drawHeld(_room.pixels, "R5PAN6", 32, 118) ||
			!loadValidatedIcon(out, "R5OUT", "VOLUME0", 50, 16, 1, false) ||
			!draw(_room.pixels, out, 33, 122))
		return false;
	resetWorkFromRoom();
	_state.character.setPosition(_state.character.lastLocationX, _state.character.lastLocationY);
	return true;
}

void Route::finishPodExit() {
	copy(_work, _live, 33, 122, 25, 16);
	_state.flags[kFlagMultiuse41] = false;
}

bool Route::usePod(bool enter) {
	CharacterState &actor = _state.character;
	if (enter) {
		if (_state.flags[kFlagMultiuse41])
			return sayOverRoomWork(kTextRoom5AlreadyInside);
		if (ABS((int)actor.x - 40) > 8 || ABS((int)actor.y - 109) > 8)
			return sayOverRoomWork(farText());
		if (_state.flags[kFlagHelmetWorn])
			return sayOverRoomWork(kTextRoom5HelmetRefusalFirst, 2);
		actor.lastLocationX = actor.x;
		actor.lastLocationY = actor.y;
		actor.setPosition(137, 29);
		_state.flags[kFlagMultiuse41] = true;
	}
	IconData in;
	if (!loadValidatedIcon(in, "R5IN", "VOLUME0", 50, 16, 1, false))
		return false;
	if (enter) {
		resetWorkFromRoom();
		if (!_host.roomMove() || !draw(_live, in, 33, 122))
			return false;
	}
	for (uint i = 0; i < 5; ++i) {
		const uint frame = enter ? i + 1 : 5 - i;
		if (!drawHeld(_live, numberedResourceName("R5OPEN", frame), 32, 118) || !_host.roomHold(100))
			return false;
	}
	if (!enter) {
		if (!restorePodExit() || !_host.roomMove())
			return false;
		finishPodExit();
		return true;
	}
	if (!drawHeld(_work, "R5OPEN5", 32, 118) || !drawHeld(_room.pixels, "R5OPEN5", 32, 118))
		return false;
	// Native LOAD returns to the preceding MOVE. The pod reads the mission
	// flag from the current state only after the last frame.
	if (!_state.flags[kFlagReturnToEarthActive])
		return sayOverRoomWork(kTextRoom5ComfortFirst, 3, 2);
	if (!scoreAndPublish(10, kScoreFinishMissionInPod) || !sayOverRoomWork(kTextRoom5MissionFirst, 5))
		return false;
	return changeRoom(101);
}

bool Route::podCommand(const ParsedCommand &parsed) {
	if (parsed.matches("LAY DOWN") || parsed.matches("ENTER UNIT") ||
			parsed.matches("GET IN UNIT") || parsed.matches("USE UNIT"))
		return usePod(true);
	if (_state.flags[kFlagMultiuse41] && (parsed.matches("STAND") || parsed.matches("GET UP")))
		return usePod(false);
	if (parsed.matches("LOOK UNIT"))
		return _state.flags[kFlagMultiuse41] ? sayOverRoomWork(kTextRoom5LookUnitInside) : sayOverRoomWork(kTextRoom5LookUnitOutsideFirst, 5);
	return commonCommand(parsed);
}

} // End of namespace Earthrise
