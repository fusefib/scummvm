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

#include "common/endian.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "audio/audiostream.h"
#include "audio/decoders/raw.h"

#include "graphics/paletteman.h"

#include "prisoner/prisoner.h"
#include "prisoner/mac/mux.h"

namespace Prisoner {

namespace {

// Control words and byte operands share one cursor. Decompression consumes the
// high 31 bits of each BE word; the frame codec consumes all 32 high-first bits.
class MacMuxBitReader {
public:
	MacMuxBitReader(const byte *data, uint32 size, uint bitsPerWord)
		: _macData(data), _macSize(size), _macPosition(0), _macBits(0),
		  _macBitsLeft(0), _macBitsPerWord(bitsPerWord), _macValid(true) {}

	bool readMacBit() {
		if (_macBitsLeft == 0) {
			if (_macPosition > _macSize || _macSize - _macPosition < 4) {
				_macValid = false;
				return false;
			}
			_macBits = READ_BE_UINT32(_macData + _macPosition);
			_macPosition += 4;
			_macBitsLeft = _macBitsPerWord;
		}
		const bool result = (_macBits & 0x80000000U) != 0;
		_macBits <<= 1;
		--_macBitsLeft;
		return result;
	}

	byte readMacByte() {
		if (_macPosition >= _macSize) {
			_macValid = false;
			return 0;
		}
		return _macData[_macPosition++];
	}

