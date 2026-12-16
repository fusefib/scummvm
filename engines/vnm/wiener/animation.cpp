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

#include "vnm/wiener/animation.h"
#include "vnm/wiener/clock.h"
#include "vnm/program.h"
#include "vnm/wiener/sound.h"

namespace VNM {

namespace Wiener {

AnimationPlayer::AnimationPlayer(Program &program, Clock &clock, Scene &scene, Sound &sound)
	: _program(program), _clock(clock), _scene(scene), _sound(sound),
	_frameTicks(0), _latenessLimit(0), _nextWindow(1), _unsupported(false) {
}

AnimationPlayer::~AnimationPlayer() {
	while (!_animations.empty())
		remove(_animations[0]->address);
}

bool AnimationPlayer::clear() {
	while (!_animations.empty()) {
		remove(_animations[0]->address);
		if (!_scene.present())
			return fail(_scene.getError().c_str());
	}
	return true;
}

bool AnimationPlayer::fail(const char *message, bool unsupported) {
	_error = message;
	_unsupported = unsupported;
	return false;
}

bool AnimationPlayer::reference(uint32 &pc, uint16 type, uint32 &value) {
	Item item;
	if (!_program.readItem(pc, item))
		return fail("Truncated animation reference");
	if (item.type == 0x0b) {
		if (!_program.getVariable(item.value, value))
			return fail("Invalid animation variable");
	} else if (item.type == type) {
		value = item.value;
	} else {
		return fail("Animation operand type is not implemented", true);
	}
	return true;
}

bool AnimationPlayer::loadSnippet(Animation &animation, uint32 address, uint &index) {
	for (uint i = 0; i < animation.snippets.size(); ++i) {
		if (animation.snippets[i].address == address) {
			index = i;
			return true;
		}
	}
	uint32 pc = address;
	uint16 count = 0;
	if (address && (!_program.readUint16(pc, count) || (count && !_program.contains(pc, uint32(count) * 6))))
		return fail("Truncated animation snippet");
	index = animation.snippets.size();
	animation.snippets.resize(index + 1);
	Snippet &snippet = animation.snippets[index];
	snippet.address = address;
	snippet.frames.resize(count);
	for (uint i = 0; i < count; ++i) {
		Frame &frame = snippet.frames[i];
		uint16 unused = 0;
		byte parts = 0;
		if (!_program.readUint16(pc, unused) || !_program.readUint16(pc, frame.ticks) ||
			!_program.readByte(pc, frame.layer) || !_program.readByte(pc, parts) ||
			(parts && !_program.contains(pc, uint32(parts) * 6)))
			return fail("Truncated animation frame");
		for (uint j = 0; j < parts; ++j) {
			uint16 id = 0;
			uint16 x = 0;
			uint16 y = 0;
			_program.readUint16(pc, id);
			_program.readUint16(pc, x);
			_program.readUint16(pc, y);
			GraphicPart part;
			part.graphic = _scene.loadGraphic(id);
			if (!part.graphic)
				return fail(_scene.getError().c_str());
			part.x = int16(x);
			part.y = int16(y);
			frame.parts.push_back(part);
		}
	}
	return true;
}

bool AnimationPlayer::loadAnimation(Animation &animation) {
	uint32 pc = animation.address;
	Item item;
	if (!_program.readItem(pc, item))
		return fail("Truncated animation");
	if (item.type == 0x0e) {
		animation.sound = item.value;
		if (item.value > 65535 || !_program.readItem(pc, item))
			return fail("Invalid animation sound or stream list");
	}
	while (item.type != 1) {
		uint32 address = item.value;
		if (item.type == 0x0b) {
			if (!_program.getVariable(item.value, address))
				return fail("Invalid stream variable");
		} else if (item.type != 0x103) {
			return fail("Animation stream type is not implemented", true);
		}
		if (address) {
			uint32 entryPC = address;
			uint16 count = 0;
			if (!_program.readUint16(entryPC, count) || (count && !_program.contains(entryPC, uint32(count) * 12)))
				return fail("Truncated animation stream");
			Stream stream;
			stream.entry = -1;
			stream.frame = stream.mode = stream.pattern = 0;
			stream.window = 0;
			stream.nextEntry = stream.nextFrame = 0;
			for (uint i = 0; i < count; ++i) {
				Entry entry;
				uint32 snippet = 0;
				_program.readUint16(entryPC, entry.mode);
				_program.readUint32(entryPC, entry.offset);
				if (entry.mode > 3)
					return fail("Animation mode is not implemented", true);
				if (!reference(entryPC, 0x76, snippet) || !loadSnippet(animation, snippet, entry.snippet))
					return false;
				stream.entries.push_back(entry);
			}
			animation.streams.insert_at(0, stream);
		}
		if (!_program.readItem(pc, item))
			return fail("Unterminated animation stream list");
	}
	return true;
}

void AnimationPlayer::dispose(Animation *animation) {
	for (uint i = 0; i < animation->streams.size(); ++i)
		_scene.closeWindow((uint64(1) << 32) | animation->streams[i].window);
	for (uint i = 0; i < animation->snippets.size(); ++i) {
		Snippet &snippet = animation->snippets[i];
		for (uint j = 0; j < snippet.frames.size(); ++j) {
			for (uint k = 0; k < snippet.frames[j].parts.size(); ++k)
				_scene.releaseGraphic(snippet.frames[j].parts[k].graphic);
		}
	}
	delete animation;
}

void AnimationPlayer::showFrame(Animation &animation, Stream &stream) {
	const Entry &entry = stream.entries[stream.entry];
	const Snippet &snippet = animation.snippets[entry.snippet];
	if (snippet.frames.empty())
		return;
	const Frame &frame = snippet.frames[stream.frame];
	if (!stream.window)
		stream.window = _nextWindow++;
	// Instance windows must not alias script descriptor addresses.
	_scene.putWindow((uint64(1) << 32) | stream.window, frame.layer, frame.parts);
}

bool AnimationPlayer::replace(uint32 address) {
	if (!address)
		return true;
	Animation *animation = new Animation();
	animation->address = address;
	animation->sound = 0;
	animation->active = false;
	animation->start = animation->lastProgress = 0;
	if (!loadAnimation(*animation)) {
		dispose(animation);
		return false;
	}
	Audio::AudioStream *sound = animation->sound ? _sound.load(animation->sound) : nullptr;
	if (animation->sound && !sound) {
		dispose(animation);
		return fail(_sound.getError().c_str(), _sound.unsupported());
	}
	const uint32 previous = _animations.empty() ? 0 : _animations[0]->address;
	remove(address);
	if (sound) {
		_sound.stop(3);
		_sound.start(sound, 3);
	}
	animation->start = animation->lastProgress = _clock.animationTime();
	animation->active = !animation->streams.empty();
	for (uint i = 0; i < animation->streams.size(); ++i) {
		Stream &stream = animation->streams[i];
		if (stream.entries.empty())
			continue;
		stream.nextEntry = animation->start + stream.entries[0].offset;
		if (stream.nextEntry > animation->start)
			continue;
		stream.entry = 0;
		stream.mode = stream.entries[0].mode;
		const Snippet &snippet = animation->snippets[stream.entries[0].snippet];
		if (!snippet.frames.empty()) {
			// The first delay uses raw ticks rather than milliseconds.
			stream.nextFrame = animation->start + (_frameTicks ? _frameTicks : snippet.frames[0].ticks);
			showFrame(*animation, stream);
		}
		stream.nextEntry = stream.entries.size() > 1 ? animation->start + stream.entries[1].offset : 0;
	}
	_animations.insert_at(0, animation);
	// Opcode 0x104 replaces the previous front animation without stopping its sound.
	if (previous && previous != address)
		remove(previous, false);
	return true;
}

bool AnimationPlayer::isActive(uint32 address) const {
	for (uint i = 0; i < _animations.size(); ++i) {
		if (_animations[i]->address == address)
			return _animations[i]->active;
	}
	return false;
}

void AnimationPlayer::remove(uint32 address, bool stopSound) {
	for (uint i = 0; i < _animations.size(); ++i) {
		Animation *animation = _animations[i];
		if (animation->address != address)
			continue;
		if (stopSound && animation->sound)
			_sound.stop(3);
		dispose(animation);
		_animations.remove_at(i);
		return;
	}
}

static uint32 clockDistance(uint32 a, uint32 b) {
	const uint32 difference = a - b;
	return (difference & 0x80000000U) ? 0U - difference : difference;
}

void AnimationPlayer::advance(Animation &animation, uint32 now, bool &deferred) {
	uint active = 0;
	for (uint i = 0; i < animation.streams.size() && !deferred; ++i) {
		Stream &stream = animation.streams[i];
		if (stream.entry < 0)
			continue;
		bool pending = stream.nextEntry != 0;
		if (stream.nextEntry && clockDistance(stream.nextEntry, now) > 90000) {
			deferred = true;
			break;
		}
		if (stream.nextEntry && now >= stream.nextEntry) {
			++stream.entry;
			stream.mode = stream.entries[stream.entry].mode;
			stream.frame = 0;
			const Snippet &snippet = animation.snippets[stream.entries[stream.entry].snippet];
			stream.nextFrame = snippet.frames.empty() ? 0 : now;
			stream.nextEntry = uint(stream.entry + 1) < stream.entries.size() ?
				animation.start + stream.entries[stream.entry + 1].offset : 0;
			pending = true;
		}
		const Snippet &snippet = animation.snippets[stream.entries[stream.entry].snippet];
		if (!snippet.frames.empty() && stream.nextFrame) {
			if (clockDistance(stream.nextFrame, now) > 90000) {
				deferred = true;
				break;
			}
			pending = true;
			if (now >= stream.nextFrame) {
				if (stream.mode <= 1) {
					if (stream.frame + 1 < snippet.frames.size()) {
						++stream.frame;
					} else if (!stream.mode) {
						stream.frame = 0;
					} else {
						stream.mode = 2;
						stream.nextFrame = 0;
					}
				} else if (stream.mode == 2) {
					if (uint(stream.entry + 1) == stream.entries.size())
						stream.nextFrame = 0;
				} else {
					static const byte kFrameSteps[] = {1, 2, 3, 1, 2, 2, 1, 3, 1};
					const uint oldFrame = stream.frame;
					uint step = 1;
					if (stream.pattern == ARRAYSIZE(kFrameSteps))
						stream.pattern = 0;
					else
						step = kFrameSteps[stream.pattern++];
					stream.frame = (stream.frame + step) % snippet.frames.size();
					if (stream.frame == oldFrame)
						stream.frame = (stream.frame + 1) % snippet.frames.size();
				}
				if (stream.nextFrame) {
					const uint32 ticks = _frameTicks ? _frameTicks : snippet.frames[stream.frame].ticks;
					stream.nextFrame = now + (ticks * 1000U) / 60;
				}
				showFrame(animation, stream);
			}
		}
		if (pending)
			++active;
	}
	if (active)
		animation.lastProgress = now;
	else
		animation.active = false;
}

void AnimationPlayer::update() {
	const uint32 now = _clock.animationTime();
	bool deferred = false;
	for (uint i = 0; i < _animations.size(); ++i) {
		Animation &animation = *_animations[i];
		if (animation.active)
			advance(animation, now, deferred);
		if (_latenessLimit && clockDistance(now, animation.lastProgress) > _latenessLimit)
			animation.active = false;
	}
}

} // End of namespace Wiener

} // End of namespace VNM
