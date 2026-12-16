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

#include "earthrise/winter_score.h"

#include "common/util.h"

namespace Earthrise {

namespace {

struct WinterProgramEntry {
	byte voice;
	uint16 sourceOffset;
	byte repetitions;
	byte notationBytes;
};

// SOL:WINTER 0720..15ba. These are data references, not notation data.
static const WinterProgramEntry kWinterProgram[] = {
	{1, 0x01c2, 1, 2},
	{1, 0x01c5, 4, 18},
	{2, 0x01d8, 2, 4},
	{3, 0x01dd, 1, 8},
	{1, 0x01e6, 1, 2},
	{1, 0x01e9, 4, 18},
	{2, 0x01fc, 2, 5},
	{3, 0x0202, 1, 9},
	{1, 0x020c, 1, 2},
	{1, 0x020f, 4, 18},
	{2, 0x0222, 2, 4},
	{3, 0x0227, 1, 8},
	{1, 0x0230, 1, 2},
	{1, 0x0233, 4, 18},
	{2, 0x0246, 2, 5},
	{3, 0x024c, 1, 8},
	{1, 0x0255, 1, 2},
	{1, 0x0233, 4, 18},
	{2, 0x0246, 2, 5},
	{3, 0x024c, 1, 8},
	{1, 0x0258, 1, 8},
	{2, 0x0261, 1, 5},
	{3, 0x0267, 1, 3},
	{1, 0x026b, 14, 11},
	{2, 0x0277, 14, 11},
	{3, 0x0283, 14, 3},
	{1, 0x0233, 3, 18},
	{2, 0x0287, 1, 15},
	{3, 0x0297, 3, 7},
	{1, 0x029f, 1, 28},
	{2, 0x02bc, 1, 8},
	{3, 0x02c5, 1, 19},
	{1, 0x02d9, 1, 2},
	{1, 0x02dc, 14, 10},
	{2, 0x02e7, 14, 10},
	{3, 0x0283, 14, 3},
	{1, 0x020f, 3, 18},
	{2, 0x02f2, 1, 16},
	{3, 0x0297, 3, 7},
	{1, 0x0303, 1, 29},
	{2, 0x0321, 1, 9},
	{3, 0x032b, 1, 20},
	{1, 0x02d9, 1, 2},
	{1, 0x0340, 14, 11},
	{2, 0x034c, 14, 11},
	{3, 0x0283, 14, 3},
	{1, 0x01e9, 3, 18},
	{2, 0x0358, 1, 15},
	{3, 0x0297, 3, 7},
	{1, 0x0368, 1, 28},
	{2, 0x0385, 1, 8},
	{3, 0x038e, 1, 19},
	{1, 0x02d9, 1, 2},
	{1, 0x03a2, 14, 10},
	{2, 0x03ad, 14, 10},
	{3, 0x0283, 14, 3},
	{1, 0x01c5, 3, 18},
	{2, 0x03b8, 1, 14},
	{3, 0x0297, 3, 7},
	{1, 0x03c7, 1, 19},
	{2, 0x03db, 1, 4},
	{3, 0x03e0, 1, 10},
	{1, 0x03eb, 1, 2},
	{1, 0x03ee, 1, 43},
	{2, 0x041a, 1, 3},
	{3, 0x041a, 1, 3},
	{1, 0x041e, 1, 42},
	{2, 0x041a, 1, 3},
	{3, 0x041a, 1, 3},
	{1, 0x0449, 1, 42},
	{2, 0x041a, 1, 3},
	{3, 0x041a, 1, 3},
	{1, 0x0474, 1, 42},
	{2, 0x041a, 1, 3},
	{3, 0x041a, 1, 3},
	{1, 0x049f, 1, 5},
	{2, 0x04a5, 1, 3},
	{3, 0x04a5, 1, 3},
	{1, 0x04a9, 1, 38},
	{2, 0x04d0, 1, 11},
	{3, 0x04d0, 1, 11},
	{1, 0x04dc, 1, 23},
	{2, 0x04a5, 1, 3},
	{3, 0x04a5, 1, 3},
	{1, 0x04f4, 1, 23},
	{2, 0x04a5, 1, 3},
	{3, 0x04a5, 1, 3},
	{1, 0x050c, 1, 23},
	{2, 0x04a5, 1, 3},
	{3, 0x04a5, 1, 3},
	{1, 0x0524, 2, 45},
	{2, 0x0552, 1, 7},
	{3, 0x0552, 1, 7},
	{1, 0x055a, 1, 4},
	{2, 0x04a5, 1, 3},
	{3, 0x04a5, 1, 3},
	{1, 0x055f, 1, 37},
	{2, 0x04d0, 1, 11},
	{3, 0x04d0, 1, 11},
	{1, 0x0585, 1, 22},
	{2, 0x04a5, 1, 3},
	{3, 0x04a5, 1, 3},
	{1, 0x059c, 1, 22},
	{2, 0x04a5, 1, 3},
	{3, 0x04a5, 1, 3},
	{1, 0x05b3, 1, 22},
	{2, 0x04a5, 1, 3},
	{3, 0x04a5, 1, 3},
	{1, 0x05ca, 2, 45},
	{2, 0x0552, 1, 7},
	{3, 0x0552, 1, 7},
	{1, 0x05f8, 1, 5},
	{2, 0x04a5, 1, 3},
	{3, 0x04a5, 1, 3},
	{1, 0x05fe, 1, 37},
	{2, 0x04d0, 1, 11},
	{3, 0x04d0, 1, 11},
	{1, 0x0624, 1, 22},
	{2, 0x04a5, 1, 3},
	{3, 0x04a5, 1, 3},
	{1, 0x063b, 1, 22},
	{2, 0x04a5, 1, 3},
	{3, 0x04a5, 1, 3},
	{1, 0x0652, 1, 22},
	{2, 0x04a5, 1, 3},
	{3, 0x04a5, 1, 3},
	{1, 0x0669, 1, 52},
	{2, 0x041a, 1, 3},
	{3, 0x041a, 1, 3},
	{1, 0x069e, 1, 46},
	{2, 0x041a, 1, 3},
	{3, 0x041a, 1, 3},
	{1, 0x06cd, 1, 52},
	{2, 0x0702, 1, 29}
};

bool appendNotation(const Common::Array<byte> &solCode, uint16 sourceOffset,
		byte notationBytes, Common::String &output, byte repetitions = 1) {
	if (sourceOffset >= solCode.size() || solCode[sourceOffset] != notationBytes ||
		sourceOffset + 1U + notationBytes > solCode.size())
		return false;
	const char *start = (const char *)solCode.begin() + sourceOffset + 1;
	for (uint i = 0; i < repetitions; ++i) {
		if (!output.empty() && output[output.size() - 1] != '/')
			output += '/';
		output.append(start, start + notationBytes);
	}
	return true;
}

} // End of anonymous namespace

bool buildWinterVoiceNotation(const Common::Array<byte> &solCode,
		Common::String voices[3]) {
	if (solCode.size() != kWinterSolCodeLength)
		return false;

	for (uint voice = 0; voice < 3; ++voice) {
		voices[voice].clear();
		if (!appendNotation(solCode, kWinterRestOffset, kWinterRestLength, voices[voice]))
			return false;
	}

	for (uint index = 0; index < ARRAYSIZE(kWinterProgram); ++index) {
		const WinterProgramEntry &entry = kWinterProgram[index];
		if (!appendNotation(solCode, entry.sourceOffset, entry.notationBytes,
				voices[entry.voice - 1], entry.repetitions))
			return false;
	}
	return true;
}

} // End of namespace Earthrise
