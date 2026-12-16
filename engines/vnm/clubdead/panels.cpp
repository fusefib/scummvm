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
#include "common/macresman.h"
#include "common/stream.h"
#include "common/system.h"
#include "common/util.h"
#include "graphics/cursorman.h"
#include "graphics/maccursor.h"

namespace VNM {

namespace ClubDead {

bool ClubDeadEngine::openPanel(uint16 animation, uint16 still, Graphics::ManagedSurface *room) {
	Graphics::ManagedSurface temp;
	Graphics::ManagedSurface &background = room ? *room : temp;
	background.copyFrom(_screen.canvas());
	uint16 palette;
	if (!readWords(_art, animation, &palette, 1) || !_screen.palette(palette) ||
			!animate(animation, false, 0, background.rawSurface()))
		return false;
	_screen.canvas().copyRectToSurface(background.rawSurface(), 0, 0, Common::Rect(background.w, background.h));
	Screen::Image panel;
	if (!_screen.still(still, true, &panel))
		return false;

	// The panel hit test includes the right edge of each packet. A
	// literal then reads the next tag as a pixel. Only tag 1 is clear.
	// Both discs split solid spans into runs of at most 127 pixels.
	Graphic &g = panel.bitmap;
	for (uint y = 0; y < g.height && !g.coverage.empty(); ++y) {
		byte *row = g.coverage.data() + y * g.width;
		uint run = 0;
		for (uint x = 0; x < g.width; ++x) {
			const bool ink = row[x] != 0;
			const bool single = run == 127 && ink && (x + 1 == g.width || !row[x + 1]);
			if (x)
				row[x] = run && !single;
			run = ink ? run % 127 + 1 : 0;
		}
	}
	_screen.clipButtons(panel);
	return true;
}

struct BagSlot {
	Common::Rect area;
	uint16 *item;
};

static BagSlot *dropTarget(BagSlot *slots, uint count, const Common::Point &pos,
		const uint16 *source, const uint16 *in) {
	// In only receives objects from encounters. Moving one out must
	// leave it empty. Other moves can exchange two occupied slots.
	BagSlot *best = nullptr;
	uint distance = 0;
	for (uint i = 0; i < count; ++i) {
		BagSlot &slot = slots[i];
		if (slot.item == in || (source == in && *slot.item))
			continue;
		if (slot.area.contains(pos))
			return &slot;
		const uint d = pos.sqrDist(slot.area.center());
		if (!best || d < distance) {
			best = &slot;
			distance = d;
		}
	}
	return best;
}

static void drawItem(Graphics::Surface &dst, const Graphic &icon, int x, int y) {
	const int left = CLIP<int>(x, 0, dst.w - icon.width);
	const int top = CLIP<int>(y, 0, dst.h - icon.height);
	dst.copyRectToSurfaceWithKey(icon.pixels.data(), icon.width, left, top, icon.width, icon.height, 1);
}

bool ClubDeadEngine::inventory(Audio::SoundHandle &voice, uint &action) {
	uint16 bag[19], icons[6], sounds[6];
	if (!readWords(_catalog, _tools[8], bag, ARRAYSIZE(bag)) ||
			!readWords(_catalog, bag[13], icons, ARRAYSIZE(icons)) ||
			!readWords(_catalog, bag[18], sounds, ARRAYSIZE(sounds)) || sounds[0] != 5 ||
			!openPanel(bag[17], bag[4]) || !_screen.button(bag[5], kClose) ||
			!_screen.button(bag[6], kPlay) || !_screen.button(bag[7], kNone) ||
			!_screen.button(bag[14], kHelp))
		return false;

	// The panel shows 28 of the 30 ordinary slots, plus Ready, In and Out.
	BagSlot slots[31];
	uint16 cells[1 + ARRAYSIZE(slots) * 5];
	if (!readWords(_catalog, icons[5], cells, ARRAYSIZE(cells)) || cells[0] != ARRAYSIZE(slots))
		return false;
	Graphic highlight;
	{
		Common::ScopedPtr<Common::SeekableReadStream> border(_art.readResource(icons[4]));
		if (!border || highlight.readRaster(*border, false) || highlight.width > 640 || highlight.height > 480)
			return false;
	}
	Common::Array<Graphic> pictures;
	pictures.resize(ARRAYSIZE(_scenario.items));
	uint next = 0;
	for (uint i = 0; i < ARRAYSIZE(slots); ++i) {
		const uint16 *cell = cells + 1 + i * 5;
		if (cell[1] + cell[3] > 640 || cell[2] + cell[4] > 480)
			return false;
		slots[i].area = Common::Rect(cell[1], cell[2], cell[1] + cell[3], cell[2] + cell[4]);
		switch (cell[0]) {
		case 0:
			slots[i].item = &_scenario.readyItem;
			break;
		case 1:
			slots[i].item = &_scenario.inItem;
			break;
		case 2:
			slots[i].item = &_scenario.outItem;
			break;
		case 3:
			if (next >= ARRAYSIZE(_scenario.items))
				return false;
			slots[i].item = &_scenario.items[next++];
			break;
		default:
			return false;
		}
		const uint16 item = *slots[i].item;
		if (item) {
			Common::ScopedPtr<Common::SeekableReadStream> data(_art.readResource(icons[3] + item));
			Graphic &icon = pictures[item];
			if (!data || icon.readRaster(*data, false) || icon.width > 640 || icon.height > 480)
				return false;
		}
	}

	Common::Array<Frame> clamp, lamp[2];
	if (!readFrames(bag[9], clamp) || !readFrames(bag[11], lamp[0]) || !readFrames(bag[10], lamp[1]))
		return false;
	Graphics::ManagedSurface background;
	background.copyFrom(_screen.canvas());
	Graphic jaws[2], lights[2][3];
	if (!clamp.front().readImage(_art, jaws[0]) || !clamp.back().readImage(_art, jaws[1]) ||
			lamp[0].size() != 3 || lamp[1].size() != 3)
		return false;
	BagSlot *selected = nullptr;
	BagSlot *target = nullptr;
	bool holding = false;
	int pressed = -1;
	bool redraw = true;
	uint index = 0;
	uint32 nextFlash = getTotalPlayTime() + lamp[0][0].ticks * 1000 / 60;
	while (!shouldQuit()) {
		const bool noMail = _scenario.messages.empty();
		const int step = _waitStep;
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			_screen.enableButton(kPlay, selected && !holding);
			if (!toolInput(event, action, holding || pressed >= 0 || target))
				return false;
			if (action == kClose || action >= kBag)
				return action != kClose || playEffect(sounds[3]);
			if (action == kHelp || (action == kPlay && selected)) {
				_mixer->stopHandle(voice);
				const uint16 sound = action == kHelp ? bag[15] : bag[3] + *selected->item;
				if (!playSound(sound, &voice, Audio::Mixer::kSpeechSoundType))
					return false;
				continue;
			}
			// Only occupied boxes have active arrows. Their idle button
			// descriptors start disabled, so use the flashing pictures.
			int arrow = -1;
			if (!holding && (event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_LBUTTONUP)) {
				for (uint i = 0; i < 2; ++i) {
					if (!(i ? _scenario.outItem : _scenario.inItem))
						continue;
					const Graphic &light = lights[i][index];
					const int x = event.mouse.x - lamp[i][index].x;
					const int y = event.mouse.y - lamp[i][index].y;
					if (!light.pixels.empty() && x >= 0 && y >= 0 && x < light.width && y < light.height &&
							light.coverage[y * light.width + x])
						arrow = i;
				}
			}
			if (event.type == Common::EVENT_LBUTTONDOWN) {
				pressed = arrow;
				for (uint i = 0; i < ARRAYSIZE(slots); ++i) {
					if (!slots[i].area.contains(event.mouse))
						continue;
					BagSlot *choice = *slots[i].item ? &slots[i] : nullptr;
					holding = choice != nullptr;
					if (choice != selected) {
						selected = choice;
						redraw = true;
						_mixer->stopHandle(voice);
						if (!playEffect(sounds[2]))
							return false;
					}
					break;
				}
			} else if (holding && event.type == Common::EVENT_MOUSEMOVE) {
				// A click selects the item. Dragging starts only after the
				// pointer leaves that cell, even for an item still in In.
				if (!target && selected->area.contains(event.mouse))
					continue;
				BagSlot *nextTarget = dropTarget(slots, ARRAYSIZE(slots), event.mouse, selected->item, &_scenario.inItem);
				if (target != nextTarget) {
					target = nextTarget;
					redraw = true;
				}
			} else if (holding && event.type == Common::EVENT_LBUTTONUP) {
				holding = false;
				// Drop in the last box previewed by mouse motion.
				if (!target)
					continue;
				_mixer->stopHandle(voice);
				if (!playEffect(sounds[2]))
					return false;
				if (target == selected)
					target = selected = nullptr;
				redraw = true;
				break;
			} else if (!holding) {
				if (event.type == Common::EVENT_KEYDOWN && !event.kbdRepeat && event.kbd.hasFlags(0)) {
					if (event.kbd.keycode == Common::KEYCODE_RETURN)
						arrow = 0;
					else if (event.kbd.keycode == Common::KEYCODE_DELETE)
						arrow = 1;
				} else if (event.type != Common::EVENT_LBUTTONUP || arrow != pressed) {
					continue;
				}
				pressed = -1;
				if (arrow == 0 && _scenario.inItem) {
					if (!playEffect(sounds[4]))
						return false;
					if (selected && selected->item == &_scenario.inItem)
						selected = nullptr;
					_scenario.stowItem();
					_promptSave = true;
					redraw = true;
				} else if (arrow == 1 && _scenario.outItem) {
					if (!playEffect(sounds[5]))
						return false;
					if (selected && selected->item == &_scenario.outItem)
						selected = nullptr;
					_scenario.outItem = 0;
					_promptSave = true;
					redraw = true;
				}
			}
		}

		if ((int32)(getTotalPlayTime() - nextFlash) >= 0) {
			if (_scenario.inItem || _scenario.outItem)
				redraw = true;
			index = (index + 1) % lamp[0].size();
			nextFlash += lamp[0][index].ticks * 1000 / 60;
		}
		if (!updateRoom())
			return false;
		if (step != _waitStep)
			background.blitFrom(_screen.canvas(), Common::Rect(104, 84), Common::Point());
		// The Ready clamp sits in front of the On Line button. A
		// delivery lights the button underneath the clamp.
		if (noMail && !_scenario.messages.empty()) {
			const Common::Rect mail(564, 10, 632, 75);
			background.blitFrom(_screen.canvas(), mail, Common::Point(mail.left, mail.top));
			redraw = true;
		}
		if (redraw) {
			Graphics::Surface &dst = _screen.canvas();
			dst.copyRectToSurface(background.rawSurface(), 0, 0, Common::Rect(dst.w, dst.h));
			const bool ready = _scenario.readyItem != 0;
			const Frame &jaw = ready ? clamp.back() : clamp.front();
			if (!jaw.draw(dst, jaws[ready]))
				return false;
			const bool moving = target && !holding;
			for (uint i = 0; i < ARRAYSIZE(slots); ++i) {
				if (moving && (&slots[i] == selected || &slots[i] == target))
					continue;
				const uint16 item = *slots[i].item;
				if (item)
					drawItem(dst, pictures[item], slots[i].area.left, slots[i].area.top);
			}
			if (selected && !moving)
				drawItem(dst, highlight, selected->area.left, selected->area.top);
			for (uint i = 0; i < 2; ++i) {
				if (!(i ? _scenario.outItem : _scenario.inItem))
					continue;
				const Frame &frame = lamp[i][index];
				Graphic &image = lights[i][index];
				if ((image.pixels.empty() && !frame.readImage(_art, image)) || !frame.draw(dst, image))
					return false;
			}
			// The spinner overlaps the top of the In arrows.
			if (!_screen.button(_clock[3], kNone))
				return false;
			if (moving) {
				moveItem(selected->area, target->area, *target->item != 0);
				SWAP(*target->item, *selected->item);
				if (_scenario.readyItem && !playEffect(sounds[1]))
					return false;
				target = selected = nullptr;
				continue;
			}
			if (target)
				drawItem(dst, pictures[*selected->item], target->area.left, target->area.top);
			redraw = false;
		}
		_screen.present();
		_system->delayMillis(10);
	}
	return true;
}

bool ClubDeadEngine::chipman(Audio::SoundHandle &voice, uint &action) {
	uint16 panel[14], sounds[3];
	if (!readWords(_catalog, _tools[9], panel, ARRAYSIZE(panel)) ||
			!readWords(_catalog, panel[13], sounds, ARRAYSIZE(sounds)) || sounds[0] != 2 ||
			!openPanel(panel[12], panel[3]))
		return false;

	const uint first = kPlay + 1;
	uint selected = 0;
	uint queued = 0;
	bool redraw = true;
	while (!shouldQuit()) {
		if (redraw) {
			if (!_screen.button(panel[4], kClose) || !_screen.button(panel[5], kHelp) ||
					!_screen.button(panel[6], kPlay))
				return false;
			for (uint i = 0; i < _scenario.chips.size(); ++i) {
				const uint16 id = _scenario.chips[i];
				if (!_screen.button(panel[8] + id, first + id) ||
						((selected & (1U << id)) && !_screen.still(panel[7] + id, true)))
					return false;
			}
			redraw = false;
		}

		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			if (!toolInput(event, action))
				return false;
			if (action == kClose || action >= kBag)
				return action != kClose || playEffect(sounds[2]);
			if (action == kHelp) {
				queued = 0;
				_mixer->stopHandle(voice);
				if (!playSound(panel[10], &voice, Audio::Mixer::kSpeechSoundType))
					return false;
			} else if (action == kPlay) {
				// Play takes a copy. Listening never clears a socket's lamp.
				_mixer->stopHandle(voice);
				queued = selected;
			} else if (action >= first) {
				if (!playEffect(sounds[1]) || !_screen.still(panel[3], true))
					return false;
				selected ^= 1U << (action - first);
				redraw = true;
				break;
			}
		}

		if (redraw)
			continue;

		if (queued && !_mixer->isSoundHandleActive(voice)) {
			uint id = 0;
			while (!(queued & (1U << id)))
				++id;
			queued &= ~(1U << id);
			if (!playSound(panel[9] + id, &voice, Audio::Mixer::kSpeechSoundType))
				return false;
		}
		if (!updateRoom())
			return false;
		_screen.present();
		_system->delayMillis(10);
	}
	return true;
}

