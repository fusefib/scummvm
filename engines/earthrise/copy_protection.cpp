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

#include "earthrise/input.h"
#include "earthrise/random.h"
#include "earthrise/resident_ui.h"

#include "common/file.h"
#include "common/path.h"
#include "common/system.h"
#include "common/util.h"

namespace Earthrise {

// SOL's Pascal strings are padded for an 80-column DOS text screen.
static void drawText(const ResidentUIRenderer &ui, Common::Array<byte> &frame,
		const byte *text, int x, int y, byte color) {
	Common::String line((const char *)text + 1, text[0]);
	line.trim();
	line.wordWrap(36);
	int col = x;
	for (uint i = 0; i < line.size(); ++i) {
		if (line[i] == '\n') {
			++y;
			col = line[0] == '*' ? x + 3 : x;
		} else {
			ui.drawGlyph(frame, line[i], col++, y, color, 0);
		}
	}
}

OpeningResult runManualChallenge(OSystem &system, const ResidentUIRenderer &ui,
		const Common::Array<byte> &solCode, uint32 seed, char (&answer)[11]) {
	// SECURITY stores the CS4 filename, border pieces and messages consecutively.
	static const byte kLengths[] = {
		11, 76, 4, 70, 2, 66, 6, 76, 5, 66, 5, 76, 66, 67, 7, 64,
		65, 63, 8, 14, 54, 76, 6, 40, 70, 72, 46
	};
	const byte *text[ARRAYSIZE(kLengths)];
	uint offset = 0x15ba;
	for (uint i = 0; i < ARRAYSIZE(kLengths); ++i) {
		if (offset + kLengths[i] >= solCode.size() || solCode[offset] != kLengths[i])
			return kOpeningFailed;
		text[i] = &solCode[offset];
		offset += 1 + kLengths[i];
	}

	const uint kQuestionCount = 55;
	Common::File file;
	byte record[14];
	const int64 tableSize = kQuestionCount * sizeof(record);
	if (!file.open(Common::Path("VOLUME0.CS4")) || file.size() < tableSize ||
			!file.seek(turboRandom(seed, kQuestionCount) * sizeof(record)) ||
			file.read(record, sizeof(record)) != sizeof(record) || record[3] < 3 || record[3] >= sizeof(answer))
		return kOpeningFailed;
	file.close();

	for (uint i = 0; i < record[3]; ++i)
		answer[i] = (char)(255 - record[4 + i]);
	answer[record[3]] = 0;

	Common::Array<byte> frame(kScreenWidth * kScreenHeight);
	ui.drawPanelBorder(frame, 25, 11, 0);
	drawText(ui, frame, text[3], 2, 1, 14);
	drawText(ui, frame, text[5], 2, 3, 14);
	drawText(ui, frame, text[9], 2, 6, 11);
	drawText(ui, frame, text[12], 2, 9, 11);
	drawText(ui, frame, text[13], 2, 12, 11);
	drawText(ui, frame, text[15], 5, 14, 11);

	// Page, line and word each have two cells beside their label.
	drawText(ui, frame, text[16], 4, 16, 15);
	for (uint i = 0; i < 3; ++i) {
		const int value = record[i] / (i == 0 ? 10 : 20);
		const int col = 10 + i * 11;
		ui.drawGlyph(frame, value >= 10 ? '0' + value / 10 : ' ', col, 16, 0, 14);
		ui.drawGlyph(frame, '0' + value % 10, col + 1, 16, 0, 14);
	}
	drawText(ui, frame, text[17], 2, 18, 15);
	drawText(ui, frame, text[19], 2, 21, 15);

	Common::String input;
	uint attempts = 0;
	uint32 blinkStart = 0;
	bool visible = true;
	bool redraw = true;
	for (;;) {
		if (redraw) {
			if (attempts < 2) {
				// Keep the end of the Pascal input line visible after every edit.
				const uint start = input.size() > 34 ? input.size() - 34 : 0;
				for (uint i = 0; i < 34; ++i)
					ui.drawGlyph(frame, start + i < input.size() ? input[start + i] : ' ', 4 + i, 21, 14, 0);
			}
			system.copyRectToScreen(frame.data(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
			redraw = false;
		}
		system.updateScreen();
		Common::Event event;
		while (system.getEventManager()->pollEvent(event)) {
			if (event.type == Common::EVENT_QUIT || event.type == Common::EVENT_RETURN_TO_LAUNCHER)
				return kOpeningQuit;
			if (attempts == 2 && (event.type == Common::EVENT_KEYDOWN ||
					event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START))
				return kOpeningQuit;
			byte ascii;
			uint16 scan;
			if (!readModalKey(event, ascii, scan))
				continue;
			if (ascii == 13) {
				if (input.equalsIgnoreCase(answer))
					return kOpeningCompleted;
				if (++attempts == 2) {
					answer[0] = 0;
					ui.drawPanelBorder(frame, 25, 11, 0);
					for (uint row = 0; row < 3; ++row)
						drawText(ui, frame, text[24 + row], 2, 9 + row * 2, 15);
				} else {
					blinkStart = system.getMillis();
					drawText(ui, frame, text[22], 11, 23, 15);
					drawText(ui, frame, text[23], 17, 23, 15);
					input.clear();
				}
				redraw = true;
				break;
			}
			if (ascii == 8 && !input.empty()) {
				input.deleteLastChar();
			} else if (ascii >= 32 && ascii != 127 && input.size() < 255) {
				input += (char)ascii;
			} else {
				continue;
			}
			redraw = true;
		}
		if (attempts == 1 && system.getMillis() - blinkStart >= 250) {
			blinkStart = system.getMillis();
			visible = !visible;
			drawText(ui, frame, text[22], 11, 23, visible ? 15 : 0);
			redraw = true;
		}
		system.delayMillis(10);
	}
}

} // End of namespace Earthrise
