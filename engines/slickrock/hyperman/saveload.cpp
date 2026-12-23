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

#include "slickrock/slickrock.h"

#include "common/savefile.h"
#include "common/serializer.h"
#include "gui/message.h"

namespace SlickRock {

// The desk script owns slot selection and overwrite confirmation. After a
// restore it posts Goto Office, so there is no suspended scene to recreate.
uint32 SlickRockEngine::desk(const Common::String &command, const Cue &cue) {
	const int slot = cue.number("Flag");
	if (slot < 1 || slot > 6 || _srf.name(cue.scene) != "SaveRestore")
		return 0x12;
	if (command == "is game")
		return _saveFileMan->exists(getSaveStateName(slot)) ? 0x10000 : 0;

	Common::Error result;
	if (command == "save")
		result = saveGameState(slot, Common::String::format("Hyperman %d", slot));
	else if (command == "restore")
		result = loadGameState(slot);
	else
		return 0x12;
	if (result.getCode() != Common::kNoError) {
		GUI::MessageDialog dialog(result.getTranslatedDesc());
		dialog.runModal();
		return 0x10;
	}
	return 0;
}

bool State::syncDesk(Common::Serializer &s) {
	// At the desk every live variable is numeric. Loaded names, bounds and
	// profile bindings come from the SRF, in the same order on every visit.
	Common::Array<Variable> variables;
	Common::Array<Timer> timers;
	if (s.isLoading()) {
		variables = _variables;
		timers = _timers;
	}
	Common::Array<Variable> &vars = s.isLoading() ? variables : _variables;
	Common::Array<Timer> &clocks = s.isLoading() ? timers : _timers;
	for (uint i = 0; i < vars.size(); ++i) {
		Variable &v = vars[i];
		if (!v.scene)
			continue;
		s.syncAsSint32LE(v.current.number);
		if (v.reflect) {
			// Win16 and version 1 omitted the direction of the mirrors and
			// Terrarium controls. Old saves start as in a fresh session.
			if (s.isLoading())
				v.backwards = false;
			s.syncAsByte(v.backwards, 2);
		}
		if (!v.order.empty()) {
			s.syncBytes(v.order.begin(), v.order.size());
			for (uint j = 0; j < v.order.size(); ++j)
				if (v.order[j] >= v.order.size())
					return false;
		}
	}
	const uint32 now = _engine.now();
	for (uint i = 0; i < clocks.size(); ++i) {
		Timer &timer = clocks[i];
		if (!timer.scene)
			continue;
		uint32 left = timer.armed ? timer.deadline - now : timer.remaining;
		s.syncAsByte(timer.armed);
		s.syncAsUint32LE(left);
		if (s.isLoading()) {
			timer.remaining = left;
			timer.deadline = now + left;
			timer.ret.reset();
		}
	}

	uint32 end = MKTAG('D', 'E', 'S', 'K');
	s.syncAsUint32BE(end);
	if (s.err() || end != MKTAG('D', 'E', 'S', 'K'))
		return false;
	if (s.isLoading()) {
		_variables.swap(variables);
		_timers.swap(timers);
	}
	return true;
}

} // End of namespace SlickRock
