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

#include "slickrock/stage.h"

#include "common/util.h"

#include "slickrock/script.h"
#include "slickrock/slickrock.h"
#include "slickrock/srf.h"

namespace SlickRock {

Common::Point Stage::point(const Common::String &text, int &z) {
	int x, y;
	if (sscanf(text.c_str(), "%d %d %d", &x, &y, &z) < 2)
		return Common::Point();
	return Common::Point(x, y);
}

void Stage::stop(Sprite *actor) {
	for (uint i = 0; i < _animations.size(); ++i) {
		if (_animations[i].actor == actor) {
			// Stop cancels the return but leaves the current image in place.
			_animations.remove_at(i);
			return;
		}
	}
}

void Stage::stopPointer() {
	if (_pointerActor) {
		stop(_pointerActor);
		_pointerActor->image.reset();
		_pointerActor = nullptr;
	}
}

bool Stage::loadFrames(Sprite *actor, uint16 score, Frames &frames) {
	// Directory order is lexical (0, 1, 10, ...). Resolve decimal indices.
	int count = _srf.number(score, "cFrames");
	if (_engine.isCongo()) {
		// Congo grows the score as it registers numbered frames. The
		// English scanner advertises eight but registers only four.
		count = 0;
		for (uint16 id = _srf.first(score); id; id = _srf.next(id)) {
			const int index = atoi(_srf.name(id).c_str());
			if (index < 0 || index >= 32767)
				return false;
			count = MAX(count, index + 1);
		}
	}
	if (count <= 0 || count > 32767)
		return false;
	for (int i = 0; i < count; ++i) {
		const uint16 frame = _srf.child(score, Common::String::format("%d", i));
		if (!frame)
			return false;

		// Congo scores refer to actor images. Hyperman stores each image
		// directly on its score frame.
		uint16 id = frame;
		if (_engine.isCongo())
			id = _srf.child(actor->id, _srf.info(frame, "Frame"));
		ImagePtr image = readImage(id);
		if (!image)
			return false;
		if (_engine.isCongo()) {
			int z = 0;
			const Common::Point origin = point(_srf.info(frame, "Origin"), z);
			image->crop.translate(origin.x, origin.y);
		}
		frames.push_back(image);
	}
	return true;
}

uint32 Stage::animate(const Cue &cue, bool preload) {
	const Common::String name = cue.get("ScoI");
	Sprite *actor = nullptr;
	uint16 score = 0;
	for (uint i = 0; i < _sprites.size(); ++i) {
		Sprite *s = _sprites[i];
		if (s->kind != kActor)
			continue;
		if (s->extension)
			score = _srf.child(s->extension, name);
		if (!score)
			score = _srf.child(s->id, name);
		if (score) {
			actor = s;
			break;
		}
	}
	if (!actor)
		return 0xa1;

	if (preload) {
		Frames frames;
		if (!_preloaded.contains(score) && loadFrames(actor, score, frames))
			_preloaded[score].swap(frames);
		return 0;
	}
	return startScore(actor, score, cue, false);
}

uint32 Stage::startScore(Sprite *actor, uint16 score, const Cue &cue, bool pointer) {
	if (actor == _pointerActor)
		return pointer ? 0 : 0x1a;
	for (uint i = 0; i < _animations.size(); ++i) {
		if (_animations[i].actor == actor)
			return 0x1a;
	}
	Animation a;
	if (_preloaded.contains(score))
		a.frames = _preloaded[score];
	else if (!loadFrames(actor, score, a.frames))
		return 0xa6;

	const int count = a.frames.size();
	const int flags = _engine.isCongo() ? 0 : cue.number("Flag");
	a.actor = actor;
	a.ret = cue.ret;
	a.loop = _srf.number(score, _engine.isCongo() ? "ContinuousLoop" : "fLooping") != 0;
	a.random = a.loop && count > 1 && _srf.number(score, "IsRandom");
	a.throttle = _srf.number(score, "Throttle");
	a.delay = 0;
	a.reverse = (flags & 1) != 0;
	a.frame = a.reverse ? count : -1;
	a.length = count;
	a.progress = 0;

	a.startZ = -1;
	a.start = point(cue.get("OrgX"), a.startZ);
	if (a.startZ == -1) {
		// Congo supplies OrgX for the map markers and sliding stones.
		// RKSTAGE 3:2910 uses the score only when Z is unspecified.
		if (_engine.isCongo()) {
			a.startZ = _srf.number(score, "Z");
			a.start = point(_srf.info(score, "Origin"), a.startZ) + a.frames.front()->crop.origin();
		} else {
			a.start = actor->anchor;
			a.startZ = actor->z;
		}
	}
	a.targetZ = -1;
	a.target = point(cue.get("DstX"), a.targetZ);
	a.moving = a.targetZ != -1;
	const Common::Rect &first = a.frames[a.reverse ? count - 1 : 0]->crop;
	const Common::Rect &last = a.frames[a.reverse ? 0 : count - 1]->crop;
	a.step = last.origin() - first.origin();
	bool mirrored = (flags & 2) != 0;
	if (mirrored && !a.moving) {
		// Emma grows in the Bedroom without a DstX. RKSTAGE 10:0377
		// uses the score's own displacement as the requested move
		// before compensating for the reflected frame positions.
		a.target = a.start + a.step;
		a.targetZ = a.startZ;
		a.moving = true;
	}
	const Common::String arc = cue.get("ArcX");
	a.curved = a.moving && !arc.empty();
	if (a.curved) {
		// RKSTAGE 13:0070 uses ArcX as the separation, height and
		// horizontal offset of the two control points.
		int offset = 0;
		const Common::Point span = point(arc, offset);
		a.control1 = a.start;
		a.control1.x += (a.target.x - a.start.x - span.x) / 2 + offset;
		a.control1.y += span.y;
		a.control2 = a.control1 + Common::Point(span.x, 0);
		a.length = 33;
	} else if (a.moving) {
		const Common::Point delta = a.target - a.start;
		const bool horizontal = ABS(a.step.x) >= ABS(a.step.y);
		const int extent = ABS(horizontal ? a.step.x : a.step.y);
		const int distance = ABS(horizontal ? delta.x : delta.y);
		const int repeats = extent ? MAX(1, (distance + extent / 2) / extent) : 1;
		a.length = repeats * (count - 1) + 1; // One shared endpoint between cycles.
		if (delta.x * a.step.x < 0)
			mirrored = true;
		if (mirrored)
			a.step.x = -a.step.x;
		// Spread the difference between natural and requested displacement
		// across the entire walk, including the first frame.
		a.residual.x = delta.x - repeats * a.step.x;
		a.residual.y = delta.y - repeats * a.step.y;
	}
	actor->anchor = a.start;
	actor->pos = a.start - first.origin();
	actor->mirrored = mirrored;
	actor->pointer = _srf.info(score, "Pointer", _srf.info(actor->id, "Pointer"));
	if (pointer) {
		// MoveTo anchors the first picture at the mouse. Subsequent
		// frames keep their offsets relative to that picture.
		stopPointer();
		_pointerActor = actor;
		_cursor = 0xffff;
		actor->pos = Common::Point() - first.origin();
		actor->image = a.frames.front();
		showCursorImage(*actor->image, Common::Point());
	} else {
		// Congo's prepared first frame becomes hittable on the first tick.
		actor->image = (a.reverse || _engine.isCongo()) ? ImagePtr() : a.frames.front();
		show(actor, a.startZ);
	}
	if (!_engine.isCongo())
		loadPalette(score);
	_animations.push_back(a);
	startTimer();
	return a.ret ? 1 : 0;
}

// RKSTAGE 13:0600 samples the cubic at t = 0..1 in steps of 1/32 and
// truncates both coordinates. The denominator is an exact power of two.
static int arcCoordinate(int p0, int p1, int p2, int p3, int t) {
	const int u = 32 - t;
	return (u * u * u * p0 + 3 * t * u * (u * p1 + t * p2) + t * t * t * p3) / 32768;
}

void Stage::advanceActors() {
	for (uint i = _animations.size(); i > 0; --i) {
		Animation &a = _animations[i - 1];
		if (a.delay > 0) {
			--a.delay;
			continue;
		}
		a.delay = a.throttle;
		const int count = a.frames.size();
		Sprite *actor = a.actor;
		if (a.random) {
			int next;
			do {
				next = randomIndex(count);
			} while (next == a.frame);
			if (next == count) {
				actor->pos += a.step;
				next = 1;
			}
			a.frame = next;
		} else {
			++a.progress;
			if (a.loop && a.progress == count) {
				a.progress = 0;
				a.frame = a.reverse ? count : -1;
			}
			a.frame += a.reverse ? -1 : 1;
			if (a.curved) {
				if (a.progress == a.length || count == 1)
					a.frame = 0;
				else if (a.frame == count || a.frame < 0)
					a.frame = a.reverse ? count - 2 : 1;
				const int t = a.progress - 1;
				const int x = arcCoordinate(a.start.x, a.control1.x, a.control2.x, a.target.x, t);
				const int y = arcCoordinate(a.start.y, a.control1.y, a.control2.y, a.target.y, t);
				actor->pos = Common::Point(x, y) - a.frames[a.frame]->crop.origin();
			} else if (a.moving) {
				if (count > 1 && (a.frame == count || a.frame < 0)) {
					a.frame = a.reverse ? count - 2 : 1;
					a.start += a.step;
				}
				const Common::Rect &first = a.frames[a.reverse ? count - 1 : 0]->crop;
				const Common::Rect &crop = a.frames[a.frame]->crop;
				actor->pos = a.start - first.origin();
				if (actor->mirrored)
					actor->pos.x += first.left + first.right - crop.left - crop.right;
				actor->pos.x += (int64)a.residual.x * a.progress / a.length;
				actor->pos.y += (int64)a.residual.y * a.progress / a.length;
				const int z = a.startZ + (int64)(a.targetZ - a.startZ) * a.progress / a.length;
				if (actor->z != z)
					show(actor, z);
			}
		}

		const ImagePtr &frame = a.frames[a.frame];
		if (actor != _pointerActor)
			_dirty = true;
		else if (actor->image != frame)
			showCursorImage(*frame, Common::Point() - actor->pos - frame->crop.origin());
		actor->image = frame;
		if (!a.loop && a.progress == a.length) {
			actor->anchor = a.moving ? a.target : actor->pos + actor->image->crop.origin();
			if (a.ret)
				_engine.post(*a.ret);
			_animations.remove_at(i - 1);
		}
	}
}

} // namespace SlickRock
