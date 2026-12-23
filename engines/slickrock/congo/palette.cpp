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

#include "slickrock/stage.h"

#include "common/system.h"
#include "common/util.h"
#include "graphics/paletteman.h"
#include "slickrock/script.h"
#include "slickrock/slickrock.h"
#include "slickrock/srf.h"

namespace SlickRock {

Stage::PalettePage &Stage::acquirePalette(uint16 id, uint16 scene) {
	Common::String name = _srf.info(id, "PaletteGroup");
	if (name == "0")
		name.clear();
	for (uint i = 0; i < _pages.size(); ++i) {
		PalettePage &page = _pages[i];
		if (page.name == name) {
			if (page.scenes.back() != scene)
				page.scenes.push_back(scene);
			return page;
		}
	}

	// The PDA has its own palette over the current room. Both use
	// indices 2..253, with black and white at the ends of the fade range.
	PalettePage page;
	page.name = name;
	page.scenes.push_back(scene);
	memset(page.colors, 0, sizeof(page.colors));
	memset(page.colors + 254 * 3, 255, 6);
	_pages.push_back(page);
	return _pages.back();
}

void Stage::releasePalettes(uint16 scene) {
	for (uint i = _pages.size(); i > 0; --i) {
		Common::Array<uint16> &owners = _pages[i - 1].scenes;
		for (uint j = owners.size(); j > 0; --j)
			if (owners[j - 1] == scene)
				owners.remove_at(j - 1);
		if (owners.empty()) {
			_pages.remove_at(i - 1);
			if (!_pages.empty() && i > _pages.size()) {
				memcpy(_palette, _pages.back().colors, sizeof(_palette));
				_dirty = true;
			}
		}
	}
}

uint32 Stage::paletteCommand(const Common::String &command, const Cue &cue) {
	if (command == "is saved")
		return !_savedColors.empty() ? 0x10000 : 0;
	if (command == "fade save") {
		_savedColors.resize(sizeof(_palette));
		memcpy(_savedColors.data(), _palette, sizeof(_palette));
	} else if (command == "fade restore") {
		_restoreColors = !_savedColors.empty();
	} else if (command == "accommodate") {
		// Free the page's slots without changing the displayed colors.
		for (uint i = 0; i < _pages.size(); ++i)
			if (_pages[i].name == cue.get("ResI"))
				memset(_pages[i].colors + 6, 0, 252 * 3);
	} else if (command == "fade" || command == "unfade") {
		_faded = command == "fade";
		byte from[768], to[768], display[768];
		if (_restoreColors && _faded) {
			memcpy(from, _savedColors.data(), sizeof(from));
			_savedColors.clear();
			_restoreColors = false;
		} else {
			g_system->getPaletteManager()->grabPalette(from, 0, 256);
		}
		memcpy(to, _palette, sizeof(to));

		const int duration = CLIP<int>(cue.number("DurL", 1000), 20, 327670);
		const int steps = duration / 10;
		int span = steps - 1;
		if (_faded) {
			int first = 1, last = 254;
			const Common::String range = cue.get("ValZ");
			if (!range.empty() && (sscanf(range.c_str(), "%d-%d", &first, &last) != 2 ||
								   first < 1 || first > last || last > 254))
				return 0x12;
			memcpy(to, from, sizeof(to));
			const uint32 color = cue.number("RGBQ");
			for (int i = first; i <= last; ++i) {
				to[3 * i] = color >> 16;
				to[3 * i + 1] = color >> 8;
				to[3 * i + 2] = color;
			}
			// RKSTAGE 2:13ee extends the denominator for partial fades.
			span = duration * 100 / CLIP<int>(cue.number("PctL", 1000), 1, 1000) - 1;
		}
		const uint32 start = _engine.now();
		for (int step = 0; step < steps; ++step) {
			for (int j = 3; j < 255 * 3; ++j)
				display[j] = ((int64)(span - step) * from[j] + step * to[j] + span / 2) / span;
			const uint32 elapsed = _engine.now() - start;
			const uint32 due = (step + 1) * 10;
			if (elapsed < due)
				g_system->delayMillis(due - elapsed);
			g_system->getPaletteManager()->setPalette(display + 3, 1, 254);
			g_system->updateScreen();
		}
	}
	return 0;
}

} // End of namespace SlickRock
