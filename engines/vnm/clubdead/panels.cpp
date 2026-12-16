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

#include "vnm/clubdead/clubdead.h"
#include "common/events.h"
#include "common/stream.h"
#include "common/system.h"
#include "common/util.h"

namespace VNM {

namespace ClubDead {

bool ClubDeadEngine::openPanel(uint16 animation, uint16 still) {
	Graphics::ManagedSurface background;
	background.copyFrom(_screen.canvas());
	uint16 palette;
	if (!readWords(_art, animation, &palette, 1) || !_screen.palette(palette) ||
			!animate(animation, false, 0, background.rawSurface()))
		return false;
	_screen.canvas().copyRectToSurface(background.rawSurface(), 0, 0, Common::Rect(background.w, background.h));
	return _screen.still(still, true);
}

bool ClubDeadEngine::inventory() {
	uint16 bag[19], icons[5], clock[4];
	if (!readWords(_catalog, _tools[8], bag, ARRAYSIZE(bag)) ||
			!readWords(_catalog, bag[12], icons, ARRAYSIZE(icons)) ||
			!readWords(_catalog, _root[5], clock, ARRAYSIZE(clock)) ||
			!openPanel(bag[17], bag[4]) || !_screen.button(bag[5], kClose) ||
			!_screen.button(bag[6], kNone) || !_screen.button(bag[7], kNone) ||
			!_screen.button(bag[8], kNone) || !_screen.button(bag[14], kNone))
		return false;

	// The panel shows 28 of the 30 ordinary slots, plus Ready, In and Out.
	uint16 slots[1 + 31 * 5];
	if (!readWords(_catalog, icons[4], slots, ARRAYSIZE(slots)) || slots[0] != 31)
		return false;
	uint next = 0;
	for (uint i = 0; i < slots[0]; ++i) {
		const uint16 *cell = slots + 1 + i * 5;
		uint16 item;
		switch (cell[0]) {
		case 0:
			item = _scenario.readyItem;
			break;
		case 1:
			item = _scenario.inItem;
			break;
		case 2:
			item = _scenario.outItem;
			break;
		case 3:
			if (next >= ARRAYSIZE(_scenario.items))
				return false;
			item = _scenario.items[next++];
			break;
		default:
			return false;
		}
		if (item) {
			Common::ScopedPtr<Common::SeekableReadStream> data(_art.readResource(icons[3] + item));
			Graphic image;
			Graphics::Surface &dst = _screen.canvas();
			if (!data || image.readRaster(*data, false) || cell[1] + image.width > dst.w ||
					cell[2] + image.height > dst.h)
				return false;
			dst.copyRectToSurfaceWithKey(image.pixels.data(), image.width, cell[1], cell[2],
					image.width, image.height, 1);
		}
	}

	Common::Array<Frame> clamp, lamp;
	Graphic image;
	if (!readFrames(bag[9], clamp))
		return false;
	const Frame &jaw = _scenario.readyItem ? clamp.back() : clamp.front();
	if (!jaw.readImage(_art, image) || !jaw.draw(_screen.canvas(), image))
		return false;
	if (!_screen.button(clock[3], kNone) || (_scenario.inItem && !readFrames(bag[11], lamp)))
		return false;

	uint index = 0;
	uint32 start = getTotalPlayTime();
	while (!shouldQuit()) {
		if (!lamp.empty() && (int32)(getTotalPlayTime() - start) >= 0) {
			const Frame &frame = lamp[index];
			if (!frame.readImage(_art, image) || !frame.draw(_screen.canvas(), image))
				return false;
			start += frame.ticks * 1000 / 60;
			index = (index + 1) % lamp.size();
			// The spinner overlaps the top of the In arrows.
			if (!_screen.button(clock[3], kNone))
				return false;
		}
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			if (_screen.input(event) == kClose)
				return true;
		}
		_screen.present();
		_system->delayMillis(10);
	}
	return true;
}

bool ClubDeadEngine::chipman(Audio::SoundHandle &voice) {
	uint16 panel[14];
	if (!readWords(_catalog, _tools[9], panel, ARRAYSIZE(panel)) ||
			!openPanel(panel[12], panel[3]) || !_screen.button(panel[4], kClose) ||
			!_screen.button(panel[5], kNone) || !_screen.button(panel[6], kPlay))
		return false;

	const uint first = kPlay + 1;
	for (uint i = 0; i < _scenario.chips.size(); ++i) {
		const uint16 id = _scenario.chips[i];
		if (!_screen.button(panel[8] + id, first + id))
			return false;
	}

	bool selected[5] = {};
	bool playing = false;
	while (!shouldQuit()) {
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			const uint action = _screen.input(event);
			if (action == kClose)
				return true;
			if (action == kPlay)
				playing = true;
			if (action >= first) {
				selected[action - first] = !selected[action - first];
				_screen.toggleButton(action);
			}
		}

		// Play checked sockets from left to right. Listening to a chip
		// clears its selection but leaves it in the machine.
		if (playing && !_mixer->isSoundHandleActive(voice)) {
			playing = false;
			for (uint i = 0; i < ARRAYSIZE(selected); ++i) {
				if (!selected[i])
					continue;
				selected[i] = false;
				_screen.toggleButton(first + i);
				if (!playSound(panel[9] + i, &voice, Audio::Mixer::kSpeechSoundType))
					return false;
				playing = true;
				break;
			}
		}
		_screen.present();
		_system->delayMillis(10);
	}
	return true;
}

