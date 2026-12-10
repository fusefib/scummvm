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

#ifndef PRISONER_MAC_MUX_H
#define PRISONER_MAC_MUX_H

#include "common/array.h"
#include "common/file.h"
#include "common/str.h"

#include "audio/mixer.h"

namespace Audio {
class QueuingAudioStream;
}

namespace Prisoner {

class PrisonerEngine;

class MacMuxReader {
public:
	enum MacPacketType {
		kMacEndOfFile = 0x04,
		kMacEndOfFrame = 0x05,
		kMacAudio = 0x06,
		kMacInitialAudio = 0x07,
		kMacVideo = 0x6f,
		kMacPalette = 0x70
	};

	MacMuxReader();
	// The caller owns stream and must keep it alive until closeMacStream().
	bool openMacStream(Common::SeekableReadStream *stream);
	void closeMacStream();
	bool readMacPacket();

	uint16 getMacWidth() const { return _macWidth; }
	uint16 getMacHeight() const { return _macHeight; }
	uint16 getMacFrameRate() const { return _macFrameRate; }
	uint16 getMacSampleRate() const { return _macSampleRate; }
	uint16 getMacPacketType() const { return _macPacketType; }
	const byte *getMacFrame() const { return _macFrame.empty() ? nullptr : &_macFrame[0]; }
	const byte *getMacPalette() const { return _macPalette; }
	bool hasMacPalette() const { return _macHasPalette; }
	const Common::Array<byte> &getMacAudio() const { return _macAudio; }
	uint64 getMacAudioSamples() const { return _macAudioSamples; }
	bool isMacEndOfFile() const { return _macEndOfFile; }
	const Common::String &getMacError() const { return _macError; }

private:
	Common::SeekableReadStream *_macStream;
	Common::Array<byte> _macFrame;
	Common::Array<byte> _macAudio;
	byte _macPalette[768];
	uint16 _macWidth;
	uint16 _macHeight;
	uint16 _macFrameRate;
	uint16 _macSampleRate;
	uint16 _macPacketType;
	uint64 _macAudioSamples;
	bool _macEndOfFile;
	bool _macHasPalette;
	bool _macHaveKeyframe;
	Common::String _macError;

	bool readMacVideoPacket(uint32 size);
	bool unpackMacVideo(const byte *source, uint32 sourceSize, byte *dest, uint32 destSize);
	bool decodeMacFrame(const byte *commands, uint32 commandSize, const byte *pixels,
		uint32 pixelSize, bool keyframe);
	bool failMac(const char *message);
};

class MacMuxPlayer {
public:
	explicit MacMuxPlayer(PrisonerEngine *vm);
	~MacMuxPlayer();

	bool openMac(const char *filename);
	bool playMac();
	void closeMac();

private:
	PrisonerEngine *_vm;
	Common::File _macFile;
	MacMuxReader _macReader;
	Audio::QueuingAudioStream *_macAudioStream;
	Audio::SoundHandle _macSound;
	bool _macStarted;
	uint32 _macStartTime;

	bool queueMacAudio();
	void startMacPlayback();
	bool waitMacUntil(uint32 milliseconds);
	bool waitMacForAudio();
	uint32 getMacElapsedTime() const;
	void presentMacFrame();
};

} // End of namespace Prisoner

#endif // PRISONER_MAC_MUX_H
