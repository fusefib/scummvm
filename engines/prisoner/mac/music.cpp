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

#include "common/concatstream.h"
#include "common/ptr.h"
#include "common/textconsole.h"

#include "prisoner/mac/music.h"

namespace Prisoner {

MacMusic::MacMusic() : _macLoopCount(0) {
	const Common::Path path("Music");
	if (!_macBank.open(path) || !_macBank.hasResFork())
		warning("Macintosh Music bank resource fork is unavailable; using KSOUND MIDI music");
}

MacMusic::~MacMusic() {
	unloadMusic();
}

bool MacMusic::loadMacMusic(uint32 soundIndex, bool loop, int16 loopCount) {
	static const byte macMusicCues[] = {
		28, 3, 22, 9, 26, 27, 18, 50, 45, 7, 48, 13, 25, 40, 19,
		26, 9, 11, 12, 6, 8, 24, 1, 10, 24, 2, 11, 3, 21, 51,
		17, 7, 13, 14, 20, 9, 28, 23, 16, 9, 2, 28, 28, 14, 16
	};
	if (soundIndex >= ARRAYSIZE(macMusicCues) || !_macBank.hasResFork())
		return false;

	const Common::String cueName = Common::String::format("%u.MID", macMusicCues[soundIndex]);
	Common::SeekableReadStream *movie = _macBank.getResource(MKTAG('m', 'o', 'o', 'v'), cueName);
	if (!movie)
		error("Macintosh Music bank is missing cue %s for KSOUND entry %u", cueName.c_str(), soundIndex);
	Common::SeekableReadStream *dataFork = Common::MacResManager::openFileOrDataFork(Common::Path("Music"));
	if (!dataFork) {
		delete movie;
		error("Macintosh Music bank data fork is unavailable");
	}

	Common::Array<Common::SharedPtr<Common::SeekableReadStream> > streams;
	streams.push_back(Common::SharedPtr<Common::SeekableReadStream>(dataFork));
	streams.push_back(Common::SharedPtr<Common::SeekableReadStream>(movie));
	if (!loadFromContainerStream(new Common::ConcatReadStream(streams)))
		error("Cannot read Macintosh Music cue %s", cueName.c_str());
	_macLoopCount = loop ? (loopCount <= 0 ? -1 : loopCount) : 1;
	return true;
}

void MacMusic::sendMetaEventToDriver(byte type, const byte *data, uint16 length) {
	if (type == 0x2f) {
		if (_macLoopCount > 0)
			--_macLoopCount;
		if (_macLoopCount != 0 && startPlaying())
			return;
	}
	MidiParser_QT::sendMetaEventToDriver(type, data, length);
}

} // End of namespace Prisoner
