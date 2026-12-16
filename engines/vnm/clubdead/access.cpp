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
#include "common/events.h"
#include "common/stream.h"
#include "common/system.h"

namespace VNM {

namespace ClubDead {

bool ClubDeadEngine::access(uint &action) {
	uint16 panel[14], field[9];
	if (!readWords(_catalog, 859, panel, ARRAYSIZE(panel)))
		return false;
	Common::ScopedPtr<Common::SeekableReadStream> input(_catalog.readResource(panel[9]));
	if (!input)
		return false;
	for (uint i = 0; i < ARRAYSIZE(field); ++i)
		field[i] = input->readUint16BE();
	const Common::String allowed = input->readString();
	PanelFont font;
	if (field[3] != 8 || input->err() || input->eos() || !font.open(_catalog, _mac, 7, 24332))
		return false;

	// Selecting a tool dismisses the terminal without entering the room.
	const bool basement = action == kRoute + 19;
	uint prompt = basement ? 6 : 5;
	if (!drawRoom() || !playEffect(panel[13]))
		return false;
	_screen.clearButtons();
	if (!drawTools() || !openPanel(panel[10], panel[3]))
		return false;

	Common::String line;
	uint cursor = 0;
	int stops[9];
	bool redraw = true;
	int flash = -1;
	uint32 start = 0;
	while (!shouldQuit()) {
		if (flash >= 0) {
			// Access Denied flashes four times at quarter-second intervals.
			const int phase = (getTotalPlayTime() - start) / 250;
			if (phase >= 8)
				return true;
			if (phase != flash) {
				flash = phase;
				if (!_screen.still(panel[(phase & 1) ? prompt : 4], true))
					return false;
			}
		} else if (redraw) {
			if (!_screen.still(panel[3], true) || !_screen.still(panel[prompt], true) ||
					!_screen.button(panel[8], kPlay) ||
					!font.draw(_screen.canvas(), line.c_str(), line.size(), field[5], field[6], field[2], 0, stops))
				return false;
			const int x = stops[cursor];
			_screen.canvas().fillRect(Common::Rect(x, field[6], x + 2, field[6] + 15), field[2]);
			redraw = false;
		}
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			const uint button = _screen.input(event);
			if (button >= kBag) {
				action = button;
				return true;
			}
			if (flash >= 0)
				continue;
			if (button == kPlay) {
				if (!playEffect(panel[12]))
					return false;
				if (prompt == 6 && line.equalsIgnoreCase("lumiel")) {
					++prompt;
					line.clear();
					cursor = 0;
					redraw = true;
					break;
				}
				if (prompt == 5 && line == "91493") {
					_scenario.richieOpen = true;
					return true;
				}
				if (prompt == 7 && (line.equalsIgnoreCase("ac") || line.equalsIgnoreCase("a.c."))) {
					_scenario.basementOpen = true;
					return true;
				}

				action = kNone;
				flash = 8;
				start = getTotalPlayTime();
				break;
			}
			if (event.type == Common::EVENT_LBUTTONDOWN &&
					Common::Rect(field[5], field[6], field[5] + field[7], field[6] + field[8]).contains(event.mouse)) {
				cursor = 0;
				while (cursor < line.size() && stops[cursor + 1] <= event.mouse.x)
					++cursor;
			} else if (event.type == Common::EVENT_KEYDOWN) {
				const Common::KeyCode code = event.kbd.keycode;
				if (code == Common::KEYCODE_LEFT && cursor)
					--cursor;
				else if (code == Common::KEYCODE_RIGHT && cursor < line.size())
					++cursor;
				else if (code == Common::KEYCODE_BACKSPACE && cursor)
					line.deleteChar(--cursor);
				else if (code == Common::KEYCODE_DELETE && cursor < line.size())
					line.deleteChar(cursor);
				else if (event.kbd.ascii < 128 && allowed.contains((char)event.kbd.ascii) && line.size() < field[3])
					line.insertChar(event.kbd.ascii, cursor++);
				else
					continue;
			} else {
				continue;
			}
			redraw = true;
			break;
		}
		_screen.present();
		_system->delayMillis(10);
	}
	action = kNone;
	return true;
}

} // End of namespace ClubDead

} // End of namespace VNM
