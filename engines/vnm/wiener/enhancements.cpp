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

#include "vnm/wiener/graphics.h"
#include "vnm/wiener/script.h"
#include "vnm/wiener/text.h"

namespace VNM {

namespace Wiener {

// Bonus answer layout

static const uint kBonusChoices = 5;
static const uint kBonusArray = 0x176;

static Common::Rect bonusPanel() {
	return Common::Rect(198, 163, 440, 324);
}

bool Script::positionBonusChoice(int16 &x, int16 &y) {
	const Common::Rect panel = bonusPanel();
	// NextArray advances the cursor before the GNC opens each numbered row.
	uint32 cursor;
	if (!_program.getVariable(kBonusArray + 2, cursor) || cursor < 1 || cursor > kBonusChoices)
		return fail(kInvalidData, "Invalid bonus list cursor");

	// Windows places the list low in the marquee. Center all five labels as
	// one block so removing a wrong answer leaves the other numbers in place.
	if (cursor == 1) {
		BitmapFont font;
		if (!font.load(_resources, 114))
			return fail(kInvalidData, font.getError().c_str());
		int width = 0;
		for (uint i = 0; i < kBonusChoices; ++i) {
			Common::String label;
			uint32 id;
			if (!_program.getVariable(kBonusArray + 3 + i, id) ||
					!_program.contains(id, 8) || !_program.readString(id + 8, label))
				return fail(kInvalidData, "Invalid bonus answer text");
			width = MAX(width, font.getStringWidth(label));
		}
		_bonusChoiceX = panel.left + (panel.width() - width) / 2;
	}
	const int rowHeight = 24; // Height of font 114.
	const int freeHeight = panel.height() - kBonusChoices * rowHeight;
	x = _bonusChoiceX;
	y = panel.top + (cursor - 1) * rowHeight + cursor * freeHeight / (kBonusChoices + 1);
	return true;
}

} // End of namespace Wiener

} // End of namespace VNM
