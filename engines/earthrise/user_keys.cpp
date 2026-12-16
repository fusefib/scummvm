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

#include "earthrise/user_keys.h"

#include "common/config-manager.h"

namespace Earthrise {

static const char *const kConfigKeys[kUserKeyCount] = {
	"earthrise_macro_alt_a", "earthrise_macro_alt_b", "earthrise_macro_alt_c",
	"earthrise_macro_alt_d", "earthrise_macro_alt_e", "earthrise_macro_alt_f",
	"earthrise_macro_alt_g", "earthrise_macro_alt_h", "earthrise_macro_alt_i",
	"earthrise_macro_alt_j"
};

UserKeys::UserKeys(const Common::String &target, bool persist)
	: _target(target), _persist(persist && !target.empty()) {
	// TOPSUBS:0A2A..0A47 starts with ten empty USERKEY strings. Importing
	// definitions from a previous launch is an optional host enhancement.
	_definitions.resize(kUserKeyCount);
	if (!_persist)
		return;
	for (uint i = 0; i < kUserKeyCount; ++i) {
		if (!ConfMan.hasKey(kConfigKeys[i], _target))
			continue;
		const Common::String configured = ConfMan.get(kConfigKeys[i], _target);
		for (uint j = 0; j < configured.size(); ++j)
			_definitions[i].push_back((byte)configured[j]);
		if (!validate(_definitions[i]))
			_definitions[i].clear();
	}
}

bool UserKeys::accepts(byte ascii) {
	static const char kAllowed[] =
		"0123456789abcdefghijklmnopqrstuvwxyz'ABCDEFGHIJKLMNOPQRSTUVWXYZ.,_/ !@#$%^&*():\\";
	return ascii && strchr(kAllowed, ascii);
}

bool UserKeys::validate(const Common::Array<byte> &value) {
	if (value.size() > kUserKeyMaximumLength)
		return false;
	for (uint index = 0; index < value.size(); ++index) {
		if (!accepts(value[index]))
			return false;
		if (value[index] == '^' && index + 1 != value.size())
			return false;
	}
	return true;
}

const Common::Array<byte> *UserKeys::read(byte slot) const {
	if (slot < 1 || slot > kUserKeyCount)
		return nullptr;
	const Common::Array<byte> &definition = _definitions[slot - 1];
	return validate(definition) ? &definition : nullptr;
}

bool UserKeys::store(byte slot, Common::Array<byte> &value) {
	if (slot < 1 || slot > kUserKeyCount || !validate(value))
		return false;
	_definitions[slot - 1].swap(value);
	updateConfiguration();
	return true;
}

bool UserKeys::validateDefinitions(const UserKeyDefinitions &definitions) {
	if (definitions.size() != kUserKeyCount)
		return false;
	for (uint index = 0; index < definitions.size(); ++index) {
		if (!validate(definitions[index]))
			return false;
	}
	return true;
}

void UserKeys::restore(UserKeyDefinitions &definitions) {
	// The save reader validates all ten slots before committing a load.
	_definitions.swap(definitions);
	updateConfiguration();
}

void UserKeys::updateConfiguration() const {
	if (!_persist)
		return;
	for (uint i = 0; i < kUserKeyCount; ++i) {
		const Common::Array<byte> &value = _definitions[i];
		Common::String configured;
		for (uint index = 0; index < value.size(); ++index)
			configured += (char)value[index];
		ConfMan.set(kConfigKeys[i], configured, _target);
	}
}

void UserKeys::flushConfiguration() const {
	if (_persist)
		ConfMan.flushToDisk();
}

} // End of namespace Earthrise
