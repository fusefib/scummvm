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

#include "stos/grandad2/maestro.h"
#include "stos/shared/bounds.h"

#include "audio/audiostream.h"
#include "common/endian.h"
#include "common/file.h"
#include "common/mutex.h"
#include "common/util.h"

namespace Stos {

namespace Grandad2 {

// Ambient sounds need the final sample position after playback ends.
class MaestroStream : public Audio::AudioStream {
public:
	MaestroStream(const byte *data, uint32 bytes, uint16 rate)
		: _data(data), _size(bytes), _rate(rate), _position(0) {}

	int readBuffer(int16 *buffer, int numSamples) override {
		if (numSamples <= 0)
			return 0;
		Common::StackLock lock(_mutex);
		if (_position == _size)
			return 0;

		// The final interrupt advances the pointer without another DAC write.
		const uint32 count = MIN<uint32>(numSamples, _size - 1 - _position);
		for (uint32 i = 0; i < count; ++i)
			buffer[i] = (int(_data[_position++]) - 128) * 256;
		if (_position == _size - 1)
			++_position;
		return count;
	}

	bool isStereo() const override { return false; }
	int getRate() const override { return _rate; }
	bool endOfData() const override { return _position == _size; }

	uint32 position() const {
		Common::StackLock lock(_mutex);
		return _position;
	}

private:
	const byte *_data;
	uint32 _size;
	uint16 _rate;
	mutable Common::Mutex _mutex;
	uint32 _position;
};

// The header indexes the Maestro Timer A table. Add the 19-count
// interrupt overhead before applying the divide-by-four prescaler.
static const byte kRateTable[] = {
	0, 0, 0, 0, 0, 91, 75, 63, 54, 47, 41, 36, 32, 28, 25, 22, 20,
	18, 16, 14, 13, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 0
};

MaestroSampleBank::MaestroSampleBank(Audio::Mixer *mixer) : _mixer(mixer) {}

MaestroSampleBank::~MaestroSampleBank() {
	stop();
}

void MaestroSampleBank::clear() {
	stop();
	_stream.reset();
	_data.clear();
	_samples.clear();
}

bool MaestroSampleBank::load(const Common::Path &path) {
	clear();
	Common::File f;
	if (!f.open(path) || f.size() < 26 || f.size() > 0x7fffffff)
		return false;
	_data.resize(f.size());
	if (f.read(_data.data(), _data.size()) != _data.size() || f.err() ||
	    memcmp(&_data[0], "Lionpoubnk", 10) != 0 ||
	    READ_BE_UINT16(&_data[12]) != 5 || memcmp(&_data[18], "MAESTRO!", 8) != 0) {
		clear();
		return false;
	}
	const uint32 payload = 18, table = payload + 8;
	for (uint i = 0; i < 64; ++i) {
		const uint32 entry = table + i * 8;
		if (!containsSpan(_data.size(), entry, 8))
			break;
		const uint32 offset = READ_BE_UINT32(&_data[entry]);
		if (!offset) {
			bool valid = !_samples.empty();
			for (uint n = 0; n < _samples.size(); ++n)
				if (_samples[n].offset < entry + 8)
					valid = false;
			if (valid)
				return true;
			break;
		}

		const uint32 size = READ_BE_UINT32(&_data[entry + 4]);
		if (size <= 20 || !containsSpan(_data.size() - payload, offset, size))
			break;
		const uint32 start = payload + offset;
		const byte rateCode = _data[start + 11];
		if (memcmp(&_data[start + 8], "JON", 3) || rateCode >= ARRAYSIZE(kRateTable))
			break;

		const uint divisor = 4 * (kRateTable[rateCode] + 19);
		SampleInfo sample;
		sample.offset = start;
		sample.size = size;
		sample.rate = (2457600 + divisor / 2) / divisor;
		_samples.push_back(sample);
	}
	clear();
	return false;
}

bool MaestroSampleBank::play(uint oneBasedId) {
	if (!_mixer || !oneBasedId || oneBasedId > _samples.size())
		return false;
	stop();
	const SampleInfo &sample = _samples[oneBasedId - 1];
	// Maestro plays from record+8 for a native count of record size minus 20.
	_stream.reset(new MaestroStream(&_data[sample.offset + 8], sample.size - 20, sample.rate));
	_mixer->playStream(Audio::Mixer::kSFXSoundType, &_handle, _stream.get(), -1,
	                   Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
	return true;
}

void MaestroSampleBank::stop() {
	if (_stream)
		_mixer->stopHandle(_handle);
}

int32 MaestroSampleBank::position() const {
	return _stream ? _stream->position() : 0;
}

} // namespace Grandad2

} // namespace Stos
