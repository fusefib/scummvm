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
#include "earthrise/audio_stream.h"
#include "common/file.h"

// ROOM48 security terminal and creature database.

namespace Earthrise {

// The terminal draws into the live screen using its own CS3 font and edit
// buffer, and reads keys from the host queue. Work retains the office and
// the normal command editor keeps its own text.
class SecurityTerminal {
public:
	SecurityTerminal(EarthriseEngine &host, Common::Array<byte> &screen)
		: _host(host), _screen(screen), _ink(canonicalLiveColor(host._resources.graphicsProfile(),
				host._resources.colors().databaseText)), _paper(canonicalLiveColor(host._resources.graphicsProfile(), 1)) {}
	bool run();

private:
	const Common::String &text(GameTextId id) const { return _text[id - kTextRoom48TerminalFooter]; }
	bool load();
	void clear();
	void glyph(byte code, uint col, uint row, byte color);
	void write(const Common::String &line, uint col, uint row);
	void cursor(uint col, uint row, bool visible);
	void publish(uint col = 0, uint row = 0, uint width = 40, uint height = 25);
	bool edit(bool search, Common::String &input);
	bool tone(uint frequency, uint duration);
	bool showRecord(uint index);
	EarthriseEngine &_host;
	Common::Array<byte> &_screen;
	byte _ink, _paper;
	FontPageData _font;
	Common::String _text[kTextRoom48TerminalRestoreSuffix - kTextRoom48TerminalFooter + 1];
	byte _records[5][20][40];
};

bool SecurityTerminal::load() {
	Common::File file;
	if (!file.open(Common::Path("VOLUME0.CMP")) || !file.seek(40) ||
			file.read(_records, sizeof(_records)) != sizeof(_records) || !_host._resources.loadFontPage(3, _font))
		return false;
	for (uint record = 0; record < ARRAYSIZE(_records); ++record) {
		for (uint row = 0; row < 20; ++row) {
			const byte *data = _records[record][row];
			if (data[1] == 0x32)
				continue;
			for (uint col = 1; col <= 39; ++col) {
				if ((byte)(data[col] - 8) >= kFontGlyphCount)
					return false;
			}
		}
	}
	for (uint i = 0; i < ARRAYSIZE(_text); ++i) {
		if (!_host.text((GameTextId)(kTextRoom48TerminalFooter + i), _text[i]))
			return false;
		for (uint j = 0; j < _text[i].size(); ++j)
			if ((byte)_text[i][j] >= kFontGlyphCount)
				return false;
	}
	return text(kTextRoom48TerminalFooter).size() >= 39;
}

void SecurityTerminal::clear() {
	memset(_screen.begin(), _paper, _screen.size());
}

void SecurityTerminal::glyph(byte code, uint col, uint row, byte color) {
	// WRITEG permits the unknown-input line to spill onto the next bank row.
	const uint offset = liveGlyphOffset(_host._resources.graphicsProfile(), col, row);
	_font.drawGlyph(_screen.begin() + offset, code, color, _paper);
}

void SecurityTerminal::write(const Common::String &line, uint col, uint row) {
	for (uint i = 0; i < line.size(); ++i)
		glyph(line[i], col + i, row, _ink);
}

void SecurityTerminal::cursor(uint col, uint row, bool visible) {
	const uint offset = row * 8 * kScreenWidth + col * 8;
	for (uint y = 0; y < 8; ++y) {
		memset(_screen.begin() + offset + y * kScreenWidth, visible ? _ink : _paper, 8);
	}
}

void SecurityTerminal::publish(uint col, uint row, uint width, uint height) {
	const uint offset = row * 8 * kScreenWidth + col * 8;
	_host._system->copyRectToScreen(_screen.begin() + offset, kScreenWidth, col * 8, row * 8, width * 8, height * 8);
	_host._system->updateScreen();
}

bool SecurityTerminal::edit(bool search, Common::String &input) {
	const uint kMaxInput = 15;
	const uint col = search ? 3 : 5, row = search ? 24 : 20;
	uint polls = 1;
	bool visible = true;
	input.clear();
	clear();
	write(text(search ? kTextRoom48TerminalSearchHeading : kTextRoom48TerminalHeading), 1, 1);
	write(text(search ? kTextRoom48TerminalSearchPrompt : kTextRoom48TerminalGuidance), 1, 3);
	if (!search)
		write(text(kTextRoom48TerminalDatabasePrompt), 1, 5);
	cursor(col, row, true);
	publish();
	for (;;) {
		if (!_host.collectRoomKeys())
			return false;
		if (_host._movementKeys.empty()) {
			if (++polls > 200) {
				polls = 1;
				visible = !visible;
				cursor(col + input.size(), row, visible);
				publish(col + input.size(), row, 1, 1);
			}
			_host._system->delayMillis(10);
			continue;
		}
		byte ch;
		uint16 scan;
		if (!readModalKey(_host._movementKeys.pop(), ch, scan))
			continue;
		cursor(col + input.size(), row, false);
		if (ch == 13 && !scan)
			return true;
		if (ch == 8 && !scan && !input.empty()) {
			input.deleteLastChar();
		} else {
			if (ch >= 'a' && ch <= 'z')
				ch -= 'a' - 'A';
			if (!scan && input.size() < kMaxInput && text(kTextRoom48TerminalWhitelist).contains((char)ch)) {
				glyph(ch, col + input.size(), row, _ink);
				input += (char)ch;
			}
		}
		polls = 1;
		visible = true;
		cursor(col + input.size(), row, true);
		publish(col, row, kMaxInput + 1, 1);
	}
}

bool SecurityTerminal::tone(uint frequency, uint duration) {
	const uint32 now = _host.gameTime();
	if (_host._state.soundOn && _host._stream)
		_host._stream->sound(frequency, now);
	if (!_host.waitRoomDeadline(now + duration))
		return false;
	if (_host._stream)
		_host._stream->noSound(_host.gameTime());
	return true;
}

bool SecurityTerminal::showRecord(uint index) {
	clear();
	publish();
	for (uint row = 0; row <= 20; ++row) {
		const byte *data = row == 20 ? nullptr : _records[index][row] + 1;
		if (data && data[0] == 0x32)
			continue;
		for (uint col = 0; col < 39; ++col) {
			const byte code = data ? data[col] - 8 : text(kTextRoom48TerminalFooter)[col];
			glyph(code, col, row, _ink);
			if (col < 38)
				cursor(col + 1, row, true);
			publish(col, row, col < 38 ? 2 : 1, 1);
			if ((code != ' ' && !tone(2000, 3)) || !_host.waitRoomDeadline(_host.gameTime() + 15))
				return false;
		}
	}
	const Common::String &ack = text(kTextRoom48TerminalAcknowledgement);
	const byte color = canonicalLiveColor(_host._resources.graphicsProfile(), _host._resources.colors().databaseFooter);
	for (uint i = 0; i < ack.size(); ++i)
		glyph(ack[i], 8 + i, 23, color);
	publish(8, 23, ack.size(), 1);
	for (uint i = 0; i < 3; ++i) {
		if (!tone(1500, 60) || !_host.waitRoomDeadline(_host.gameTime() + 50))
			return false;
	}
	while (_host._movementKeys.empty()) {
		if (!_host.collectRoomKeys())
			return false;
		if (_host._movementKeys.empty())
			_host._system->delayMillis(10);
	}
	_host._movementKeys.pop();
	CharacterState &actor = _host._state.character;
	if (!actor.scored[kScoreTerminalRecord1 + index]) {
		actor.scored[kScoreTerminalRecord1 + index] = true;
		actor.score += 3;
	}
	return true;
}

bool SecurityTerminal::run() {
	if (!load())
		return false;
	bool search = false;
	Common::String input;
	while (edit(search, input)) {
		if (input == text(kTextRoom48TerminalQuit) || input == text(kTextRoom48TerminalBye) ||
				input == text(kTextRoom48TerminalLogoff) || input == text(kTextRoom48TerminalExitWord)) {
			if (!search)
				return true;
			search = false;
			continue;
		}
		if (!search && input == text(kTextRoom48TerminalDatabase)) {
			search = true;
			continue;
		}
		if (search) {
			write(text(kTextRoom48TerminalSearching), 1, 5);
			publish();
			if (!_host.waitRoomDeadline(_host.gameTime() + 1000))
				return false;
			uint i = 0;
			while (i < ARRAYSIZE(_records) && text((GameTextId)(kTextRoom48TerminalRecordKey1 + i)) != input)
				++i;
			if (i < ARRAYSIZE(_records)) {
				if (!showRecord(i))
					return false;
				continue;
			}
		}
		const Common::String &prefix = text(search ? kTextRoom48TerminalRecordErrorPrefix : kTextRoom48TerminalDatabaseErrorPrefix);
		const Common::String &suffix = text(search ? kTextRoom48TerminalRecordErrorSuffix : kTextRoom48TerminalDatabaseErrorSuffix);
		write(prefix + input + suffix, 1, 7);
		publish();
		if (!tone(500, 200) || !_host.waitRoomDeadline(_host.gameTime() + 1500))
			return false;
	}
	return false;
}

bool Route::useSecurityTerminal() {
	const uint score = _state.character.score;
	SecurityTerminal terminal(_host, _live);
	if (!terminal.run())
		return false;
	copyPlane(_work, _live);
	if (_state.character.score != score) {
		_state.pendingScoreFeedback = true;
		if (!publishCue(kSoundCueScore))
			return false;
		while (_host._music.voiceActive(1)) {
			if (!_host.collectRoomKeys())
				return false;
			if (_host._music.voiceActive(1))
				_host._system->delayMillis(10);
		}
	} else {
		_host.present();
	}
	return true;
}

} // End of namespace Earthrise