bool ClubDeadEngine::journal(Audio::SoundHandle &voice, uint &action) {
	enum { kPrevious = kPlay + 1, kNext, kDownload, kLink };
	uint16 pda[27], sounds[5];
	if (!readWords(_catalog, _tools[4], pda, ARRAYSIZE(pda)) ||
			!readWords(_catalog, pda[25], sounds, ARRAYSIZE(sounds)) || sounds[0] != 4 ||
			!openPanel(pda[24], pda[3]))
		return false;

	// DOS stores the arrow and eye as rasters. The Mac descriptors
	// point into the application's resource fork instead.
	const uint16 cursors[] = {pda[22], pda[14]};
	Graphic dosCursor[2];
	Graphics::MacCursor macCursor[2];
	if (_mac) {
		Common::MacResManager app;
		if (app.open("Club Dead") && app.hasResFork()) {
			for (uint i = 0; i < ARRAYSIZE(cursors); ++i) {
				uint16 id;
				if (!readWords(_catalog, cursors[i], &id, 1))
					return false;
				Common::ScopedPtr<Common::SeekableReadStream> data(app.getResource(MKTAG('C', 'U', 'R', 'S'), id));
				if (data && !macCursor[i].readFromStream(*data))
					return false;
			}
		}
	} else {
		for (uint i = 0; i < ARRAYSIZE(cursors); ++i) {
			Common::ScopedPtr<Common::SeekableReadStream> data(_catalog.readResource(cursors[i]));
			if (!data || dosCursor[i].readRaster(*data, false))
				return false;
		}
	}
	int cursor = -1;

	// An undownloaded entry occupies one extra page at the end.
	const Common::Array<uint16> &pages = _scenario.journal;
	const uint count = pages.size() + (_scenario.pendingEntry >= 0);
	if (!count)
		return false;
	const uint roomButtons = _screen.buttonCount();
	bool first = true;
	uint page = _scenario.pendingEntry >= 0 ? pages.size() : _journalPage;
	while (!shouldQuit()) {
		const bool pending = page == pages.size();
		const bool fax = !pending && pages[page] >= Scenario::kFirstFax;
		const uint day = fax ? _scenario.faxDays[pages[page] - Scenario::kFirstFax] : 0;
		const uint still = pending ? pda[15] : (fax ? pda[16] + day : pda[11] + pages[page]);
		_screen.clearButtons(roomButtons);
		if ((!first && !_screen.still(pda[3], true)) || !_screen.button(pda[4], kPlay) ||
				!_screen.button(pda[5], kClose) || !_screen.button(pda[6], kHelp) ||
				!_screen.button(pda[7], kPrevious) || !_screen.button(pda[8], kNext) ||
				!_screen.button(pda[9], kDownload, 0, _scenario.pendingEntry < 0) ||
				!_screen.slider(0, pda[10], true) || !_screen.still(still, true))
			return false;
		first = false;
		_screen.progress(page, count - 1);
		if (!pending) {
			const TimeDate date = Common::DateTime::int64ToTimeDate(_scenario.journalDates[page] * 60);
			const int hour = date.tm_hour % 12;
			const Common::String stamp = Common::String::format("%02d:%02d %s %02d/%02d",
					hour ? hour : 12, date.tm_min, date.tm_hour < 12 ? "am" : "pm", date.tm_mon + 1, date.tm_mday);
			if (!drawFields(pda + 26, 1, stamp))
				return false;
			const Common::Array<uint16> &links = _scenario.pageLinks[pages[page]];
			// The originals remember the page when installing its links.
			if (!links.empty())
				_journalPage = page;
			for (uint i = 0; i < links.size(); ++i) {
				const uint button = fax ? pda[17] + day : pda[12] + links[i];
				if (!_screen.button(button, kLink + links[i]))
					return false;
			}
		}

		Screen::Image overlay;
		bool redraw = false;
		bool eye = false;
		while (!redraw && !shouldQuit()) {
			Common::Event event;
			while (_eventMan->pollEvent(event)) {
				// Changing pages restores the arrow until the next move.
				if (event.type == Common::EVENT_MOUSEMOVE) {
					const uint hit = _screen.buttonAt(event.mouse);
					eye = hit >= kLink && hit < kWait &&
							(overlay.bitmap.pixels.empty() || !overlay.hit(event.mouse));
				}
				uint target;
				if (_screen.dragSlider(event, count - 1, target, true)) {
					if (target == page)
						continue;
					_mixer->stopHandle(voice);
					if (event.type != Common::EVENT_LBUTTONUP && !playEffect(sounds[4]))
						return false;
					page = target;
					redraw = true;
					break;
				}
				if (event.type == Common::EVENT_LBUTTONDOWN && !overlay.bitmap.pixels.empty() &&
						overlay.hit(event.mouse)) {
					_mixer->stopHandle(voice);
					redraw = true;
					break;
				}
				if (!toolInput(event, action))
					return false;
				if (!action || (action == kPlay && pending) || (action == kPrevious && !page) ||
						(action == kNext && page + 1 >= count))
					continue;
				_mixer->stopHandle(voice);
				if (action == kClose || action >= kBag)
					return action != kClose || playEffect(sounds[2]);
				if (action == kPlay || action == kHelp) {
					const int sound = action == kHelp ? pda[21] : pda[19] + pages[page];
					if (!playSound(sound, &voice, Audio::Mixer::kSpeechSoundType))
						return false;
					if (!overlay.bitmap.pixels.empty()) {
						redraw = true;
						break;
					}
					continue;
				}
				if (action >= kLink) {
					const uint link = action - kLink;
					_scenario.visited[link] = true;
					const Scenario::Link &info = _scenario.links[link];
					if (info.voice >= 0 && !playSound(pda[13] + info.voice + day, &voice, Audio::Mixer::kSpeechSoundType))
						return false;
					if (info.overlay >= 0) {
						if (!_screen.still(pda[18] + info.overlay, true, &overlay))
							return false;
						eye = false;
					}
					continue;
				}
				uint cue;
				if (action == kDownload) {
					page = pages.size();
					_scenario.download();
					cue = sounds[1];
				} else if (action == kPrevious) {
					--page;
					cue = sounds[3];
				} else {
					++page;
					cue = sounds[4];
				}
				if (!playEffect(cue))
					return false;
				redraw = true;
				break;
			}
			if (cursor != eye) {
				cursor = eye;
				if (!_mac) {
					const Graphic &g = dosCursor[cursor];
					CursorMan.disableCursorPalette(true);
					CursorMan.replaceCursor(g.pixels.data(), g.width, g.height, eye ? 12 : 6, eye ? 12 : 0, 1);
				} else if (macCursor[cursor].getSurface()) {
					CursorMan.replaceCursor(&macCursor[cursor]);
				} else {
					CursorMan.setDefaultArrowCursor();
				}
			}
			if (!updateRoom())
				return false;
			_screen.present();
			_system->delayMillis(10);
		}
	}
	return true;
}

