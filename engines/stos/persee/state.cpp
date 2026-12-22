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

#include "stos/persee/state.h"

#include "stos/persee/program.h"

namespace Stos {

namespace Persee {

void State::reset() {
	scene = textScene = textDestination = score = 100;
	panelScene = 0;
	flight = mirror = arata = water = flowers = house = athena = goat = drowning = 0;
	rock = 1;
	inventoryPanel = false;
	lastCommand.clear();
	selectedPicture = loadedPicture = "P1.";
}

bool State::validate(const Program &program) const {
	const bool flags = flight >= 0 && flight <= 2 && mirror >= 0 && mirror <= 1 &&
	                   arata >= 0 && arata <= 1 && water >= 0 && water <= 1 && rock >= 0 && rock <= 1 &&
	                   flowers >= 0 && flowers <= 1 && house >= 0 && house <= 1 &&
	                   athena >= 0 && goat >= -1 && goat <= 1 && drowning >= 0;
	const Scene *current = program.scene(scene), *text = program.scene(textScene);
	const Scene *panel = panelScene ? program.scene(panelScene) : nullptr;
	if (!flags || !current || current->type != 'D' || !text || text->type != 'D' ||
	    (textDestination != 0 && textDestination != textScene) ||
	    (panelScene != 0 && (!panel || panel->type != 'D')) ||
	    score < 100 || score > 65535 || lastCommand.size() > 4096)
		return false;

	bool selected = selectedPicture == "#", loaded = false;
	const Common::Array<Scene> &scenes = program.scenes();
	for (uint i = 0; i < scenes.size(); ++i) {
		if (scenes[i].type == 'D' && scenes[i].picture != "#") {
			selected |= scenes[i].picture == selectedPicture;
			loaded |= scenes[i].picture == loadedPicture;
		}
	}
	return selected && loaded;
}

} // namespace Persee

} // namespace Stos
