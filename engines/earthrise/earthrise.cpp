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

#include "earthrise/earthrise.h"

#include "common/system.h"
#include "earthrise/audio_stream.h"

namespace Earthrise {

uint32 EarthriseEngine::sampleSeed() {
	TimeDate date;
	_system->getTimeAndDate(date);
	return packDosRandomSeed(date.tm_hour, date.tm_min, date.tm_sec, (_system->getMillis() / 10) % 100);
}

uint32 EarthriseEngine::gameTime() const {
	return _system->getMillis() - _totalPaused;
}

void EarthriseEngine::scheduleRoomStep(uint32 now) {
	const uint16 speed = _state.character.speed;
	const uint32 period = 10 + (uint16)((10 - (int)speed) * 10);
	if (!_clockValid || _clockRoom != _state.roomNumber || _clockSpeed != speed ||
			(int32)(now - _deadline) > 250 || _catchup >= 4) {
		_deadline = now;
		_catchup = 0;
	}
	_clockRoom = _state.roomNumber;
	_clockSpeed = speed;
	_clockValid = true;
	_deadline += period;
	_catchup = (int32)(now - (_deadline + period)) >= 0 ? _catchup + 1 : 0;
}

void EarthriseEngine::drawStatus() {
	for (uint column = 1; column < 40; ++column)
		_ui.drawGlyph(_display, column <= _status.size() ? _status[column - 1] : ' ',
				column, 24, _resources.colors().statusText, 0);
}

Common::Rect EarthriseEngine::composeDisplay(int sayRow, bool accent) {
	Common::Rect sayWindow;
	const Common::Array<byte> &frame = _route.frame();
	if (frame.size() != kScreenWidth * kScreenHeight) {
		_display.clear();
		return sayWindow;
	}
	_display.resize(frame.size());
	memcpy(_display.data(), frame.data(), frame.size());
	const uint length = MIN<uint>(_editor.displayLength(), 38);
	for (uint column = 0; column < 40; ++column) {
		const byte ch = column == 0 ? '>' : column <= length ? _editor.bufferData()[column - 1] :
				column == length + 1 ? '_' : ' ';
		_ui.drawGlyph(_display, ch, column, 23, 15, 0);
	}
	drawStatus();
	if (_menuOpen) {
		if (!_ui.drawMenu(_display, _menu))
			_display.clear();
	} else if (!_lines.empty()) {
		sayWindow = drawSayWindow(_display, _ui, _lines, accent ? _resources.colors().accentSay : _resources.colors().say,
				sayRow ? sayRow : -1);
		if (sayWindow.isEmpty())
			_display.clear();
	}
	return sayWindow;
}

void EarthriseEngine::publishDisplay() {
	if (_display.empty())
		return;
	_system->copyRectToScreen(_display.begin(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
	_system->updateScreen();
}

Common::Rect EarthriseEngine::present(int sayRow, bool accent) {
	const Common::Rect window = composeDisplay(sayRow, accent);
	publishDisplay();
	return window;
}

void EarthriseEngine::clearTunes(uint32 now) {
	_music.clearTunes();
	if (_stream)
		_stream->clearTunes(now);
}

bool EarthriseEngine::publishRoomEffects() {
	uint32 now = gameTime();
	for (SoundCueCode cue = _route.takeCue(); cue != kSoundCueNone; cue = _route.takeCue()) {
		// The laser calls CRT:SOUND directly, even with DOS music turned off.
		const bool play = _state.soundOn || cue == kSoundCueLaser;
		if (play && !_music.start(_cues, cue, _soundMode, _state.pendingComputerSeed))
			return false;
		if (play && _stream)
			_stream->replaceTimeline(_music.timeline(), now);
		if (cue == kSoundCueLaser) {
			// PLAY_LASER waits 10 ms for each tone before its final NOSOUND.
			_clockValid = false;
			if (!waitRoomDeadline(now + 10 * _music.timeline().durationTicks))
				return false;
			now = gameTime();
		}
	}
	return true;
}

bool EarthriseEngine::waitForScoreVoice() {
	_clockValid = false;
	while (_music.voiceActive(1)) {
		if (!collectRoomKeys())
			return false;
		if (_music.voiceActive(1))
			_system->delayMillis(10);
	}
	return true;
}

} // End of namespace Earthrise
