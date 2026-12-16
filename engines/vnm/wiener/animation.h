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

#ifndef VNM_WIENER_ANIMATION_H
#define VNM_WIENER_ANIMATION_H

#include "vnm/wiener/graphics.h"

namespace VNM {

class Program;

namespace Wiener {

class Clock;
class Sound;

class AnimationPlayer {
public:
	AnimationPlayer(Program &program, Clock &clock, Scene &scene, Sound &sound);
	~AnimationPlayer();

	bool replace(uint32 address);
	void remove(uint32 address, bool stopSound = true);
	bool isActive(uint32 address) const;
	void update();
	bool clear();
	void setFrameTicks(uint32 ticks) { _frameTicks = ticks; }
	uint32 frameTicks() const { return _frameTicks; }
	void setLatenessLimit(uint32 milliseconds) { _latenessLimit = milliseconds; }
	bool unsupported() const { return _unsupported; }
	const Common::String &getError() const { return _error; }

private:
	struct Frame {
		uint16 ticks;
		byte layer;
		Common::Array<GraphicPart> parts;
	};
	struct Snippet {
		uint32 address;
		Common::Array<Frame> frames;
	};
	struct Entry {
		uint16 mode;
		uint32 offset;
		uint snippet;
	};
	struct Stream {
		Common::Array<Entry> entries;
		int entry;
		uint frame;
		uint mode;
		uint pattern;
		uint32 window;
		uint32 nextEntry;
		uint32 nextFrame;
	};
	struct Animation {
		uint32 address;
		uint32 start;
		uint32 lastProgress;
		uint16 sound;
		bool active;
		Common::Array<Stream> streams;
		Common::Array<Snippet> snippets;
	};

	Program &_program;
	Clock &_clock;
	Scene &_scene;
	Sound &_sound;
	Common::Array<Animation *> _animations;
	uint32 _frameTicks;
	uint32 _latenessLimit;
	uint32 _nextWindow;
	Common::String _error;
	bool _unsupported;

	bool fail(const char *message, bool unsupported = false);
	bool reference(uint32 &pc, uint16 type, uint32 &value);
	bool loadSnippet(Animation &animation, uint32 address, uint &index);
	bool loadAnimation(Animation &animation);
	void dispose(Animation *animation);
	void showFrame(Animation &animation, Stream &stream);
	void advance(Animation &animation, uint32 now, bool &deferred);
	AnimationPlayer(const AnimationPlayer &);
	AnimationPlayer &operator=(const AnimationPlayer &);
};

} // End of namespace Wiener

} // End of namespace VNM

#endif // VNM_WIENER_ANIMATION_H
