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

#ifndef EARTHRISE_USER_KEYS_H
#define EARTHRISE_USER_KEYS_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Earthrise {

static const byte kUserKeyCount = 10;
static const byte kUserKeyMaximumLength = 20;

typedef Common::Array<Common::Array<byte> > UserKeyDefinitions;

class UserKeys {
public:
	explicit UserKeys(const Common::String &target, bool persist = false);

	// Borrow until the next edit or load. Empty means undefined, null invalid.
	const Common::Array<byte> *read(byte slot) const;
	const UserKeyDefinitions &definitions() const { return _definitions; }
	// Swap validated edits or restored definitions into the live game.
	bool store(byte slot, Common::Array<byte> &value);
	void restore(UserKeyDefinitions &definitions);
	void flushConfiguration() const;

	static bool accepts(byte ascii);
	static bool validateDefinitions(const UserKeyDefinitions &definitions);

private:
	Common::String _target;
	bool _persist;
	UserKeyDefinitions _definitions;
	static bool validate(const Common::Array<byte> &value);
	void updateConfiguration() const;
};

} // End of namespace Earthrise

#endif // EARTHRISE_USER_KEYS_H
