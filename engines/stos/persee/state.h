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

#ifndef STOS_PERSEE_STATE_H
#define STOS_PERSEE_STATE_H

#include "stos/persee/program.h"

namespace Stos {

namespace Persee {

enum Flight { kOnFoot, kWingedSandals, kOnPegasus };
enum Goat { kGoatSacrificed = -1, kGoatOnPlateau, kGoatCarried };

struct State {
	int32 scene;
	int32 textScene;       // Keeps its replies after a blocked exit.
	int32 textDestination; // Zero after a blocked exit, otherwise textScene.
	int32 panelScene;      // Last scene shown in the people or inventory panel.
	int32 scoredScene;
	int32 flight, goat;
	int32 athenaCalls, turnsInCurrent;
	bool hasMirror, metAratavaros, drankFromSpring;
	bool pathBlocked, pickedFlowers, brokeDoor;
	bool inventoryPanel;
	Common::String lastCommand;
	PictureId selectedPicture, loadedPicture;

	State() { reset(); }
	void reset();
	bool validate(const Program &program) const;
};

} // namespace Persee

} // namespace Stos

#endif // STOS_PERSEE_STATE_H
