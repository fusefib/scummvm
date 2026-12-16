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

#ifndef EARTHRISE_OPENING_H
#define EARTHRISE_OPENING_H

#include "earthrise/audio.h"

#include "common/events.h"
#include "common/queue.h"
#include "common/rect.h"

class OSystem;

namespace Audio {
class Mixer;
class SoundHandle;
}

namespace Earthrise {

class Route;
class ResourceManager;
class ResidentUIRenderer;
class GameTextCatalog;
struct GraphicsColors;
struct SayColors;

enum OpeningResult {
	kOpeningCompleted,
	kOpeningReplaced,
	kOpeningQuit,
	kOpeningFailed
};

OpeningResult runManualChallenge(OSystem &system, const ResidentUIRenderer &ui,
		const Common::Array<byte> &solCode, uint32 seed, char (&answer)[11]);
OpeningResult runSolIntro(OSystem &system, ResourceManager &resources,
		Audio::Mixer *mixer, Audio::SoundHandle &handle,
		const SoundCueLibrary &cues, SoundOutputMode mode, uint32 seed,
		Common::Array<byte> &finalFrame);
bool drawBootstrapNotice(Common::Array<byte> &frame, const ResidentUIRenderer &ui,
		const GraphicsColors &colors, const GameTextCatalog &catalog);
Common::Rect drawSayWindow(Common::Array<byte> &frame, const ResidentUIRenderer &ui,
		const Common::Array<Common::Array<byte> > &lines, const SayColors &colors,
		int topRow = -1);

class Opening {
public:
	Opening() : _active(false) {}
	void abandon() { _active = false; }
	bool active() const { return _active; }
	OpeningResult runRoom5(Route &route, OSystem &system, Audio::Mixer *mixer,
			Audio::SoundHandle &handle, const SoundCueLibrary &cues,
			SoundSequencer &sequencer, SoundOutputMode mode, Common::Queue<Common::Event> &keys,
			const ResidentUIRenderer &ui, const GameTextCatalog &catalog, uint32 noticeDeadline);
	// The host supplies the final input-aware MOVE before returning the pod to live.
	bool finishAfterMove(Route &route);

private:
	enum PollMode { kPage, kNotice, kKeepKeys };
	OpeningResult poll(Common::EventManager &events, Common::Queue<Common::Event> &keys,
			bool *accepted, PollMode mode = kPage);
	bool _active;
};

} // End of namespace Earthrise

#endif // EARTHRISE_OPENING_H