bool ClubDeadEngine::journal(Audio::SoundHandle &voice) {
	enum { kPrevious = kPlay + 1, kNext, kDownload, kHelp, kLink };
	uint16 pda[27], sounds[5];
	if (!readWords(_catalog, _tools[4], pda, ARRAYSIZE(pda)) ||
			!readWords(_catalog, pda[25], sounds, ARRAYSIZE(sounds)) || sounds[0] != 4 ||
			!openPanel(pda[24], pda[3]))
		return false;

	// An undownloaded entry occupies one extra page at the end.
	const Common::Array<uint16> &pages = _scenario.journal;
	const uint count = pages.size() + (_scenario.pendingEntry >= 0);
	if (!count)
		return false;
	bool first = true;
	uint page = _scenario.pendingEntry >= 0 ? pages.size() : _journalPage;
	while (!shouldQuit()) {
		const bool pending = page == pages.size();
		_screen.clearButtons();
		if ((!first && !_screen.still(pda[3], true)) || !_screen.button(pda[4], kPlay) ||
				!_screen.button(pda[5], kClose) || !_screen.button(pda[6], kHelp) ||
				!_screen.button(pda[7], kPrevious) || !_screen.button(pda[8], kNext) ||
				!_screen.button(pda[9], kDownload, 0, !pending) ||
				!_screen.slider(0, pda[10]) || !_screen.still(pending ? pda[15] : pda[11] + pages[page], true))
			return false;
		first = false;
		_screen.progress(page, count - 1);
		if (!pending) {
			_journalPage = page;
			const TimeDate date = Common::DateTime::int64ToTimeDate(_scenario.journalDates[page] * 60);
			const int hour = date.tm_hour % 12;
			const Common::String stamp = Common::String::format("%02d:%02d %s %02d/%02d",
					hour ? hour : 12, date.tm_min, date.tm_hour < 12 ? "am" : "pm", date.tm_mon + 1, date.tm_mday);
			if (!drawFields(pda + 26, 1, stamp))
				return false;
			const Common::Array<uint16> &links = _scenario.pageLinks[pages[page]];
			for (uint i = 0; i < links.size(); ++i) {
				if (!_screen.button(pda[12] + links[i], kLink + links[i]))
					return false;
			}
		}

		bool overlay = false;
		bool redraw = false;
		while (!redraw && !shouldQuit()) {
			Common::Event event;
			while (_eventMan->pollEvent(event)) {
				if (overlay && event.type == Common::EVENT_LBUTTONDOWN &&
						Common::Rect(201, 47, 442, 222).contains(event.mouse)) {
					_mixer->stopHandle(voice);
					redraw = true;
					break;
				}
				uint action = _screen.input(event);
				if (event.type == Common::EVENT_KEYDOWN && !event.kbdRepeat) {
					if (event.kbd.keycode == Common::KEYCODE_LEFT)
						action = kPrevious;
					if (event.kbd.keycode == Common::KEYCODE_RIGHT)
						action = kNext;
				}
				if (!action || (action == kPlay && pending) || (action == kPrevious && !page) ||
						(action == kNext && page + 1 >= count))
					continue;
				_mixer->stopHandle(voice);
				if (action == kClose)
					return playSound(sounds[2], nullptr);
				if (action == kPlay || action == kHelp) {
					const int sound = action == kHelp ? pda[21] : pda[19] + pages[page];
					if (!playSound(sound, &voice, Audio::Mixer::kSpeechSoundType))
						return false;
					continue;
				}
				if (action >= kLink) {
					const uint link = action - kLink;
					_scenario.visited[link] = true;
					const Scenario::Link &info = _scenario.links[link];
					if (info.voice >= 0 && !playSound(pda[13] + info.voice, &voice, Audio::Mixer::kSpeechSoundType))
						return false;
					overlay = info.overlay >= 0;
					if (overlay && !_screen.still(pda[18] + info.overlay, true))
						return false;
					continue;
				}
				uint cue;
				if (action == kDownload) {
					_scenario.download();
					cue = sounds[1];
				} else if (action == kPrevious) {
					--page;
					cue = sounds[3];
				} else {
					++page;
					cue = sounds[4];
				}
				if (!playSound(cue, nullptr))
					return false;
				redraw = true;
				break;
			}
			_screen.present();
			_system->delayMillis(10);
		}
	}
	return true;
}

