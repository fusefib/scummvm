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
#include "common/textconsole.h"

#include "prisoner/prisoner.h"
#include "prisoner/resource.h"

namespace Prisoner {

namespace {

// Macintosh metadata is big-endian; strings, sprite packets and WAV/SMF are not swapped.
class MacResourceReader {
public:
	MacResourceReader(Common::MemoryReadStream &stream, const char *kind) :
			_stream(stream), _kind(kind), _end((uint32)stream.size()) {
	}

	uint32 macSize() const { return (uint32)_stream.size(); }
	uint32 macPos() const { return (uint32)_stream.pos(); }

	void setMacRange(uint32 begin, uint32 end) {
		if (begin > end || end > macSize() || !_stream.seek(begin))
			error("Mac %s resource has an invalid section", _kind);
		_end = end;
	}

	void requireMacBytes(uint32 count) const {
		if (macPos() > _end || count > _end - macPos())
			error("Truncated Mac %s resource at %u", _kind, macPos());
	}

	byte readMacByte() {
		requireMacBytes(1);
		return _stream.readByte();
	}

	uint16 readMacUint16() {
		requireMacBytes(2);
		return _stream.readUint16BE();
	}

	uint32 readMacUint32() {
		requireMacBytes(4);
		return _stream.readUint32BE();
	}

	void readMacBytes(void *data, uint32 size) {
		requireMacBytes(size);
		if (_stream.read(data, size) != size)
			error("Could not read Mac %s resource", _kind);
	}

	void skipMacBytes(uint32 count) {
		requireMacBytes(count);
		if (!_stream.skip(count))
			error("Could not seek in Mac %s resource", _kind);
	}

	Common::String readMacString() {
		Common::String value;
		for (byte c = readMacByte(); c; c = readMacByte())
			value += (char)c;
		return value;
	}

