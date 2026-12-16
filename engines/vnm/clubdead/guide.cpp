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
#include "vnm/clubdead/font.h"
#include "common/archive.h"
#include "common/events.h"
#include "common/system.h"

namespace VNM {

namespace ClubDead {

struct GuidePage {
	int first;
	int count;
};

static bool readLabels(ResourceFile &catalog, Common::String *labels, uint count) {
	ResourceFile texts;
	if (!texts.open(SearchMan.createReadStreamForMember(readPath(catalog, 1))))
		return false;
	for (uint i = 0; i < count; ++i) {
		Common::ScopedPtr<Common::SeekableReadStream> line(texts.readResource(i));
		if (!line)
			return false;
		labels[i] = line->readString();
		if (line->err() || line->eos())
			return false;
	}
	return true;
}

bool ClubDeadEngine::guide(Audio::SoundHandle &voice, uint &action) {
	uint16 panel[18], list[10], portraits[31], sounds[5];
	Common::String labels[80];
	PanelFont font;
	Graphics::ManagedSurface room;
	if (!readWords(_catalog, _tools[6], panel, ARRAYSIZE(panel)) ||
			!readWords(_catalog, panel[11], list, ARRAYSIZE(list)) ||
			!readWords(_catalog, panel[12], portraits, ARRAYSIZE(portraits)) || portraits[0] != 30 ||
			!readWords(_catalog, panel[17], sounds, ARRAYSIZE(sounds)) || sounds[0] != 4 ||
			!readLabels(_catalog, labels, ARRAYSIZE(labels)) || !font.open(_catalog, _mac, list[1] + 1, 1769) ||
			!openPanel(panel[16], panel[4], &room))
		return false;

	// Button order is guests, services, staff. The guide stores the
	// staff before services, with a second set of labels for each page.
	const GuidePage pages[] = {{0, 8}, {17, 13}, {8, 9}};
	const uint firstPage = kPlay + 1;
	if (!_screen.button(panel[5], kPlay) || !_screen.button(panel[6], kClose) ||
			!_screen.button(panel[7], kHelp))
		return false;
	for (uint i = 0; i < ARRAYSIZE(pages); ++i) {
		if (!_screen.button(panel[8 + i], firstPage + i))
			return false;
	}

	const int rowHeight = 10;
	if (!list[8] || list[6] + list[8] > 640 || list[7] + list[9] > 480 || list[9] < 13 * rowHeight)
		return false;
	const Common::Rect area(list[6], list[7], list[6] + list[8], list[7] + list[9]);
	Graphics::ManagedSurface blank;
	blank.copyFrom(_screen.canvas().getSubArea(area));
	const Common::Rect oval(271, 138, 366, 210);
	Graphics::ManagedSurface swirl;
	swirl.copyFrom(_screen.canvas().getSubArea(oval));
	Common::Array<Frame> frames;
	Graphic image;
	int portrait = -1;
	uint frame = 0;
	uint32 nextFrame = 0;
	GuidePage page = {0, 0};
	int selected = -1, pressed = -1, highlight = -1;
	int caption = -1;
	uint32 start = 0;
	uint day = 0;
	bool redraw = false;
	while (!shouldQuit()) {
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			if (!toolInput(event, action, pressed >= 0))
				return false;
			if (action >= kBag)
				return true;
			if (action == kClose) {
				_mixer->stopHandle(voice);
				return playEffect(sounds[1]) && animate(panel[16], true, 0, room.rawSurface());
			}
			if (action == kHelp || (action == kPlay && selected >= 0)) {
				_mixer->stopHandle(voice);
				const uint sound = action == kHelp ? panel[14] : panel[13] + page.first + selected;
				if (!playSound(sound, &voice, Audio::Mixer::kSpeechSoundType))
					return false;
			} else if (action >= firstPage && action < firstPage + ARRAYSIZE(pages)) {
				_mixer->stopHandle(voice);
				if (!playEffect(sounds[2 + action - firstPage]))
					return false;
				page = pages[action - firstPage];
				pressed = highlight = selected = -1;
				redraw = true;
			} else if (event.type == Common::EVENT_LBUTTONDOWN && area.contains(event.mouse)) {
				const int row = (event.mouse.y - area.top) / rowHeight;
				pressed = highlight = row < page.count ? row : -1;
				if (pressed >= 0 && selected >= 0 && selected != pressed) {
					_mixer->stopHandle(voice);
					selected = -1;
				}
				redraw = true;
			} else if (pressed >= 0 && (event.type == Common::EVENT_MOUSEMOVE || event.type == Common::EVENT_LBUTTONUP)) {
				const bool inside = area.contains(event.mouse) && (event.mouse.y - area.top) / rowHeight == pressed;
				if (event.type == Common::EVENT_MOUSEMOVE && inside == (highlight == pressed))
					continue;
				highlight = inside ? pressed : -1;
				if (event.type == Common::EVENT_LBUTTONUP) {
					pressed = -1;
					if (highlight != selected) {
						_mixer->stopHandle(voice);
						selected = highlight;
						start = getTotalPlayTime();
						day = _scenario.day();
					}
				}
				redraw = true;
			}
		}

		if (!updateRoom())
			return false;
		const uint32 elapsed = getTotalPlayTime() - start;
		const int entry = selected < 0 ? -1 : page.first + selected;
		if (entry != portrait) {
			_screen.canvas().copyRectToSurface(swirl.rawSurface(), oval.left, oval.top, Common::Rect(oval.width(), oval.height()));
			portrait = entry;
			if (entry >= 0) {
				if (!readFrames(portraits[1 + entry], frames))
					return false;
				frame = 0;
				// The swirl stays visible for the first frame delay.
				nextFrame = start + frames.front().ticks * 1000 / 60;
			}
		}
		if (portrait >= 0 && (int32)(getTotalPlayTime() - nextFrame) >= 0) {
			if (!frames[frame].readImage(_art, image) || !frames[frame].draw(_screen.canvas(), image))
				return false;
			frame = (frame + 1) % frames.size();
			nextFrame += frames[frame].ticks * 1000 / 60;
		}

		// Pod listings have a third caption with the hours for the
		// day Sam selected the row. Waiting does not refresh the hours.
		const int name = page.first * 2 + selected;
		const bool pod = name >= 36 && name <= 40 && day < 4;
		const uint phase = elapsed / 1000 % (pod ? 3 : 2);
		const int label = selected < 0 ? -1 : name + (phase == 2 ? 24 + 5 * day : phase * page.count);
		if (redraw || caption != label) {
			Graphics::Surface dst = _screen.canvas().getSubArea(area);
			dst.copyRectToSurface(blank.rawSurface(), 0, 0, Common::Rect(dst.w, dst.h));
			for (int i = 0; i < page.count; ++i) {
				const Common::String &text = labels[i == selected ? label : page.first * 2 + i];
				if (!font.drawGuideLine(dst, text, i * rowHeight, list[i == highlight ? 4 : 3]))
					return false;
			}
			caption = label;
			redraw = false;
		}
		_screen.present();
		_system->delayMillis(10);
	}
	return true;
}

bool ClubDeadEngine::mainHelp(Audio::SoundHandle &voice) {
	uint16 panel[28];
	_screen.clear();
	if (!readWords(_catalog, _tools[7], panel, ARRAYSIZE(panel)) || !_screen.still(panel[3]))
		return false;

	// Each button is paired with its explanation. The eye's sound
	// introduces the screen, though pressing the eye closes it.
	for (uint i = 0; i < 11; ++i) {
		if (!_screen.button(panel[4 + 2 * i], i + 1))
			return false;
	}
	if (!playSound(panel[5], &voice, Audio::Mixer::kSpeechSoundType))
		return false;
	while (!shouldQuit()) {
		if (_options[kGameMusic] && !_mixer->isSoundHandleActive(_ambience) && !playSound(panel[27], &_ambience))
			return false;
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			uint button;
			if (!toolInput(event, button))
				return false;
			if (!button)
				continue;
			_mixer->stopHandle(voice);
			if (button == 1)
				return playEffect(panel[26]);
			if (!playSound(panel[3 + 2 * button], &voice, Audio::Mixer::kSpeechSoundType))
				return false;
		}
		_screen.present();
		_system->delayMillis(10);
	}
	return true;
}

} // End of namespace ClubDead

} // End of namespace VNM