bool ClubDeadEngine::mail(Audio::SoundHandle &voice) {
	uint16 panel[18], origin[4], counters[21], sounds[4];
	if (!readWords(_catalog, _tools[5], panel, ARRAYSIZE(panel)) ||
			!readWords(_catalog, panel[14], origin, ARRAYSIZE(origin)) ||
			!readWords(_catalog, panel[15], counters, ARRAYSIZE(counters)) || counters[0] != 20 ||
			!readWords(_catalog, panel[17], sounds, ARRAYSIZE(sounds)) || sounds[0] != 3 ||
			!openPanel(panel[8], panel[3]) || !_screen.button(panel[4], kClose) ||
			!_screen.button(panel[5], kNone) || !_screen.button(panel[6], kNextMessage) ||
			!_screen.button(panel[7], kPlay))
		return false;

	// The flashing count starts one pixel to the left of the films.
	const uint count = _scenario.messages.size();
	Common::Array<Frame> counter;
	Graphic image;
	if (!count || !readFrames(counters[MIN(count, 20U)], counter) ||
			!playSound(panel[10], &voice, Audio::Mixer::kSpeechSoundType))
		return false;

	bool announce = true;
	uint index = 0;
	uint frame = 0;
	uint action = kNone;
	uint32 next = getTotalPlayTime();
	while (!shouldQuit()) {
		if (action == kClose) {
			_scenario.closeMail();
			return playSound(sounds[3], nullptr);
		}
		if (action == kPlay || action == kNextMessage) {
			_mixer->stopHandle(voice);
			announce = false;
			if (action == kNextMessage)
				index = (index + 1) % count;
			const uint id = _scenario.messages[index];
			_scenario.readMessages[id] = true;
			const Common::Path path = readPath(_scenes, panel[13] + id);
			if (!playSound(sounds[action == kNextMessage ? 1 : 2], nullptr) ||
					!playFilm(_screen, path, kMessage, action, Common::Point(origin[2], origin[3])))
				return false;
			next = getTotalPlayTime();
			continue;
		}

		if (announce && !_mixer->isSoundHandleActive(voice)) {
			announce = false;
			if (!playSound(panel[12] + MIN(count, 20U) - 1, &voice, Audio::Mixer::kSpeechSoundType))
				return false;
		}
		if ((int32)(getTotalPlayTime() - next) >= 0) {
			const Frame &number = counter[frame];
			if (!number.readImage(_art, image) || !number.draw(_screen.canvas(), image))
				return false;
			next += number.ticks * 1000 / 60;
			frame = (frame + 1) % counter.size();
		}
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			action = _screen.input(event);
			if (event.type == Common::EVENT_KEYDOWN && event.kbd.keycode == Common::KEYCODE_RIGHT && !event.kbdRepeat)
				action = kNextMessage;
			if (action)
				break;
		}
		_screen.present();
		_system->delayMillis(10);
	}
	return true;
}

} // End of namespace ClubDead

} // End of namespace VNM