	void finishMacRange() const {
		if (macPos() != _end)
			error("Unexpected trailing bytes in Mac %s resource section", _kind);
	}

private:
	Common::MemoryReadStream &_stream;
	const char *_kind;
	uint32 _end;
};

static AnimationResource::OffsetArray readMacAnimationOffsets(MacResourceReader &reader,
		uint32 start, uint32 end, bool celOffsets = false) {
	reader.setMacRange(start, end);
	const uint32 first = reader.readMacUint32();
	const uint32 bias = celOffsets ? 2 : 0;
	if (first < 4 + bias || first % 4 != bias || first - bias > end - start)
		error("Invalid Mac animation offset table");

	const uint32 count = first / 4;
	reader.requireMacBytes((count - 1) * 4);
	AnimationResource::OffsetArray offsets;
	offsets.reserve(count);
	for (uint32 i = 0; i < count; ++i) {
		const uint32 offset = i ? reader.readMacUint32() : first;
		if (offset < first || offset - bias >= end - start ||
				(i && offset < offsets.back()))
			error("Invalid Mac animation section offset");
		offsets.push_back(offset);
	}
	return offsets;
}

static uint32 findMacAnimationSectionEnd(const AnimationResource::OffsetArray &sections,
		uint32 start, uint32 resourceSize) {
	uint32 end = resourceSize;
	for (uint i = 0; i < sections.size(); ++i)
		if (sections[i] > start && sections[i] < end)
			end = sections[i];
	return end;
}

static AnimationElement *readMacAnimationElement(MacResourceReader &reader) {
	AnimationElement *element = new AnimationElement();
	element->width = 0;
	element->height = 0;
	element->flags = reader.readMacByte();
	const uint count = reader.readMacByte();
	for (uint i = 0; i < count; ++i) {
		AnimationCommand *command = new AnimationCommand();
		command->cmd = reader.readMacByte();
		const uint pointCount = reader.readMacByte();
		const byte firstArg = reader.readMacByte();
		const byte secondArg = reader.readMacByte();
		// The renderer expects the low byte of these BE16 operands first.
		if (command->cmd == kActElement || command->cmd == kActCelSprite) {
			command->arg1 = secondArg;
			command->arg2 = firstArg;
		} else {
			command->arg1 = firstArg;
			command->arg2 = secondArg;
		}
		reader.requireMacBytes(pointCount * 4);
		for (uint j = 0; j < pointCount; ++j) {
			Point point;
			point.x = (int16)reader.readMacUint16();
			point.y = (int16)reader.readMacUint16();
			command->points.push_back(point);
		}
		element->commands.push_back(command);
	}
	reader.finishMacRange();
	return element;
}

static void validateMacAnimationCel(const AnimationCel &cel) {
	uint32 pos = 0;
	for (uint y = 0; y < cel.height; ++y) {
		if (pos == cel.dataSize)
			error("Truncated Mac animation sprite row");
		const uint chunks = cel.data[pos++];
		uint32 x = 0;
		for (uint i = 0; i < chunks; ++i) {
			if (cel.dataSize - pos < 3)
				error("Truncated Mac animation sprite packet");
			const uint32 skip = cel.data[pos++];
			const uint32 count = cel.data[pos] * 4 + cel.data[pos + 1];
			pos += 2;
			if (skip > cel.width - x || count > cel.width - x - skip || count > cel.dataSize - pos)
				error("Invalid Mac animation sprite packet");
			x += skip + count;
			pos += count;
		}
		if (pos == cel.dataSize || cel.data[pos++] != cel.width - x)
			error("Invalid Mac animation sprite row width");
	}
	if (pos != cel.dataSize)
		error("Unexpected trailing Mac animation sprite data");
}

static void validateMacWaveHeader(MacResourceReader &reader, Common::MemoryReadStream &stream,
		uint32 start, uint32 size) {
	if (start > reader.macSize() || size > reader.macSize() - start || size < 12)
		error("Invalid Mac WAV resource extent");
	reader.setMacRange(start, start + size);
	if (reader.readMacUint32() != MKTAG('R', 'I', 'F', 'F'))
		error("Mac sound resource is not a RIFF file");
	// RIFF fields retain their standard little-endian order.
	const uint32 riffSize = stream.readUint32LE();
	if (riffSize != size - 8 || reader.readMacUint32() != MKTAG('W', 'A', 'V', 'E'))
		error("Invalid Mac WAV resource header");
	reader.setMacRange(start, start + size);
}

} // End of anonymous namespace

void PictureResource::loadMac(Common::MemoryReadStream &stream) {
	MacResourceReader reader(stream, "picture");
	const uint16 width = reader.readMacUint16();
	const uint16 height = reader.readMacUint16();
	const uint32 pixelCount = (uint32)width * height;
	if (!width || !height || width > 0x7fff || height > 0x7fff ||
			pixelCount != reader.macSize() - reader.macPos())
		error("Invalid Mac picture dimensions");
	if (_picture) {
		_picture->free();
		delete _picture;
	}
	_picture = new Graphics::Surface();
	_picture->create(width, height, Graphics::PixelFormat::createFormatCLUT8());
	reader.readMacBytes(_picture->getPixels(), pixelCount);
}

void PaletteResource::loadMac(Common::MemoryReadStream &stream) {
	MacResourceReader reader(stream, "palette");
	reader.readMacBytes(_palette, sizeof(_palette));
	reader.finishMacRange();
}

void FontResource::loadMac(Common::MemoryReadStream &stream) {
	MacResourceReader reader(stream, "font");
	_flags = reader.readMacByte();
	reader.readMacByte();
	_firstChar = reader.readMacByte();
	_lastChar = reader.readMacByte();
	_height = reader.readMacByte();
	_unk2 = reader.readMacByte();
	_unk1 = _height + _unk2;
	reader.readMacUint16();
	if (_lastChar < _firstChar)
		error("Invalid Mac font character range");
	const uint count = (uint)_lastChar - _firstChar + 1;
	reader.requireMacBytes(count * 10);
	_baseOffset = 8 + count * 10;
	_chars.clear();
	_chars.reserve(count);
	for (uint i = 0; i < count; ++i) {
		FontChar character;
		character.offset = reader.readMacUint32();
		character.width = reader.readMacByte();
		character.height = reader.readMacByte();
		character.xoffs = reader.readMacByte();
		character.yoffs = reader.readMacByte();
		character.interletter = reader.readMacByte();
		reader.readMacByte();
		const uint32 size = (uint32)character.width * character.height;
		if (character.offset && (character.offset < _baseOffset ||
				character.offset > reader.macSize() || size > reader.macSize() - character.offset))
			error("Invalid Mac font glyph offset");
		_chars.push_back(character);
	}
	const uint32 dataSize = reader.macSize() - _baseOffset;
	delete[] _charData;
	_charData = new byte[dataSize];
	reader.readMacBytes(_charData, dataSize);
}

void ScriptResource::loadMac(Common::MemoryReadStream &stream) {
	MacResourceReader reader(stream, "script");
	const uint count = reader.readMacUint16();
	const uint32 programStart = count * 2;
	if (!count || count > kMaxScripts || programStart > reader.macSize() - 2)
		error("Invalid Mac script entry table");
	Common::Array<uint32> offsets;
	offsets.push_back(programStart);
	for (uint i = 1; i < count; ++i) {
		const uint32 offset = reader.readMacUint16() * 2;
		if (offset < programStart || offset > reader.macSize() - 2)
			error("Invalid Mac script entry offset");
		offsets.push_back(offset);
	}
	const uint32 programSize = reader.macSize() - programStart;
	delete[] _program;
	_program = new byte[programSize];
	reader.readMacBytes(_program, programSize);
	_scripts.clear();
	for (uint i = 0; i < offsets.size(); ++i)
		_scripts.push_back(_program + offsets[i] - programStart);
}

void TextResource::loadMac(Common::MemoryReadStream &stream) {
	MacResourceReader reader(stream, "text");
	reader.requireMacBytes(11);
	reader.skipMacBytes(7);
	const uint32 firstOffsetPlusOne = reader.readMacUint32();
	if (firstOffsetPlusOne < 21 || firstOffsetPlusOne > reader.macSize())
		error("Invalid Mac text directory");
	const uint32 firstOffset = firstOffsetPlusOne - 1;
	const uint32 directorySize = firstOffset - 9;
	if (directorySize % 11)
		error("Invalid Mac text directory size");
	const uint32 count = directorySize / 11;
	for (uint i = 0; i < _items.size(); ++i)
		for (uint j = 0; j < _items[i].chunks.size(); ++j)
			delete _items[i].chunks[j];
	_items.clear();
	Common::Array<uint32> offsets;
	reader.setMacRange(0, firstOffset);
	for (uint i = 0; i < count; ++i) {
		char identifier[8];
		reader.readMacBytes(identifier, 7);
		identifier[7] = 0;
		TextItem item;
		item.identifier = identifier;
		_items.push_back(item);
		const uint32 offsetPlusOne = reader.readMacUint32();
		if (!offsetPlusOne || offsetPlusOne - 1 < firstOffset ||
				offsetPlusOne - 1 >= reader.macSize() ||
				(i && offsetPlusOne - 1 < offsets.back()))
			error("Invalid Mac text item offset");
		offsets.push_back(offsetPlusOne - 1);
	}
	char soundPak[10];
	reader.readMacBytes(soundPak, 9);
	soundPak[9] = 0;
	_soundPakName = soundPak;
	reader.finishMacRange();
	for (uint i = 0; i < count; ++i) {
		reader.setMacRange(offsets[i], i + 1 < count ? offsets[i + 1] : reader.macSize());
		TextItem &item = _items[i];
		item.hasSpeech = reader.readMacByte() != 0;
		item.pakSlot = (int16)reader.readMacUint16();
		const uint32 chunkTableSize = reader.readMacUint16();
		if (!chunkTableSize || chunkTableSize % 2)
			error("Invalid Mac text chunk table");
		const uint countChunks = chunkTableSize / 2;
		reader.skipMacBytes(chunkTableSize - 2);
		for (uint j = 0; j < countChunks; ++j) {
			Common::StringArray *lines = new Common::StringArray();
			const uint countLines = reader.readMacByte();
			for (uint k = 0; k < countLines; ++k)
				lines->push_back(reader.readMacString());
			item.chunks.push_back(lines);
		}
	}
}

void AnimationResource::loadMac(Common::MemoryReadStream &stream) {
	MacResourceReader reader(stream, "animation");
	const uint32 headerSize = reader.readMacUint32();
	if (headerSize != 24)
		error("Unsupported Mac animation section table");
	OffsetArray sections;
	sections.push_back(headerSize);
	for (uint i = 1; i < 6; ++i) {
		const uint32 offset = reader.readMacUint32();
		if (offset && (offset < headerSize || offset > reader.macSize()))
			error("Invalid Mac animation section");
		sections.push_back(offset);
	}
	if (sections[0] >= sections[1] || sections[5] != reader.macSize())
		error("Invalid Mac animation section ordering");

	for (uint i = 0; i < _elements.size(); ++i)
		delete _elements[i];
	for (uint i = 0; i < _cels.size(); ++i)
		delete _cels[i];
	for (uint i = 0; i < _anims.size(); ++i)
		delete _anims[i];
	_elements.clear();
	_cels.clear();
	_anims.clear();

	OffsetArray offsets = readMacAnimationOffsets(reader, sections[0], sections[1]);
	for (uint i = 0; i < offsets.size(); ++i) {
		const uint32 start = sections[0] + offsets[i];
		const uint32 end = i + 1 < offsets.size() ? sections[0] + offsets[i + 1] : sections[1];
		reader.setMacRange(start, end);
		_elements.push_back(readMacAnimationElement(reader));
	}

	const uint32 celEnd = findMacAnimationSectionEnd(sections, sections[1], reader.macSize());
	offsets = readMacAnimationOffsets(reader, sections[1], celEnd, true);
	for (uint i = 0; i < offsets.size(); ++i) {
		const uint32 start = sections[1] + offsets[i] - 2;
		const uint32 end = i + 1 < offsets.size() ? sections[1] + offsets[i + 1] - 2 : celEnd;
		reader.setMacRange(start, end);
		reader.requireMacBytes(6);
		AnimationCel *cel = new AnimationCel();
		cel->flags = reader.readMacUint16();
		cel->width = reader.readMacUint16();
		cel->height = reader.readMacUint16();
		if (!cel->width || !cel->height)
			error("Invalid Mac animation cel dimensions");
		cel->scale = 100;
		cel->dataSize = end - reader.macPos();
		cel->data = new byte[cel->dataSize];
		reader.readMacBytes(cel->data, cel->dataSize);
		validateMacAnimationCel(*cel);
		_cels.push_back(cel);
	}

	if (sections[2]) {
		const uint32 frameEnd = findMacAnimationSectionEnd(sections, sections[2], reader.macSize());
		offsets = readMacAnimationOffsets(reader, sections[2], frameEnd);
		for (uint i = 0; i < offsets.size(); ++i) {
			const uint32 start = sections[2] + offsets[i];
			const uint32 end = i + 1 < offsets.size() ? sections[2] + offsets[i + 1] : frameEnd;
			reader.setMacRange(start, end);
			AnimationFrameList *list = new AnimationFrameList();
			list->priority = reader.readMacByte();
			const uint count = reader.readMacByte();
			reader.requireMacBytes(count * 8);
			for (uint j = 0; j < count; ++j) {
				AnimationFrame *frame = new AnimationFrame();
				frame->elementIndex = reader.readMacUint16();
				frame->ticks = reader.readMacUint16();
				frame->xOffs = (int16)reader.readMacUint16();
				frame->yOffs = (int16)reader.readMacUint16();
				list->frames.push_back(frame);
			}
			reader.finishMacRange();
			_anims.push_back(list);
		}
	}
}

void SoundResource::loadMac(Common::MemoryReadStream &stream) {
	MacResourceReader reader(stream, "sound");
	validateMacWaveHeader(reader, stream, 0, reader.macSize());
	loadWaveData(stream, reader.macSize());
}

void LipSyncSoundResource::loadMac(Common::MemoryReadStream &stream) {
	MacResourceReader reader(stream, "lip-sync sound");
	if (reader.readMacString() != "EDITLS_MAC:30/07/95_1.0")
		error("Unsupported Mac lip-sync sound version");
	const uint32 waveSizeField = reader.readMacUint32();
	const uint32 waveStart = reader.macPos();
	if (waveSizeField < 4 || waveSizeField - 4 > reader.macSize() - waveStart)
		error("Invalid Mac lip-sync WAV extent");
	// The stored size includes the four-byte size field before the WAV.
	const uint32 waveSize = waveSizeField - 4;
	validateMacWaveHeader(reader, stream, waveStart, waveSize);
	loadWaveData(stream, waveSize);
	reader.setMacRange(waveStart + waveSize, reader.macSize());
	_ticksScale = reader.readMacUint32();
	const uint32 channelTableSize = reader.readMacUint32();
	if (channelTableSize % 4)
		error("Invalid Mac lip-sync channel count");
	const uint countChannels = channelTableSize / 4;
	if (countChannels > (reader.macSize() - reader.macPos()) / 9)
		error("Truncated Mac lip-sync channel table");
	_channels.clear();
	for (uint i = 0; i < countChannels; ++i) {
		const uint32 itemBytes = reader.readMacUint32();
		if (itemBytes % 2)
			error("Invalid Mac lip-sync item count");
		LipSyncChannel channel;
		channel.flag = reader.readMacByte() != 0;
		channel.parentChannel = (int16)reader.readMacUint16();
		channel.parentFrameMultiplier = (int16)reader.readMacUint16();
		reader.requireMacBytes(itemBytes);
		for (uint j = 0; j < itemBytes / 2; ++j) {
			LipSyncItem item;
			item.index = reader.readMacByte();
			item.duration = reader.readMacByte();
			channel.items.push_back(item);
		}
		_channels.push_back(channel);
	}
	reader.finishMacRange();
}

void MidiResource::loadMac(Common::MemoryReadStream &stream) {
	MacResourceReader reader(stream, "MIDI");
	if (reader.readMacUint32() != MKTAG('M', 'T', 'h', 'd'))
		error("Mac music resource is not a standard MIDI file");
	const uint32 headerSize = reader.readMacUint32();
	if (headerSize < 6)
		error("Invalid Mac MIDI header");
	reader.requireMacBytes(headerSize);
	const uint16 format = reader.readMacUint16();
	const uint16 tracks = reader.readMacUint16();
	const uint16 division = reader.readMacUint16();
	if (format > 2 || !tracks || !division || (format == 0 && tracks != 1))
		error("Unsupported Mac MIDI header");
	reader.skipMacBytes(headerSize - 6);
	for (uint i = 0; i < tracks; ++i) {
		if (reader.readMacUint32() != MKTAG('M', 'T', 'r', 'k'))
			error("Invalid Mac MIDI track header");
		const uint32 trackSize = reader.readMacUint32();
		reader.skipMacBytes(trackSize);
	}
	reader.finishMacRange();
	reader.setMacRange(0, reader.macSize());
	free(_midiData);
	_midiSize = reader.macSize();
	_midiData = (byte *)malloc(_midiSize);
	if (!_midiData)
		error("Could not allocate Mac MIDI resource");
	reader.readMacBytes(_midiData, _midiSize);
}

} // End of namespace Prisoner
