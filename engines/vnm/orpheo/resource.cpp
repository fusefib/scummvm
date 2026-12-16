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

#include "vnm/orpheo/resource.h"
#include "common/archive.h"
#include "common/array.h"
#include "common/bitstream.h"
#include "common/macresman.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/substream.h"
#include "common/util.h"

namespace VNM {

namespace Orpheo {

bool openMacApplication(Common::MacResManager &application) {
	if (application.open(Common::Path("Are You Afraid/Are You Afraid")) && application.hasResFork())
		return true;
	return application.open("Are You Afraid") && application.hasResFork();
}

// External movies are shared. The DOS sound bank also loads instrument
// samples named in the SampleCell files. Only shipped assets are required.
const char *findMissingFile(bool mac) {
	static const char *const movies[] = {
		"ANIMS/AA020006.UMV", "ANIMS/AA022006.UMV", "ANIMS/A_110A02.UMV", "ANIMS/BBE7A006.UMV", "ANIMS/CCC1A001.UMV",
		"ANIMS/CCC1A201.UMV", "ANIMS/CCC1A270.UMV", "ANIMS/CCC1A352.UMV", "ANIMS/C_B4A001.UMV", "ANIMS/C_B4B001.UMV",
		"ANIMS/C_B4C001.UMV", "ANIMS/D_G4CA02.UMV", "ANIMS/D_G4MA02.UMV", "ANIMS/D_U1A001.UMV", "ANIMS/D_U1B001.UMV",
		"ANIMS/FFB3A006.UMV", "ANIMS/FFB3A007.UMV", "ANIMS/FFKA0006.UMV", "ANIMS/FFKB0006.UMV", "ANIMS/FFKC0006.UMV",
		"ANIMS/FFKD0006.UMV", "ANIMS/FFKE0006.UMV", "ANIMS/FFKF0006.UMV", "ANIMS/FFKF0007.UMV", "ANIMS/FFKG0006.UMV",
		"ANIMS/FFKH0006.UMV", "ANIMS/G_E6A001.UMV", "ANIMS/G_Z8A001.UMV", "ANIMS/I_R1A001.UMV", "ANIMS/JS_LBN0.UMV",
		"ANIMS/JS_LBN1.UMV", "ANIMS/J_A2A006.UMV", "ANIMS/J_A2B000.UMV", "ANIMS/J_A2C000.UMV", "ANIMS/J_A2D000.UMV",
		"ANIMS/KA4A0000.UMV", "ANIMS/KA4A0001.UMV", "ANIMS/KA4B0000.UMV", "ANIMS/KA4B0001.UMV", "ANIMS/KA4C0000.UMV",
		"ANIMS/KA4C0001.UMV", "ANIMS/K_A6A002.UMV", "ANIMS/L_A4A001.UMV", "ANIMS/L_A4A002.UMV", "ANIMS/L_A4B001.UMV",
		"ANIMS/L_A4B002.UMV", "ANIMS/L_A4C001.UMV", "ANIMS/L_A4C002.UMV", "ANIMS/MARYEND.UMV", "ANIMS/S_C30000.UMV",
		"ANIMS/S_C32000.UMV", "ANIMS/S_C34000.UMV", "ANIMS/U_F1A101.UMV", "ANIMS/U_W7A03.UMV", "ANIMS/Z_D2A006.UMV",
		"ANIMS/Z_D2A007.UMV", "ANIMS/Z_D2B006.UMV", "ANIMS/Z_D2B007.UMV", "ANIMS/Z_D2C006.UMV", "ANIMS/Z_D2C007.UMV",
		"MOVIES/V_END1.UMV", "MOVIES/V_END10.UMV", "MOVIES/V_END11.UMV", "MOVIES/V_END12.UMV", "MOVIES/V_END13.UMV",
		"MOVIES/V_END14.UMV", "MOVIES/V_END15.UMV", "MOVIES/V_END16.UMV", "MOVIES/V_END17.UMV", "MOVIES/V_END2.UMV",
		"MOVIES/V_END3.UMV", "MOVIES/V_END4.UMV", "MOVIES/V_END5.UMV", "MOVIES/V_END6.UMV", "MOVIES/V_END7.UMV",
		"MOVIES/V_END8.UMV", "MOVIES/V_END9.UMV", "MOVIES/V_GOLDEN.UMV", "MOVIES/V_INTRO.UMV", "MOVIES/V_SAVE.UMV",
		nullptr
	};
	static const char *const dosSound[] = {
		"MUSIC.BIN", "AIFF/CARHORN.AIF", "AIFF/CARPASS2.AIF", "AIFF/CATLOOP.AIF", "AIFF/CATORC.AIF",
		"AIFF/CATPERC.AIF", "AIFF/CATSTR.AIF", "AIFF/CATTIMP.AIF", "AIFF/CAVEDRP2.AIF", "AIFF/CHASETIM.AIF",
		"AIFF/CREAK2.AIF", "AIFF/CREAK3.AIF", "AIFF/CREAK4.AIF", "AIFF/ELCMNST.AIF", "AIFF/ELECHUM.AIF",
		"AIFF/ELEHUM2.AIF", "AIFF/FIRE.AIF", "AIFF/GM38.AIF", "AIFF/GM43.AIF", "AIFF/GM45.AIF", "AIFF/GM47.AIF",
		"AIFF/GM80.AIF", "AIFF/GM81.AIF", "AIFF/GURGLE.AIF", "AIFF/HIGHSTR.AIF", "AIFF/HORRORC1.AIF",
		"AIFF/HPIZZI.AIF", "AIFF/HSTRING.AIF", "AIFF/JD990.AIF", "AIFF/LOWPAD.AIF", "AIFF/LOWRUMB.AIF",
		"AIFF/MAG1.AIF", "AIFF/MAG2.AIF", "AIFF/MAG3.AIF", "AIFF/MARYCEL2.AIF", "AIFF/MARYCELO.AIF",
		"AIFF/MARYCHOR.AIF", "AIFF/MARYORC1.AIF", "AIFF/MARYPNO.AIF", "AIFF/MARYSTR1.AIF", "AIFF/MARYSTR2.AIF",
		"AIFF/METAL.AIF", "AIFF/MURMUR3.AIF", "AIFF/NIGHT1.AIF", "AIFF/NIGHT2.AIF", "AIFF/ORCWARM1.AIF",
		"AIFF/PAD1.AIF", "AIFF/PAD2.AIF", "AIFF/PIPEHIT1.AIF", "AIFF/PIPEHIT2.AIF", "AIFF/RUMBLE.AIF",
		"AIFF/SKELWLK3.AIF", "AIFF/SPARK1.AIF", "AIFF/SPARKS2.AIF", "AIFF/SPOT.AIF", "AIFF/STARTUP.AIF",
		"AIFF/STATBASS.AIF", "AIFF/STATSNR.AIF", "AIFF/STATTIMP.AIF", "AIFF/S_LIMBO.AIF", "AIFF/TOM.SCI",
		"AIFF/TRI.SCI", "AIFF/WALLSND1.AIF", "AIFF/WALLSND5.AIF", "AIFF/WINDC.AIF", "AIFF/WINDH.AIF",
		"MIDI/ALDO.MID", "MIDI/ALLEYEXP.MID", "MIDI/BOIL1.MID", "MIDI/BOIL2.MID", "MIDI/BREATH.MID",
		"MIDI/CARS1.MID", "MIDI/CATCHASE.MID", "MIDI/CATWALK.MID", "MIDI/EXPLORE1.MID", "MIDI/EXPLORE2.MID",
		"MIDI/FELICIA1.MID", "MIDI/FELICIA2.MID", "MIDI/GRAVE.MID", "MIDI/LIGHTBTH.MID", "MIDI/LIZROOM.MID",
		"MIDI/LOBBY.MID", "MIDI/LOBBYEND.MID", "MIDI/MAGICSHP.MID", "MIDI/MARYBRID.MID", "MIDI/MARYCHSE.MID",
		"MIDI/MARYPENT.MID", "MIDI/MUMMY2.MID", "MIDI/MUMMYEND.MID", "MIDI/ORPHAPT.MID", "MIDI/ORPHEO.MID",
		"MIDI/ORPHFADE.MID", "MIDI/PAUSE.MID", "MIDI/PAUSE1.MID", "MIDI/PIPES1.MID", "MIDI/PUZZLE40.MID",
		"MIDI/ROOFTOP.MID", "MIDI/SKELETON.MID", "MIDI/STATUE.MID", "MIDI/TOMB.MID", "MIDI/UHREV3.MID",
		"MIDI/WALKIN.MID", "MIDI/WAX.MID", "MIDI/WIND.MID",
		nullptr
	};
	static const char *const macSound[] = {
		"music/music.bin", "music/aiff/ALDO.AIF", "music/aiff/CATWALK.AIF", "music/aiff/CREDITS.AIF",
		"music/aiff/ELECMNST.AIF", "music/aiff/EXPLOR.AIF", "music/aiff/FIRE.AIF", "music/aiff/LIMBO.AIF",
		"music/aiff/LIZROOM.AIF", "music/aiff/LOWRUMB.AIF", "music/aiff/MAGICSHP.AIF", "music/aiff/MARROOM.AIF",
		"music/aiff/MARYCHSE.AIF", "music/aiff/MARYPENT.AIF", "music/aiff/MICE.AIF", "music/aiff/MUMMY.AIF",
		"music/aiff/MUMTAG.AIF", "music/aiff/MURMUR.AIF", "music/aiff/ORCWARM.AIF", "music/aiff/ORPHAPT.AIF",
		"music/aiff/PUZZLE40.AIF", "music/aiff/ROOFTOP.AIF", "music/aiff/RUMBLE.AIF", "music/aiff/SKELCHASE.AIF",
		"music/aiff/STARTUP.AIF", "music/aiff/STATUE.AIF", "music/aiff/TOMB.AIF", "music/aiff/WIND.AIF",
		nullptr
	};
	const char *const *groups[] = {mac ? macSound : dosSound, movies};
	for (uint i = 0; i < ARRAYSIZE(groups); ++i) {
		for (const char *const *name = groups[i]; *name; ++name) {
			Common::ScopedPtr<Common::SeekableReadStream> file(mac ? Common::MacResManager::openFileOrDataFork(*name)
					: SearchMan.createReadStreamForMember(*name));
			if (!file || file->size() == 0)
				return *name;
		}
	}
	return nullptr;
}

struct Phrase {
	uint32 start, length;
};

static bool unpackLZW(Common::SeekableReadStream &packed, uint maxBits, byte *output, uint32 size) {
	Common::BitStream32LEMSB bits(packed);
	Common::Array<Phrase> dictionary;
	dictionary.resize(1U << maxBits);
	uint width = 9;
	uint next = 259;
	uint32 pos = 0;
	uint32 previous = 0;
	bool havePrevious = false;
	while (bits.size() - bits.pos() >= width) {
		const uint code = bits.getBits(width);
		switch (code) {
		case 256:
			return pos == size;
		case 257:
			if (width == maxBits)
				return false;
			++width;
			continue;
		case 258:
			width = 9;
			next = 259;
			havePrevious = false;
			continue;
		default:
			break;
		}

		const uint32 start = pos;
		if (code < 256) {
			if (pos == size)
				return false;
			if (output)
				output[pos] = code;
			++pos;
		} else {
			if (code > next || (code == next && !havePrevious))
				return false;
			// The first use of the next code spells the previous phrase
			// followed by its own first byte.
			const bool extend = code == next;
			const uint32 from = extend ? previous : dictionary[code].start;
			const uint32 length = extend ? pos - previous : dictionary[code].length;
			if (size - pos < length || size - pos - length < uint(extend))
				return false;
			if (output) {
				memcpy(output + pos, output + from, length);
				if (extend)
					output[pos + length] = output[from];
			}
			pos += length + uint(extend);
		}
		// The new phrase is contiguous in the output: the preceding phrase
		// and the first byte just written.
		if (havePrevious && next < dictionary.size()) {
			dictionary[next].start = previous;
			dictionary[next].length = start - previous + 1;
			++next;
		}
		previous = start;
		havePrevious = true;
	}
	return false;
}

static uint readBlockHeader(Common::SeekableReadStream &input, uint32 size) {
	if (input.size() - input.pos() < 12)
		return 0;
	const uint maxBits = input.readByte();
	input.skip(3);
	return maxBits >= 9 && maxBits <= 15 && input.readUint32BE() == size ? maxBits : 0;
}

Common::SeekableReadStream *unpackResource(Common::SeekableReadStream *stored) {
	Common::ScopedPtr<Common::SeekableReadStream> owner(stored);
	if (stored->size() < 8)
		return nullptr;
	const uint32 kind = stored->readUint32BE();
	const uint32 size = stored->readUint32BE();
	if (kind == 0) {
		if (size > UINT32_MAX - 8 || size > stored->size() - 8)
			return nullptr;
		return new Common::SeekableSubReadStream(owner.release(), 8, 8 + size, DisposeAfterUse::YES);
	}
	const uint maxBits = kind == 1 ? readBlockHeader(*stored, size) : 0;
	if (!maxBits)
		return nullptr;
	// The bit reader counts bits in uint32 and reads whole 32-bit words.
	const uint32 maxPackedBytes = (UINT32_MAX / 32) * 4;
	const uint32 start = stored->pos();
	const uint32 packedBytes = MIN<int64>(stored->size() - start, maxPackedBytes);
	Common::SeekableSubReadStream packed(stored, start, start + packedBytes);
	// The largest retail LZW member expands to 307212 bytes. Count larger
	// outputs through the end code before reserving their declared size.
	if (size > 512 * 1024 && (!unpackLZW(packed, maxBits, nullptr, size) || !packed.seek(0)))
		return nullptr;
	byte *output = (byte *)malloc(size);
	if (!output || !unpackLZW(packed, maxBits, output, size)) {
		free(output);
		return nullptr;
	}
	return new Common::MemoryReadStream(output, size, DisposeAfterUse::YES);
}

} // End of namespace Orpheo

} // End of namespace VNM