	bool isMacValid() const { return _macValid; }

private:
	const byte *_macData;
	uint32 _macSize;
	uint32 _macPosition;
	uint32 _macBits;
	uint _macBitsLeft;
	uint _macBitsPerWord;
	bool _macValid;
};

} // End of anonymous namespace

MacMuxReader::MacMuxReader() : _macStream(nullptr) {
	closeMacStream();
}

void MacMuxReader::closeMacStream() {
	_macStream = nullptr;
	_macFrame.clear();
	_macAudio.clear();
	memset(_macPalette, 0, sizeof(_macPalette));
	_macWidth = _macHeight = _macFrameRate = _macSampleRate = 0;
	_macPacketType = 0;
	_macAudioSamples = 0;
	_macEndOfFile = _macHasPalette = _macHaveKeyframe = false;
	_macError.clear();
}

bool MacMuxReader::failMac(const char *message) {
	_macError = message;
	return false;
}

bool MacMuxReader::openMacStream(Common::SeekableReadStream *stream) {
	closeMacStream();
	if (!stream || stream->size() < 32 || !stream->seek(0))
		return failMac("Missing Macintosh MUX header");

	byte header[32];
	if (stream->read(header, sizeof(header)) != sizeof(header))
		return failMac("Truncated Macintosh MUX header");
	if (READ_BE_UINT32(header) != 0x0000aa07)
		return failMac("Unrecognized Macintosh MUX signature");

	const uint16 dataOffset = READ_BE_UINT16(header + 4);
	_macSampleRate = READ_BE_UINT16(header + 14);
	_macFrameRate = READ_BE_UINT16(header + 26);
	_macWidth = READ_BE_UINT16(header + 28);
	_macHeight = READ_BE_UINT16(header + 30);
	if (dataOffset < 32 || dataOffset > stream->size() || (dataOffset - 32) % 4 != 0)
		return failMac("Invalid Macintosh MUX data offset");
	if (!_macWidth || !_macHeight || _macWidth > 640 || _macHeight > 480 ||
			!_macFrameRate || _macFrameRate > 60 || _macSampleRate > 48000)
		return failMac("Unsupported Macintosh MUX dimensions or rate");

	// The index skips preceding audio packets; play packets in file order.
	if (stream->err() || !stream->seek(dataOffset))
		return failMac("Could not seek to Macintosh MUX packets");
	_macFrame.resize((uint32)_macWidth * _macHeight);
	memset(&_macFrame[0], 0, _macFrame.size());
	_macStream = stream;
	return true;
}

bool MacMuxReader::readMacPacket() {
	if (!_macStream || _macEndOfFile || !_macError.empty())
		return false;
	_macAudio.clear();
	if (_macStream->pos() > _macStream->size() || _macStream->size() - _macStream->pos() < 6)
		return failMac("Missing Macintosh MUX end marker");

	_macPacketType = _macStream->readUint16LE();
	const uint32 size = _macStream->readUint32BE();
	if (size > (uint64)(_macStream->size() - _macStream->pos()))
		return failMac("Truncated Macintosh MUX packet");

	switch (_macPacketType) {
	case kMacEndOfFile:
		if (size != 0 || _macStream->pos() != _macStream->size())
			return failMac("Invalid Macintosh MUX end marker");
		_macEndOfFile = true;
		break;
	case kMacEndOfFrame:
		if (size != 2)
			return failMac("Invalid Macintosh MUX frame marker");
		_macStream->readUint16BE(); // Original sequential frame marker.
		break;
	case kMacInitialAudio:
	case kMacAudio:
		if (!_macSampleRate || size > (uint32)_macSampleRate * 4)
			return failMac("Invalid Macintosh MUX audio packet");
		_macAudio.resize(size);
		if (size && _macStream->read(&_macAudio[0], size) != size)
			return failMac("Truncated Macintosh MUX audio");
		_macAudioSamples += size; // Mono, unsigned 8-bit PCM.
		break;
	case kMacPalette:
		if (size != sizeof(_macPalette) || _macStream->read(_macPalette, size) != size)
			return failMac("Invalid Macintosh MUX palette");
		_macHasPalette = true;
		break;
	case kMacVideo:
		if (!readMacVideoPacket(size))
			return false;
		break;
	default:
		return failMac("Unrecognized Macintosh MUX packet type");
	}
	if (_macStream->err())
		return failMac("Could not read Macintosh MUX packet");
	return true;
}

bool MacMuxReader::readMacVideoPacket(uint32 size) {
	if (size < 14)
		return failMac("Truncated Macintosh MUX video header");
	const uint16 flags = _macStream->readUint16BE();
	_macStream->readUint32BE(); // Unused video-header word.
	const uint32 commandSize = _macStream->readUint32BE();
	const uint32 pixelSize = _macStream->readUint32BE();
	const uint32 storedSize = size - 14;
	// Both codecs expand to this fixed image. Bound temporary storage as well
	// as each output run; eight bytes per pixel leaves room for control words.
	const uint32 maximumSize = _macFrame.size() * 8 + 32;
	if ((flags & ~6U) || !commandSize || commandSize > maximumSize ||
			pixelSize > maximumSize - commandSize || storedSize > maximumSize)
		return failMac("Invalid Macintosh MUX video buffers");
	const bool keyframe = !(flags & 2);
	// Unchanged delta frames legitimately have a command buffer and zero
	// pixel bytes. The previous image is retained without reading commands.
	if (!keyframe && !_macHaveKeyframe)
		return failMac("Macintosh MUX delta frame precedes its keyframe");

	Common::Array<byte> stored;
	stored.resize(storedSize);
	if (storedSize && _macStream->read(&stored[0], storedSize) != storedSize)
		return failMac("Truncated Macintosh MUX video data");
	Common::Array<byte> expanded;
	const byte *data;
	if (flags & 4) {
		expanded.resize(commandSize + pixelSize);
		if (!unpackMacVideo(stored.empty() ? nullptr : &stored[0], storedSize,
				&expanded[0], expanded.size()))
			return false;
		data = &expanded[0];
	} else {
		if (storedSize != commandSize + pixelSize)
			return failMac("Macintosh MUX video size does not match its header");
		data = &stored[0];
	}
	if (!decodeMacFrame(data, commandSize, data + commandSize, pixelSize, keyframe))
		return false;
	_macHaveKeyframe = true;
	return true;
}

bool MacMuxReader::unpackMacVideo(const byte *source, uint32 sourceSize,
		byte *dest, uint32 destSize) {
	MacMuxBitReader bits(source, sourceSize, 31);
	uint32 position = 0;
	bool highNibble = true;
	byte lengths = 0;
	while (position < destSize) {
		const bool literal = bits.readMacBit();
		const byte offset = literal ? 0 : bits.readMacByte();
		if (highNibble)
			lengths = bits.readMacByte();
		uint length = (highNibble ? lengths >> 4 : lengths & 15) + (literal ? 1 : 2);
		highNibble = !highNibble;
		if (!bits.isMacValid() || (!literal && (!offset || offset > position)))
			return failMac("Invalid Macintosh MUX compressed run");
		// The final run is clipped by the encoded expanded size, as in DOS.
		length = MIN<uint32>(length, destSize - position);
		while (length--) {
			const byte value = literal ? bits.readMacByte() : dest[position - offset];
			if (!bits.isMacValid())
				return failMac("Truncated Macintosh MUX compressed data");
			dest[position++] = value;
		}
	}
	return true;
}

bool MacMuxReader::decodeMacFrame(const byte *commands, uint32 commandSize,
		const byte *pixels, uint32 pixelSize, bool keyframe) {
	MacMuxBitReader bits(commands, commandSize, 32);
	uint32 position = 0;
	uint32 pixelPosition = 0;
	bool highNibble = true;
	byte lengths = 0;
	while (pixelPosition < pixelSize) {
		uint length;
		if (!bits.readMacBit()) {
			length = 1;
		} else if (!bits.readMacBit()) {
			if (highNibble)
				lengths = bits.readMacByte();
			length = highNibble ? lengths >> 4 : lengths & 15;
			length = length ? length + 4 : bits.readMacByte() + 20;
			highNibble = !highNibble;
		} else if (!bits.readMacBit()) {
			length = 2;
		} else if (!bits.readMacBit()) {
			length = 3;
		} else if (keyframe || !bits.readMacBit()) {
			length = 4;
		} else {
			const uint skip = bits.readMacByte();
			if (!bits.isMacValid() || skip > _macFrame.size() - position)
				return failMac("Invalid Macintosh MUX delta skip");
			position += skip;
			continue;
		}
		if (!bits.isMacValid() || length > _macFrame.size() - position)
			return failMac("Invalid Macintosh MUX pixel run");
		memset(&_macFrame[position], pixels[pixelPosition++], length);
		position += length;
	}
	if (keyframe && position != _macFrame.size())
		return failMac("Incomplete Macintosh MUX keyframe");
	return true;
}

MacMuxPlayer::MacMuxPlayer(PrisonerEngine *vm)
	: _vm(vm), _macAudioStream(nullptr), _macStarted(false),
	  _macStartTime(0) {
}

MacMuxPlayer::~MacMuxPlayer() {
	closeMac();
}

bool MacMuxPlayer::openMac(const char *filename) {
	closeMac();
	if (!_macFile.open(filename))
		return false;
	if (!_macReader.openMacStream(&_macFile)) {
		warning("MacMuxPlayer: %s (%s)", _macReader.getMacError().c_str(), filename);
		_macFile.close();
		return false;
	}
	if (_macReader.getMacSampleRate() && _vm->_mixer->isReady())
		_macAudioStream = Audio::makeQueuingAudioStream(_macReader.getMacSampleRate(), false);
	return true;
}

void MacMuxPlayer::closeMac() {
	if (_macStarted)
		_vm->_mixer->stopHandle(_macSound);
	delete _macAudioStream;
	_macAudioStream = nullptr;
	_macReader.closeMacStream();
	_macFile.close();
	_macStarted = false;
}

bool MacMuxPlayer::queueMacAudio() {
	const Common::Array<byte> &samples = _macReader.getMacAudio();
	if (!_macAudioStream || samples.empty())
		return true;
	// QueuingAudioStream releases queued buffers with free(), not delete[].
	byte *data = (byte *)malloc(samples.size());
	if (!data)
		return false;
	memcpy(data, &samples[0], samples.size());
	_macAudioStream->queueBuffer(data, samples.size(), DisposeAfterUse::YES, Audio::FLAG_UNSIGNED);
	return true;
}

void MacMuxPlayer::startMacPlayback() {
	// Engine play time excludes modal pauses when the mixer is unavailable.
	_macStartTime = _vm->getTotalPlayTime();
	_macStarted = true;
	if (_macAudioStream) {
		// closeMac() stops the mixer before deleting the owned stream.
		_vm->_mixer->playStream(Audio::Mixer::kSpeechSoundType, &_macSound,
			_macAudioStream, -1, Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
		if (!_vm->_mixer->isSoundHandleActive(_macSound)) {
			delete _macAudioStream;
			_macAudioStream = nullptr;
		}
	}
}

uint32 MacMuxPlayer::getMacElapsedTime() const {
	if (_macAudioStream && _vm->_mixer->isReady() && _vm->_mixer->isSoundHandleActive(_macSound))
		return _vm->_mixer->getSoundElapsedTime(_macSound);
	return _vm->getTotalPlayTime() - _macStartTime;
}

bool MacMuxPlayer::waitMacUntil(uint32 milliseconds) {
	for (;;) {
		if (_vm->handleMuxInput())
			return false;
		if (!_vm->isPaused() && getMacElapsedTime() >= milliseconds)
			return true;
		_vm->_system->delayMillis(5);
	}
}

bool MacMuxPlayer::waitMacForAudio() {
	// Interpolated mixer time can reach the final timestamp before audio drains.
	while (_macAudioStream && _vm->_mixer->isReady() &&
			_vm->_mixer->isSoundHandleActive(_macSound)) {
		if (_vm->handleMuxInput())
			return false;
		_vm->_system->delayMillis(5);
	}
	return true;
}

void MacMuxPlayer::presentMacFrame() {
	if (_macReader.hasMacPalette())
		_vm->_system->getPaletteManager()->setPalette(_macReader.getMacPalette(), 0, 256);
	_vm->_system->copyRectToScreen(_macReader.getMacFrame(), _macReader.getMacWidth(),
		0, 0, _macReader.getMacWidth(), _macReader.getMacHeight());
	_vm->_system->updateScreen();
}

bool MacMuxPlayer::playMac() {
	if (!_macFile.isOpen() || _macStarted)
		return false;

	uint32 frameBoundary = 0;
	bool aborted = false;
	while (!_macReader.isMacEndOfFile()) {
		if (!_macReader.readMacPacket()) {
			warning("MacMuxPlayer: %s", _macReader.getMacError().c_str());
			return false;
		}
		switch (_macReader.getMacPacketType()) {
		case MacMuxReader::kMacInitialAudio:
		case MacMuxReader::kMacAudio:
			if (!queueMacAudio())
				return false;
			break;
		case MacMuxReader::kMacEndOfFrame:
			if (!_macStarted)
				startMacPlayback();
			if (!waitMacUntil((uint64)frameBoundary * 1000 / _macReader.getMacFrameRate())) {
				aborted = true;
				break;
			}
			presentMacFrame();
			++frameBoundary;
			break;
		default:
			break;
		}
		if (aborted || (_macStarted && _vm->handleMuxInput())) {
			aborted = true;
			break;
		}
	}

	if (_macAudioStream)
		_macAudioStream->finish();
	if (!aborted && _macStarted) {
		// The Mac files have one additional audio-only frame boundary. Leave
		// the last image visible until its final sample interval has elapsed.
		const uint64 audioTime = _macReader.getMacSampleRate() ?
			(_macReader.getMacAudioSamples() * 1000 + _macReader.getMacSampleRate() - 1) /
			_macReader.getMacSampleRate() : 0;
		const uint64 videoTime = (uint64)frameBoundary * 1000 / _macReader.getMacFrameRate();
		aborted = !waitMacUntil((uint32)MAX<uint64>(audioTime, videoTime));
		if (!aborted)
			aborted = !waitMacForAudio();
	}
	return !aborted && _macReader.isMacEndOfFile();
}

} // End of namespace Prisoner
