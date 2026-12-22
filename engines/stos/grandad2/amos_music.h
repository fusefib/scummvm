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

#ifndef STOS_GRANDAD2_AMOS_MUSIC_H
#define STOS_GRANDAD2_AMOS_MUSIC_H

#include "audio/mixer.h"
#include "common/array.h"
#include "common/noncopyable.h"
#include "common/path.h"
#include "common/scummsys.h"

namespace Stos {

namespace Grandad2 {

class AmosMusicBank : Common::NonCopyable {
public:
	explicit AmosMusicBank(Audio::Mixer *mixer);
	~AmosMusicBank();

	bool load(const Common::Path &path);
	bool isLoaded() const { return !_data.empty(); }

	// Streams borrow the samples until the bank is reloaded or destroyed.
	Audio::AudioStream *makeStream(uint oneBasedId, int outputRate) const;
	void play(uint oneBasedId);
	bool isPlaying() const;
	void setVolume(byte volume);
	void stop();

private:
	void clear();

	Audio::Mixer *const _mixer;
	Common::Array<byte> _data;
	uint32 _payloadOffset;
	uint32 _instrumentOffset;
	uint32 _musicOffset;
	uint32 _patternOffset;
	uint16 _instrumentCount;
	uint16 _musicCount;
	uint16 _patternCount;
	Audio::SoundHandle _handle;

	friend class AmosMusicStream;
};

} // namespace Grandad2

} // namespace Stos

#endif // STOS_GRANDAD2_AMOS_MUSIC_H
