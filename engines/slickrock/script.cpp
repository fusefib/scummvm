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

#include "slickrock/script.h"

#include "common/stream.h"
#include "common/util.h"
#include "slickrock/slickrock.h"
#include "slickrock/state.h"

namespace SlickRock {

Cue::Cue(const Common::String &port, const Common::String &command) : scene(1), target(0) {
	text = Common::String::format("Port\t%s\tCueI\t%s", port.c_str(), command.c_str());
}

Common::String Cue::get(const Common::String &key, const Common::String &fallback) const {
	// FINDCA searches raw bytes, even inside another field's value.
	size_t start = text.find(key);
	if (start == Common::String::npos)
		return fallback;
	start += key.size();
	if (start < text.size() && text[start] == '\t')
		++start;
	size_t end = text.find('\t', start);
	if (end == Common::String::npos)
		end = text.size();
	if (end - start > 2 && text[start] == '"' && text[end - 1] == '"') {
		++start;
		--end;
	}
	return text.substr(start, end - start);
}

int32 Cue::number(const Common::String &key, int32 fallback) const {
	const Common::String value = get(key);
	return value.empty() ? fallback : atoi(value.c_str());
}

static Common::String variable(const State &state, const Common::String &arg, size_t &pos, uint depth) {
	Common::String name;
	if (pos < arg.size() && arg[pos] == '(') {
		const size_t end = arg.find(')', ++pos);
		if (end == Common::String::npos)
			return Common::String();
		name = arg.substr(pos, end - pos);
		pos = end + 1;
	} else {
		const size_t start = pos;
		while (pos < arg.size() && (Common::isAlnum(arg[pos]) || arg[pos] == '-' || arg[pos] == '_'))
			++pos;
		name = arg.substr(start, pos - start);
	}

	if (depth < 16 && pos + 1 < arg.size() && arg[pos] == '[') {
		++pos;
		Common::String index;
		if (arg[pos] == '$') {
			++pos;
			index = variable(state, arg, pos, depth + 1);
		} else {
			const size_t start = pos;
			while (pos < arg.size() && arg[pos] != ']')
				++pos;
			index = arg.substr(start, pos - start);
		}
		if (pos >= arg.size() || arg[pos] != ']')
			return Common::String();
		++pos;
		name += Common::String::format("[%d]", (int16)atoi(index.c_str()));
	}
	return state.fetch(name);
}

void Cue::expand(const State &state) {
	if (ret)
		ret->expand(state);
	// Expansion visits structured pairs only. A fetched value isn't rescanned.
	for (size_t pos = 0; pos + 4 < text.size() && text[pos + 4] == '\t';) {
		const bool port = !memcmp(text.c_str() + pos, "Port", 4);
		pos += 5;
		size_t end = text.find('\t', pos);
		if (end == Common::String::npos)
			end = text.size();
		if (!port && text.find('$', pos) < end) {
			const Common::String arg = text.substr(pos, end - pos);
			Common::String replacement;
			for (size_t i = 0; i < arg.size();) {
				const char ch = arg[i++];
				if (ch == '$')
					replacement += variable(state, arg, i, 0);
				else
					replacement += ch;
			}
			text.replace(pos, end - pos, replacement);
			end = pos + replacement.size();
		}
		pos = end + 1;
	}
}

uint32 Script::key(const Common::String &port, const Common::String &command) {
	uint32 hash = 0, sum = 0;
	for (uint i = 0; i < 2; ++i) {
		const Common::String &part = i ? command : port;
		for (uint j = 0; j < part.size(); ++j) {
			const byte c = part[j];
			hash = (hash * 7 + c * 11) % 65535;
			sum += c;
		}
	}
	return hash | ((sum & 255) << 16) | (((port.size() + command.size()) % 255) << 24);
}

// WORKAROUND: Repair only the affected Windows script rows. Cue keys and
// command names are otherwise case and whitespace sensitive.
static void fixHypermanCue(Common::String &line, Common::Array<Common::String> &lines) {
	if (line == "Tag \tfotest\tPort\t$state.variable\tCueI\t==\tVarI\tActivityID\tValL\t2") {
		// The mine and Emma also reach StateID 40. Only the Terminiter
		// mission should unlock the Terrarium instructions and Boxing.
		line.erase(line.find("fotest"), 2);
	} else if (line == "Tag \treturn\tport\tTime Out\tCueI\t2" || line == "Tag \tin\tport\tTime Out\tCueI\t2") {
		// Both halves of the Balloon callback must agree to restart the timer.
		line.setChar('P', line.find("port"));
	} else if (line == "Tag \tsend\tPort\t$state.variable\tCueI\tset   \tVarI\tCountCatapultFailures\tValL\t0") {
		line.erase(line.find("   "), 3);
	} else if (line == "Tag \tsend\tPort\t$stage\tCuei\tenable refresh") {
		line.setChar('I', line.find("Cuei") + 3);
	} else if (line == "Tag \ttest\tPort\t$state.variable\tCueI\t==\tVarI\tToeNailState\tValL\t3" &&
			   !lines.empty() && lines.back() == "Tag \ttest\tPort\t$state.variable\tCueI\t==\tVarI\tObjectSelected\tValL\t9") {
		// The Bedroom PDA tests the spider twice, consuming both samples.
		lines.back().replace(lines.back().size() - 1, 1, "10");
	} else if (line == "Tag \tpost\tPort\t$play\tCueI\tsegue\tScnI\tWood1" && !lines.empty() &&
			   lines.back() == "Tag \ttest\tPort\t$state.variable\tCueI\t>=\tVarI\tDeforestation\tValL\t4") {
		// The PDA should return to the same forest as the movie that opened it.
		line.setChar('2', line.size() - 1);
	}
}

static void fixCongoCue(Common::String &line) {
	// WORKAROUND: Both discs misspell these case-sensitive PDA clue
	// variables. PZVARS and MGVARS declare ZKarenSOS and MVpassedMaze.
	if (line.hasPrefix("Tag \ttest\tSkip\t0 ") && line.contains("\tPort\t$state.variable\tVarI\t")) {
		size_t pos = line.find("ZKarenS0S\t");
		if (pos != Common::String::npos)
			line.setChar('O', pos + 7);
		pos = line.find("MVpassedmaze\t");
		if (pos != Common::String::npos)
			line.setChar('M', pos + 8);
	} else if (line.hasSuffix("\tVarI\tPDATracArea\tValZ\t$KarinLocArea")) {
		// The mini PDA should use the same area as Karin's map blip.
		line.replace(line.find("$KarinLocArea"), 13, "$GKarinArea");
	} else if (line == "Tag \tsend\tPort    $stage.pointer  CueI    hide    Flag    1") {
		// M32N uses spaces on the close path. ShowAirClosed still
		// sends the matching show, just as ShowAirOpen does.
		line = "Tag \tsend\tPort\t$stage.pointer\tCueI\thide\tFlag\t1";
	} else if (line.hasSuffix("\tStaI\tCommChipSock")) {
		// After the chip burns out, refresh the same three-state
		// socket that accepted it in the first place.
		line.insertString("PDAB", line.find("CommChipSock"));
	} else if (line == "Tag \tsend\tPort\t$stage.standin\tCueI\thide\tStaI\tRammocom") {
		// Reopening the ammo chest must uncover the clips again.
		line = "Tag \tsend\tPort\t$stage.mouseregion\tCueI\thide\tResI\tRammocom";
	} else if (line == "Tag \tsend\tPort\t$stage.mouseregion\tCueI\thide\tResI\tDigiCam") {
		line = "Tag \tsend\tPort\t$stage.mouseregion\tCueI\thide\tResI\tMdigcam";
	} else if (line.hasSuffix("\tStaI\tiiDockey")) {
		line.deleteChar(line.find("iiDockey"));
	}
}

Script::Script(uint16 scene, uint32 serial, Common::SeekableReadStream &stream, bool congo) : _scene(scene), _serial(serial) {
	while (!stream.eos() && !stream.err()) {
		Cue row;
		row.text = stream.readLine();
		if (row.text.empty() || row.text[0] == '#')
			continue;
		if (congo)
			fixCongoCue(row.text);
		else
			fixHypermanCue(row.text, _lines);
		if (row.get("Tag ") == "in") {
			const Common::String port = row.get("Port");
			const Common::String command = row.get("CueI");
			if (!port.empty() && !command.empty()) {
				Handler handler;
				handler.key = key(port, command);
				handler.line = _lines.size();
				_handlers.push_back(handler);
			}
		}
		_lines.push_back(row.text);
	}
}

void Script::onLoad(SlickRockEngine &engine) const {
	Cue row;
	for (uint i = 0; i < _lines.size();) {
		row.text = _lines[i++];
		if (row.get("Tag ") == "onload" && row.get("Port").empty() && row.get("CueI").empty())
			i = execute(engine, i);
	}
}

void Script::receive(SlickRockEngine &engine, uint32 id) const {
	// Several handlers with the same key can run, each with its own tests.
	for (uint i = 0; i < _handlers.size(); ++i)
		if (_handlers[i].key == id)
			execute(engine, _handlers[i].line + 1);
}

uint Script::execute(SlickRockEngine &engine, uint line) const {
	Common::SharedPtr<Cue> pending;
	while (line < _lines.size()) {
		Cue cue;
		cue.scene = _scene;
		cue.text = _lines[line];
		const Common::String tag = cue.get("Tag ");
		if (tag == "in" || tag == "onload")
			break;
		++line;

		if (tag == "return") {
			// The next operation owns this completion. Hyperman addresses
			// the original script instance, even across a scene reload.
			if (!pending) {
				if (!engine.isCongo())
					cue.target = _serial;
				pending.reset(new Cue(cue));
			}
		} else if (tag == "test") {
			int yes = 0, no = -1;
			if (engine.isCongo()) {
				const Common::String skip = cue.get("Skip");
				if (!skip.empty() && sscanf(skip.c_str(), "%d %d", &yes, &no) != 2)
					break;
			}
			// Equal counts are unconditional skips. Some have no receiver.
			const int count = yes == no || engine.send(cue) == 0x10000 ? yes : no;
			if (count < 0)
				break;
			line += MIN<uint>(count, _lines.size() - line);
		} else if (tag == "send" || tag == "post" || (tag == "out" && !engine.isCongo())) {
			cue.ret = pending;
			pending.reset();
			if (tag == "send")
				engine.send(cue);
			else
				engine.post(cue);
		}
	}
	return line;
}

} // End of namespace SlickRock
