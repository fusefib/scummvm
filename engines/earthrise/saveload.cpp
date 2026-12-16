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

#include "earthrise/earthrise.h"

#include "common/ptr.h"
#include "common/savefile.h"
#include "earthrise/audio_stream.h"
#include "earthrise/savegame.h"
#include "engines/metaengine.h"
#include "gui/error.h"
#include "gui/saveload.h"

namespace Earthrise {

static Common::Error readSnapshot(Common::SeekableReadStream &stream, PortableSnapshot &snapshot) {
	Common::Array<byte> bytes(kPortableSaveSize, 0);
	if (stream.read(bytes.begin(), bytes.size()) != bytes.size() || stream.err())
		return Common::kReadingFailed;
	Common::String error;
	if (!decodePortableSnapshot(bytes, snapshot, error))
		return Common::Error(Common::kReadingFailed, error);
	const CharacterState &actor = snapshot.character;
	if (!Route::supportsRoom(actor.room))
		return Common::Error(Common::kReadingFailed, Common::String::format("unsupported saved room %u", actor.room));
	if (actor.speed < kSpeedSlow || actor.speed > kSpeedFast || actor.direction > kDirectionUpLeft ||
			actor.lastDirection < kDirectionUp || actor.lastDirection > kDirectionUpLeft ||
			actor.figureCount < 1 || actor.figureCount > 8)
		return Common::Error(Common::kReadingFailed, "invalid saved movement");
	return Common::kNoError;
}

static Common::Error writeSnapshot(Common::WriteStream &stream, SavedGameData &state, const UserKeys &keys) {
	Common::Array<byte> data;
	Common::String error;
	if (!encodePortableSnapshot(state, keys.definitions(), data, error))
		return Common::Error(Common::kWritingFailed, error);
	if (stream.write(data.begin(), data.size()) != data.size() || stream.err())
		return Common::kWritingFailed;
	return Common::kNoError;
}

static void applySavedData(GameState &state, const SavedGameData &saved) {
	static_cast<SavedGameData &>(state) = saved;
	// KEYPROCS derives the cursor from COMSTR and leaves the room caller live.
	state.commandCursor = state.character.commandString[0];
	state.decompressionCount = 0;
	state.restored = true;
	state.specialCode = kSpecialNone;
}

bool EarthriseEngine::canSaveGameStateCurrently(Common::U32String *) {
	return _ready && _loaded && _state.character.room == _state.roomNumber &&
			!_inRoomAction && !_opening.active() && !_route.busy() &&
			_lines.empty() && !_menuOpen && _command.empty() &&
			!_state.pendingScoreFeedback;
}

bool EarthriseEngine::canLoadGameStateCurrently(Common::U32String *) {
	return _ready;
}

Common::Error EarthriseEngine::saveGameStream(Common::WriteStream *stream, bool) {
	if (!stream || !canSaveGameStateCurrently())
		return Common::kWritingFailed;
	return writeSnapshot(*stream, _state, _keys);
}

Common::Error EarthriseEngine::loadGameStream(Common::SeekableReadStream *stream) {
	if (!stream || !_ready)
		return Common::kReadingFailed;
	PortableSnapshot snapshot;
	const Common::Error result = readSnapshot(*stream, snapshot);
	if (result.getCode() != Common::kNoError)
		return result;

	GameState restored;
	resetGameState(restored, _state.initialRun);
	restored.soundOn = _state.soundOn;
	restored.randomSeed = _state.randomSeed;
	restored.turnCounter = _state.turnCounter;
	restored.moveCounter = _state.moveCounter;
	restored.beeCounter = _state.beeCounter;
	applySavedData(restored, snapshot);

	_opening.abandon();
	_roomReplaced = true;
	_clockValid = false;
	_menuOpen = false;
	_lines.clear();
	_status.clear();
	_command.clear();
	_movementKeys.clear();
	_music.clearTunes();
	if (_stream)
		_stream->clear(gameTime());
	else if (_mixer)
		_mixer->stopHandle(_handle);
	_state = restored;
	_loaded = _route.enter(snapshot.character.room, 0, true);
	if (!_loaded)
		return Common::kReadingFailed;
	_state.restored = false;
	_editor.restoreDisplay();
	_keys.restore(snapshot.userKeys);
	_keys.flushConfiguration();
	return Common::kNoError;
}

bool EarthriseEngine::clearSaves() {
	byte choice;
	if (!roomMenu(kTextClearSavesTitle, kTextClearSavesKeepOption, 2, 10, 5, choice))
		return false;
	bool cleared = choice == 2;
	if (cleared) {
		Common::SaveFileManager *files = getSaveFileManager();
		const Common::StringArray names = files->listSavefiles(getMetaEngine()->getSavegameFilePattern(_targetName.c_str()));
		for (uint i = 0; i < names.size(); ++i)
			if (!files->removeSavefile(names[i]))
				cleared = false;
	}
	if (!text(cleared ? kTextClearSavesCleared : kTextClearSavesNotCleared, _status))
		return false;
	present();
	return true;
}

bool EarthriseEngine::chooseNativeSave(bool save) {
	// KEYPROCS refuses saves while the live Tymak can attack off the ladder.
	if (save && _state.flags[kFlagTymakAlive] && _state.character.room == 130 && !_state.flags[kFlagOnLadder]) {
		showRoomWarning(kTextSaveRefused, 1);
		return false;
	}
	GUI::SaveLoadChooser chooser(save);
	int slot;
	{
		PauseToken pause = pauseEngine();
		slot = chooser.runModalWithCurrentTarget();
	}
	if (slot < 0 || shouldQuit())
		return false;
	Common::SaveFileManager *files = getSaveFileManager();
	Common::Error result(Common::kNoError);
	if (save) {
		Common::ScopedPtr<Common::OutSaveFile> file(files->openForSaving(getSaveStateName(slot)));
		result = file ? writeSnapshot(*file, _state, _keys) : Common::Error(Common::kWritingFailed, files->getErrorDesc());
		if (result.getCode() == Common::kNoError) {
			Common::String description = chooser.getResultString();
			if (description.empty())
				description = chooser.createDefaultSaveDescription(slot);
			getMetaEngine()->appendExtendedSave(file.get(), getTotalPlayTime(), description, false);
			if (file->err())
				result = Common::kWritingFailed;
		}
	} else {
		// KEYPROCS LOAD first resumes its suspended caller with the saved data.
		Common::ScopedPtr<Common::InSaveFile> file(files->openForLoading(getSaveStateName(slot)));
		PortableSnapshot snapshot;
		result = file ? readSnapshot(*file, snapshot) : Common::Error(Common::kReadingFailed, files->getErrorDesc());
		if (result.getCode() == Common::kNoError) {
			_keys.restore(snapshot.userKeys);
			applySavedData(_state, snapshot);
			ExtendedSavegameHeader header;
			if (MetaEngine::readSavegameHeader(file.get(), &header))
				setTotalPlayTime(header.playtime);
			file.reset();
			_editor.restoreDisplay();
			_keys.flushConfiguration();
			// KEYPROCS stops the old room's music before its MOVE caller resumes.
			clearTunes(gameTime());
		}
	}
	if (result.getCode() != Common::kNoError) {
		PauseToken pause = pauseEngine();
		GUI::displayErrorDialog(result);
		return false;
	}
	return true;
}

} // End of namespace Earthrise
