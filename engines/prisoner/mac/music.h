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

#ifndef PRISONER_MAC_MUSIC_H
#define PRISONER_MAC_MUSIC_H

#include "common/macresman.h"

#include "audio/midiparser_qt.h"

namespace Prisoner {

class MacMusic : public MidiParser_QT {
public:
	MacMusic();
	~MacMusic();
	bool loadMacMusic(uint32 soundIndex, bool loop, int16 loopCount);
	int16 getMacLoopCount() const { return _macLoopCount; }

protected:
	void sendMetaEventToDriver(byte type, const byte *data, uint16 length) override;

private:
	Common::MacResManager _macBank;
	int16 _macLoopCount;
};

} // End of namespace Prisoner

#endif // PRISONER_MAC_MUSIC_H
