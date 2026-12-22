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

namespace Stos {

namespace Persee {

void State::reset() {
	scene = textScene = textDestination = scoredScene = kForest;
	panelScene = 0;
	flight = kOnFoot;
	goat = kGoatOnPlateau;
	athenaCalls = turnsInCurrent = 0;
	hasMirror = metAratavaros = drankFromSpring = false;
	pathBlocked = true;
	pickedFlowers = brokeDoor = false;
	inventoryPanel = false;
	lastCommand.clear();
	selectedPicture = loadedPicture = kPictureP1;
}

bool State::validate(const Program &program) const {
	if (flight < kOnFoot || flight > kOnPegasus || goat < kGoatSacrificed || goat > kGoatCarried ||
	    athenaCalls < 0 || turnsInCurrent < 0)
		return false;

	const Scene *current = program.scene(scene), *text = program.scene(textScene);
	const Scene *panel = panelScene ? program.scene(panelScene) : nullptr;
	if (!current || current->type != Scene::kLocation || !text || text->type != Scene::kLocation ||
	    (textDestination != 0 && textDestination != textScene) ||
	    (panelScene != 0 && (!panel || panel->type != Scene::kLocation)) ||
	    scoredScene < kForest || scoredScene > 65535 || lastCommand.size() > 4096)
		return false;

	return (selectedPicture == kKeepPicture || program.usesPicture(selectedPicture)) &&
	       program.usesPicture(loadedPicture);
}

} // namespace Persee

} // namespace Stos
