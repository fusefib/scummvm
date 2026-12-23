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

#ifndef SLICKROCK_CONGO_MAC_GAME_H
#define SLICKROCK_CONGO_MAC_GAME_H

#include "common/events.h"
#include "common/queue.h"
#include "engines/engine.h"
#include "graphics/surface.h"
#include "slickrock/congo/mac/resources.h"
#include "slickrock/congo/mac/screen.h"
#include "slickrock/congo/mac/sound.h"
#include "video/smk_decoder.h"

namespace SlickRock {
namespace CongoMac {

class Game : public Engine {
public:
	explicit Game(OSystem *system);
	~Game() override;
	Common::Error run() override;
	bool hasFeature(EngineFeature feature) const override;
	void pauseEngineIntern(bool pause) override;
	void syncSoundSettings() override;

private:
	Resources _res;
	Sound _sound;
	Graphics::Surface _canvas;
	Screen _room;
	int _view, _pending, _palette, _cursor;
	byte _colors[768];
	bool _dirty, _busy;
	uint32 _pauseStart, _pausedTime;
	int _hover;

	enum Message { kIntro, kMenu, kNewGame, kPromo, kCredits, kNextCredit, kCreditMovie };
	Common::Queue<Message> _posts[2];
	int _posting;
	Message _alarm;
	uint32 _deadline;

	Video::SmackerDecoder _sprite;
	Common::Point _spritePos;
	const Graphics::Surface *_spriteFrame;

	uint32 now() const;
	void post(Message msg) { _posts[_posting].push(msg); }
	void after(uint32 delay, Message msg);
	void handle(Message msg);
	void enter(int view);
	void input(const Common::Event &event);
	void draw();
	void palette(int id);
	void cursor(int id, int frame = 0);
	bool firstRun();
	void menuHover(int id);
	void menuClick(int id);
	void startSprite(const Common::String &file, int x, int y);
	void stopSprite();
	void tickSprite();
	int movie(const char *folder, const Common::String &file, int x = 0, int y = 28,
			  int w = 0, int h = 0, int start = 1, const char *table = nullptr);
};

} // End of namespace CongoMac
} // End of namespace SlickRock

#endif // SLICKROCK_CONGO_MAC_GAME_H
