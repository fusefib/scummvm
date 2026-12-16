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

#include "earthrise/audio_stream.h"
#include "earthrise/earthrise.h"
#include "earthrise/input.h"
#include "common/system.h"

// ROOM101 credits and final-score acknowledgment.

namespace Earthrise {

namespace {

Common::Rect ascentRectangle(uint frame, int padding = 0) {
	static const byte kAscentRadiusX[] = {40, 40, 35, 32, 28, 18, 14, 11, 9, 6, 4, 3};
	static const byte kAscentRadiusY[] = {44, 44, 35, 30, 26, 19, 16, 17, 14, 10, 8, 7};
	const int left = 2 * (77 - kAscentRadiusX[frame]);
	const int top = 132 - 4 * (int)frame - kAscentRadiusY[frame] - padding;
	return Common::Rect(left, top, left + 4 * kAscentRadiusX[frame] + 8, top + kAscentRadiusY[frame] + 10 + 2 * padding);
}

void copyToDisplay(OSystem &system, const Common::Array<byte> &live, const Common::Rect &rect) {
	system.copyRectToScreen(live.begin() + rect.top * kScreenWidth + rect.left, kScreenWidth,
			rect.left, rect.top, rect.width(), rect.height());
}

} // End of anonymous namespace

bool Route::waitForEndingKey(bool scoreWindow) {
	_host._movementKeys.clear();
	while (_host.collectRoomKeys()) {
		while (!_host._movementKeys.empty()) {
			byte ascii;
			uint16 scan;
			if (readModalKey(_host._movementKeys.pop(), ascii, scan) && (!scoreWindow || acceptsSayItInput(ascii, scan)))
				return true;
		}
		_host._system->delayMillis(10);
	}
	return false;
}

bool Route::playEnding() {
	OSystem &system = *_host._system;
	for (uint i = 0; i < _images.size(); ++i) {
		const Common::Rect current = ascentRectangle(i);
		if (!draw(_work, _images[i].icon, current.left / 2, current.top))
			return false;
		const Common::Rect visible = i ? ascentRectangle(i - 1, 5) : Common::Rect(kScreenWidth, kScreenHeight);
		restoreLiveFromWork(visible);
		copyToDisplay(system, _live, visible);
		system.updateScreen();
		copy(_room.pixels, _work, current.left / 2, current.top, current.width() / 2, current.height());
		if (i && !_host.waitRoomDeadline(_host.gameTime() + 75))
			return false;
	}
	// The last repair uses the penultimate frame's bounds.
	const Common::Rect last = ascentRectangle(10, 2);
	copy(_room.pixels, _work, last.left / 2, last.top, last.width() / 2, last.height());
	restoreLiveFromWork(last);
	copyToDisplay(system, _live, last);
	system.updateScreen();
	if (!_host.waitRoomDeadline(_host.gameTime() + 500))
		return false;

	ResidentUIRenderer credits(_host._ui);
	if (!credits.selectTextFont(_resources, 3))
		return false;
	static const byte kCreditRows[] = {0, 2, 4, 5, 6, 8, 9, 10, 11, 13, 14, 15, 16, 17, 19, 21};
	Common::Array<byte> lines[22];
	for (uint i = 0; i < ARRAYSIZE(kCreditRows); ++i) {
		Common::Array<byte> &line = lines[kCreditRows[i]];
		if (!_host.text((GameTextId)(kTextRoom101CreditsRow01 + i), line))
			return false;
		for (uint c = 0; c < line.size(); ++c)
			if (line[c] >= kFontGlyphCount)
				return false;
	}
	const byte ink = _resources.colors().creditsText;
	const byte cursorColor = canonicalLiveColor(_resources.graphicsProfile(), 1);
	for (uint row = 0; row < ARRAYSIZE(lines); ++row) {
		for (uint col = 0; col < 39; ++col) {
			const uint32 start = _host.gameTime();
			const byte code = col < lines[row].size() ? lines[row][col] : ' ';
			const Common::Rect cell(8 * col, 8 * row, 8 * col + 8, 8 * row + 8);
			if (code != ' ') {
				credits.drawGlyph(_live, code, col, row, ink, 0);
				copyToDisplay(system, _live, cell);
				if (_state.soundOn && _host._stream)
					_host._stream->sound(2000, _host.gameTime());
			}
			if (!_host.waitRoomDeadline(start + 3))
				return false;
			if (_host._stream)
				_host._stream->noSound(_host.gameTime());
			const Common::Rect cursor(cell.right, cell.top, cell.right + 8, cell.bottom);
			for (int y = cursor.top; y < cursor.bottom; ++y)
				memset(_live.begin() + y * kScreenWidth + cursor.left, cursorColor, 8);
			// Publish the glyph and cursor together. A physical refresh
			// consumes part of the hold before the next character.
			copyToDisplay(system, _live, cursor);
			system.updateScreen();
			if (!_host.waitRoomDeadline(start + 28))
				return false;
			copy(_room.pixels, _live, cursor.left / 2, cursor.top, 4, 8);
			copyToDisplay(system, _live, cursor);
		}
	}
	system.updateScreen();
	if (!waitForEndingKey(false))
		return false;

	Common::Array<byte> prefix, suffix;
	Common::Array<byte> maximum;
	if (!_host.text(kTextRoom101FinalScorePrefix, prefix) || !_host.text(kTextRoom101FinalScoreSuffix, suffix) ||
			!_host.text(kTextRoom101FinalScoreMaximum, maximum))
		return false;
	const Common::String score = Common::String::format("%d", (int)(int16)_state.character.score);
	Common::Array<Common::Array<byte> > result(1);
	result[0].swap(prefix);
	for (uint i = 0; i < score.size(); ++i)
		result[0].push_back(score[i]);
	result[0].push_back(suffix);
	result[0].push_back(maximum);
	if (score == Common::String((const char *)maximum.begin(), maximum.size())) {
		result.resize(3);
		if (!_host.text(kTextRoom101PerfectScoreFirst, result[1]) || !_host.text(kTextRoom101PerfectScoreSecond, result[2]))
			return false;
	}
	const Common::Rect window = drawSayWindow(_live, credits, result, _resources.colors().accentSay, 0);
	if (window.isEmpty())
		return false;
	copyToDisplay(system, _live, window);
	system.updateScreen();
	if (!waitForEndingKey(true))
		return false;
	_host.quitGame();
	return true;
}

} // End of namespace Earthrise