bool ClubDeadEngine::mailButtons(const uint16 *panel) {
	return _screen.button(panel[4], kClose) && _screen.button(panel[5], kHelp) &&
			_screen.button(panel[6], kNextMessage) && _screen.button(panel[7], kPlay);
}

bool ClubDeadEngine::mail(Audio::SoundHandle &voice, uint &action) {
	uint16 panel[18], origin[4], counters[21], sounds[4];
	if (!readWords(_catalog, _tools[5], panel, ARRAYSIZE(panel)) ||
			!readWords(_catalog, panel[14], origin, ARRAYSIZE(origin)) ||
			!readWords(_catalog, panel[15], counters, ARRAYSIZE(counters)) || counters[0] != 20 ||
			!readWords(_catalog, panel[17], sounds, ARRAYSIZE(sounds)) || sounds[0] != 3 ||
			!openPanel(panel[8], panel[3]) || !mailButtons(panel))
		return false;

	// The flashing count starts one pixel to the left of the films.
	// New deliveries join the next session. Next wraps within the
	// messages that were waiting when Sam opened On Line.
	const uint count = _scenario.messages.size();
	Common::Array<Frame> counter;
	Graphic image;
	if (!count || !readFrames(counters[MIN(count, 20U)], counter) ||
			!playSound(panel[10], &voice, Audio::Mixer::kSpeechSoundType))
		return false;

	bool announce = true;
	bool hasPlayer = false;
	uint index = 0;
	uint frame = 0;
	action = kNone;
	uint32 next = getTotalPlayTime();
	while (!shouldQuit()) {
		if (action == kClose || action >= kBag) {
			_scenario.closeMail();
			return action != kClose || playEffect(sounds[3]);
		}
		if (action == kPlay || action == kNextMessage || action == kHelp) {
			_mixer->stopHandle(voice);
			announce = false;
			const bool help = action == kHelp;
			// Remove the count on first playback. Help leaves it alone
			// but clears any message from the viewer.
			hasPlayer = !help;
			if (!help)
				counter.clear();
			if (counter.empty() && (!_screen.still(panel[3], true) || !mailButtons(panel)))
				return false;
			if (help) {
				if (!playSound(panel[16], &voice, Audio::Mixer::kSpeechSoundType))
					return false;
				action = kNone;
				continue;
			}
			if (action == kNextMessage)
				index = (index + 1) % count;
			const uint id = _scenario.messages[index];
			_scenario.readMessages[id] = true;
			const Common::Path path = readPath(_scenes, panel[13] + id);
			if (!playEffect(sounds[action == kNextMessage ? 1 : 2]) ||
					!playFilm(_screen, path, kMessage, action, Common::Point(origin[2], origin[3])))
				return false;
			continue;
		}

		if (announce && !_mixer->isSoundHandleActive(voice)) {
			announce = false;
			if (!playSound(panel[12] + MIN(count, 20U) - 1, &voice, Audio::Mixer::kSpeechSoundType))
				return false;
		}
		if (!counter.empty() && (int32)(getTotalPlayTime() - next) >= 0) {
			const Frame &number = counter[frame];
			if (!number.readImage(_art, image) || !number.draw(_screen.canvas(), image))
				return false;
			next += number.ticks * 1000 / 60;
			frame = (frame + 1) % counter.size();
		}
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			// The Mac player still owns the keyboard at the end of a
			// message. Help removes it and makes File available again.
			if (!toolInput(event, action, hasPlayer))
				return false;
			if (_restored)
				return true; // Don't clear messages in the incoming game.
			if (action)
				break;
		}
		if (!updateRoom())
			return false;
		_screen.present();
		_system->delayMillis(10);
	}
	return true;
}

} // End of namespace ClubDead

} // End of namespace VNM
