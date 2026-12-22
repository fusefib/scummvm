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

#include "stos/persee/game.h"

#include "common/endian.h"
#include "common/stream.h"

#include "stos/saveload.h"

#include "stos/persee/renderer.h"

namespace Stos {

namespace Persee {

namespace {

const uint kSaveCells = Renderer::kTextColumns * Renderer::kTextRows;
const uint32 kMaximumSaveBytes = 32 * 1024;
const uint16 kPerseeSaveVersion = 1;

struct SaveCandidate {
	State state;
	Common::String textLanguage;
	Common::Array<StosTextWindow::Cell> cells;
	uint16 column, row;
	byte portraits[3];
	bool musicFrozen;

	SaveCandidate() : column(0), row(0), musicFrozen(false) {
		memset(portraits, 0, sizeof(portraits));
	}
};

// Short reads can leave a partial integer. Decode from initialized bytes.
static void syncWord(Common::Serializer &ser, uint16 &value) {
	byte bytes[2] = {0, 0};
	if (ser.isSaving())
		WRITE_LE_UINT16(bytes, value);
	ser.syncBytes(bytes, sizeof(bytes));
	if (ser.isLoading())
		value = READ_LE_UINT16(bytes);
}

static void syncInteger(Common::Serializer &ser, int32 &value) {
	byte bytes[4] = {0, 0, 0, 0};
	if (ser.isSaving())
		WRITE_LE_UINT32(bytes, static_cast<uint32>(value));
	ser.syncBytes(bytes, sizeof(bytes));
	if (ser.isLoading())
		value = static_cast<int32>(READ_LE_UINT32(bytes));
}

// Puzzle flags occupy four bytes in version 1 saves.
static bool syncPuzzleFlag(Common::Serializer &ser, bool &value) {
	int32 flag = value ? 1 : 0;
	syncInteger(ser, flag);
	if (flag != 0 && flag != 1)
		return false;
	value = flag != 0;
	return true;
}

static bool syncBoolean(Common::Serializer &ser, bool &value) {
	byte flag = value ? 1 : 0;
	ser.syncAsByte(flag);
	if (flag > 1 || ser.err())
		return false;
	if (ser.isLoading())
		value = flag != 0;
	return true;
}

static bool syncBoundedString(Common::Serializer &ser, Common::String &value, uint maximum) {
	if (ser.isSaving() && value.size() > maximum)
		return false;
	uint16 length = static_cast<uint16>(value.size());
	syncWord(ser, length);
	if (length > maximum || ser.err())
		return false;
	if (ser.isLoading())
		value = Common::String(length, ' ');
	if (length)
		ser.syncBytes(reinterpret_cast<byte *>(&value[0]), length);
	return !ser.err() && !memchr(value.c_str(), 0, length);
}

static bool syncPicture(Common::Serializer &ser, PictureId &picture) {
	// Version 1 stores the scene prefix, including the trailing dot.
	Common::String name;
	if (ser.isSaving())
		name = picturePrefix(picture);
	if (!syncBoundedString(ser, name, 16))
		return false;
	if (ser.isLoading())
		picture = findPicture(name);
	return picture != kNoPicture;
}

static bool syncCandidate(Common::Serializer &ser, SaveCandidate &candidate) {
	byte tag[4] = {'P', 'E', 'R', 'S'};
	if (ser.isLoading())
		memset(tag, 0, sizeof(tag));
	ser.syncBytes(tag, sizeof(tag));
	uint16 version = kPerseeSaveVersion;
	syncWord(ser, version);
	if (memcmp(tag, "PERS", sizeof(tag)) || version != kPerseeSaveVersion || ser.err())
		return false;
	byte language[2] = {0, 0};
	if (ser.isSaving()) {
		if (candidate.textLanguage.size() != sizeof(language))
			return false;
		memcpy(language, candidate.textLanguage.c_str(), sizeof(language));
	}
	ser.syncBytes(language, sizeof(language));
	if (language[0] < 'a' || language[0] > 'z' || language[1] < 'a' || language[1] > 'z' || ser.err())
		return false;
	if (ser.isLoading())
		candidate.textLanguage = Common::String(reinterpret_cast<const char *>(language), sizeof(language));

	State &state = candidate.state;
	syncInteger(ser, state.scene);
	syncInteger(ser, state.textScene);
	syncInteger(ser, state.textDestination);
	syncInteger(ser, state.panelScene);
	syncInteger(ser, state.scoredScene);
	syncInteger(ser, state.flight);
	if (!syncPuzzleFlag(ser, state.hasMirror) || !syncPuzzleFlag(ser, state.metAratavaros) ||
	    !syncPuzzleFlag(ser, state.drankFromSpring) || !syncPuzzleFlag(ser, state.pathBlocked) ||
	    !syncPuzzleFlag(ser, state.pickedFlowers) || !syncPuzzleFlag(ser, state.brokeDoor))
		return false;
	syncInteger(ser, state.athenaCalls);
	syncInteger(ser, state.goat);
	syncInteger(ser, state.turnsInCurrent);
	if (!syncBoolean(ser, state.inventoryPanel) ||
	    !syncBoundedString(ser, state.lastCommand, 4096) ||
	    !syncPicture(ser, state.selectedPicture) ||
	    !syncPicture(ser, state.loadedPicture))
		return false;

	uint16 count = kSaveCells;
	syncWord(ser, count);
	if (count != kSaveCells || ser.err())
		return false;
	if (ser.isLoading())
		candidate.cells.resize(count);
	for (uint i = 0; i < count; ++i) {
		StosTextWindow::Cell &cell = candidate.cells[i];
		ser.syncAsByte(cell.character);
		ser.syncAsByte(cell.ink);
		ser.syncAsByte(cell.paper);
		ser.syncAsByte(cell.transparent);
		ser.syncAsByte(cell.underline);
	}
	syncWord(ser, candidate.column);
	syncWord(ser, candidate.row);
	for (uint i = 0; i < ARRAYSIZE(candidate.portraits); ++i)
		ser.syncAsByte(candidate.portraits[i]);
	return syncBoolean(ser, candidate.musicFrozen);
}

static bool validPage(const Resources &resources, const SaveCandidate &page) {
	if (!page.state.validate(resources.program()) || page.cells.size() != kSaveCells ||
	    page.column >= Renderer::kTextColumns || page.row >= Renderer::kTextRows)
		return false;
	for (uint i = 0; i < page.cells.size(); ++i) {
		const StosTextWindow::Cell &cell = page.cells[i];
		if (cell.character < 32 || cell.ink > 3 || cell.paper > 3 || cell.transparent > 1 || cell.underline > 1)
			return false;
	}
	for (uint i = 0; i < ARRAYSIZE(page.portraits); ++i)
		if (page.portraits[i] && !resources.mainSprites().image(page.portraits[i]))
			return false;
	return true;
}

} // namespace

bool PerseeGame::canLoadState() const {
	return _presenter && _phase != kStopped;
}

bool PerseeGame::canSaveState() const {
	return _phase == kText && _input.empty() && _questionMacro.empty();
}

bool PerseeGame::saveState(Common::Serializer &ser) {
	if (!canSaveState())
		return false;
	SaveCandidate candidate;
	candidate.state = _state;
	candidate.textLanguage = _resources.program().languageCode();
	candidate.cells = _renderer->window().cells();
	candidate.column = _renderer->window().cursorColumn();
	candidate.row = _renderer->window().cursorRow();
	candidate.musicFrozen = _music.frozen();
	for (uint i = 0; i < ARRAYSIZE(candidate.portraits); ++i)
		candidate.portraits[i] = static_cast<byte>(_renderer->portraitID(i));
	return validPage(_resources, candidate) && syncCandidate(ser, candidate);
}

bool PerseeGame::loadState(Common::SeekableReadStream &stream) {
	if (!canLoadState())
		return false;

	const int64 end = stream.size();
	if (end < 0 || end > kMaximumSaveBytes - 4)
		return false;

	SaveCandidate candidate;
	Common::Serializer ser(&stream, nullptr);
	ser.setVersion(kStosSaveFormatVersion);
	if (!syncCandidate(ser, candidate) || stream.eos() || stream.pos() != end || !validPage(_resources, candidate))
		return false;
	if (!selectMusic(_resources.mainMusic))
		return false;

	// Preserve the transcript but clear Repeat when languages change.
	if (candidate.textLanguage != _resources.program().languageCode())
		candidate.state.lastCommand.clear();

	_renderer->stopFlash();
	_renderer->window().setInk(3);
	_renderer->window().adoptCells(candidate.cells, candidate.column, candidate.row);
	_renderer->enterText();
	_renderer->restorePortraits(candidate.portraits[0], candidate.portraits[1], candidate.portraits[2]);
	_state = Common::move(candidate.state);
	_music.setTempo(28);
	_music.setTranspose(0);
	_music.play();
	if (candidate.musicFrozen)
		_music.freeze();

	_phase = kText;
	_view = kTextView;
	_delay = 0;
	_ticks = 0;
	_mouseButtons = 0;
	_titleChoice = 0;
	_skip = kNoSkip;
	_input.clear();
	_questionMacro.clear();
	_initialPicture = false;
	_pictureMoved = false;
	_endingExitRequested = false;
	_mouseShape = -1;
	_renderer->renderText(true);
	updateCursor();
	_dirty = false;
	return true;
}

} // namespace Persee

} // namespace Stos
