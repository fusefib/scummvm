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

#include "vnm/saves.h"
#include "vnm/graphics.h"
#include "vnm/script.h"
#include "common/ptr.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/engine.h"
#include "graphics/scaler.h"
#include "graphics/thumbnail.h"
#include "gui/error.h"

namespace VNM {

// The original panels cover the room before the player chooses a slot.
// Keep just its thumbnail; the GMM can take one at the save point itself.
void Scene::captureSaveThumbnail() {
	_saveThumbnail.free();
	::createThumbnail(&_saveThumbnail, (const byte *)_visible.getPixels(), _visible.w, _visible.h, _palette);
}

bool Scene::writeSaveThumbnail(Common::WriteStream &out) const {
	return _saveThumbnail.getPixels() && Graphics::saveThumbnail(out, _saveThumbnail);
}

Common::String slotFilename(const Common::String &target, uint16 slot, bool autosave) {
	if (autosave)
		return target + ".auto";
	return Common::String::format("%s.%03u", target.c_str(), unsigned(slot));
}

Common::InSaveFile *openGameSlot(const Common::String &filename, const SaveFormat &format, uint16 slot,
		uint32 signature, Common::String &name, OrpheoEdition edition) {
	Common::ScopedPtr<Common::InSaveFile> in(g_system->getSavefileManager()->openForLoading(filename));
	if (!in || in->readUint32BE() != format.tag || in->readUint16BE() != format.version)
		return nullptr;
	const uint32 storedSignature = in->readUint32BE();
	if (signature && signature != storedSignature)
		return nullptr;
	if (format.hasEdition && in->readByte() != edition)
		return nullptr;
	if (in->readUint16BE() != slot)
		return nullptr;
	const uint16 length = in->readUint16BE();
	if (length > in->size() - in->pos())
		return nullptr;
	const Common::String label = in->readString(0, length);
	if (in->err() || in->eos() || label.size() != length)
		return nullptr;
	name = label;
	return in.release();
}

bool writeSlotHeader(Common::WriteStream &out, const SaveFormat &format, uint16 slot,
		uint32 signature, const Common::String &name, OrpheoEdition edition) {
	if (name.size() > 0xffff)
		return false;
	out.writeUint32BE(format.tag);
	out.writeUint16BE(format.version);
	out.writeUint32BE(signature);
	if (format.hasEdition)
		out.writeByte(edition);
	out.writeUint16BE(slot);
	out.writeUint16BE(name.size());
	out.writeString(name);
	return !out.err();
}

bool writeSlotFile(const Common::String &filename, const byte *data, uint32 size, bool compress) {
	Common::ScopedPtr<Common::OutSaveFile> out(g_system->getSavefileManager()->openForSaving(filename, compress));
	if (!out)
		return false;
	const bool copied = out->write(data, size) == size;
	out->finalize();
	return copied && !out->err();
}

static void showSlotError(const Common::U32String &message) {
	PauseToken pause = g_engine->pauseEngine();
	GUI::displayErrorDialog(message);
}

bool deleteSlotFile(const Common::String &filename) {
	if (g_system->getSavefileManager()->removeSavefile(filename))
		return true;
	showSlotError(_("Error deleting saved game"));
	return false;
}

void showSaveError() {
	showSlotError(_("Failed to save game to file."));
}

void showLoadError() {
	showSlotError(_("Failed to load saved game from file."));
}

void Script::discardExecutionContext() {
	_mouseEvents.clear();
	_transitionEvents.clear();
	_returns.clear();
	_selectedHotspot = _capturedHotspot = 0;
	_queuedInputCount = _removedInputCount = 0;
	_eventLockDepth = _delayUntil = 0;
	_leftDown = false;
	_navigation = false;
}

bool Script::canLoadGame() const {
	uint32 pc = _pc;
	uint16 op;
	return _state == kRunning && _viewPC && !_eventLockDepth && !_leftDown && _slotCaret < 0 &&
			!_scene.transitioning() && !_orpheoMovie.playing() && !_waitingMovie && !_pendingSpeech.resource &&
			_pendingOrpheoPacket < 0 && (!_orpheoMenu || !trackingOrpheoMenu()) &&
			((_program.readUint16(pc, op) && op == kOpWait) || (_game == kGameOrpheo && atOrpheoStaircase()));
}

bool Script::canSaveGame(bool autosave) const {
	if (!canLoadGame() || _delayUntil || _soundWaitOpcode || _mouseSuspendDepth || _capturedHotspot)
		return false;
	if (_game == kGameOrpheo && atOrpheoStaircase())
		return !autosave && canSaveOrpheo(false);
	if (!_returns.empty())
		return false;
	if (_game == kGameOrpheo)
		return canSaveOrpheo(autosave);
	return _game == kGameIndian && canSaveIndian(autosave);
}

bool Script::saveGame(uint16 slot, const Common::String &name) {
	if (!canSaveGame(!slot))
		return false;
	_scene.captureSaveThumbnail();
	if (_game == kGameIndian)
		return writeIndianSlot(slot, name, !slot) != 0;
	return saveOrpheoDecision(slot, name);
}

bool Script::loadGame(uint16 slot) {
	if (!canLoadGame())
		return false;
	// Let each reader autosave just before it replaces the current game.
	// Loading the autosave itself must leave it untouched.
	if (_game == kGameIndian)
		return loadIndianSlot(slot, true);
	return _game == kGameOrpheo && readOrpheoSlot(slot, kOpReadSaveSlot, true) && loadOrpheoPacket(0);
}

} // End of namespace VNM
