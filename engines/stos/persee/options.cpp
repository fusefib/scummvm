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

#include "stos/persee/options.h"

#include "common/config-manager.h"
#include "common/fs.h"
#include "common/language.h"
#include "common/translation.h"
#include "gui/ThemeEval.h"
#include "gui/widget.h"
#include "gui/widgets/popup.h"

#include "stos/persee/translation.h"

namespace Stos {

namespace Persee {

static const char kTextLanguage[] = "persee_text_language";

Common::String selectedTextLanguage(const Common::String &target) {
	const Common::ConfigManager::Domain *domain = target.empty() ? ConfMan.getActiveDomain() : ConfMan.getDomain(target);
	return domain ? domain->getValOrDefault(kTextLanguage) : Common::String();
}

class PerseeOptions : public GUI::OptionsContainerWidget {
public:
	PerseeOptions(GUI::GuiObject *boss, const Common::String &name, const Common::String &target, Common::StringArray &codes) :
		OptionsContainerWidget(boss, name, "PerseeOptions", target) {
		_codes.swap(codes);
		_label = new GUI::StaticTextWidget(widgetsBoss(), _dialogLayout + ".TextLabel",
			_("Game text (takes effect next launch):"));
		_languages = new GUI::PopUpWidget(widgetsBoss(), _dialogLayout + ".Languages",
			_("Install persee.dat beside the game files, then reopen this dialog."));
	}

	void load() override {
		const Common::String selected = selectedTextLanguage(_domain);
		_languages->clearEntries();
		_languages->appendEntry(_("French (Original)"), 0);
		uint tag = 0;
		for (uint i = 0; i < _codes.size(); ++i) {
			const Common::String &code = _codes[i];
			if (code == "fr") {
				_languages->appendEntry(_("French (Corrected)"), i + 1);
			} else {
				const char *description = Common::getLanguageDescription(Common::parseLanguage(code));
				_languages->appendEntry(description ? Common::String(description) : code, i + 1);
			}
			if (code == selected)
				tag = i + 1;
		}
		// Keep the preference while the translation is unavailable.
		if (!selected.empty() && !tag) {
			tag = _codes.size() + 1;
			_languages->appendEntry(_("Selected language unavailable"), tag);
		}
		_languages->setSelectedTag(tag);
	}

	bool save() override {
		const uint32 tag = _languages->getSelectedTag();
		if (tag > _codes.size())
			return false;
		const Common::String code = tag ? _codes[tag - 1] : Common::String();
		if (code == selectedTextLanguage(_domain))
			return false;
		if (code.empty())
			ConfMan.removeKey(kTextLanguage, _domain);
		else
			ConfMan.set(kTextLanguage, code, _domain);
		return true;
	}

	bool hasKeys() override {
		return !selectedTextLanguage(_domain).empty();
	}

	void setEnabled(bool enabled) override {
		_label->setEnabled(enabled);
		_languages->setEnabled(enabled);
	}

protected:
	void defineLayout(GUI::ThemeEval &layout, const Common::String &name, const Common::String &overlay) const override {
		layout.addDialog(name, overlay)
			.addLayout(GUI::ThemeLayout::kLayoutVertical)
			.addPadding(0, 0, 0, 0)
			.addWidget("TextLabel", "Checkbox")
			.addWidget("Languages", "PopUp")
			.closeLayout().closeDialog();
	}

private:
	GUI::StaticTextWidget *_label;
	GUI::PopUpWidget *_languages;
	Common::StringArray _codes;
};

GUI::OptionsContainerWidget *createOptions(GUI::GuiObject *boss,
	const Common::String &name, const Common::String &target) {
	const Common::String &domain = target.empty() ? ConfMan.getActiveDomainName() : target;
	Common::StringArray codes = Translation::languages(Common::FSNode(ConfMan.getPath("path", domain)));
	if (codes.empty())
		return nullptr;
	return new PerseeOptions(boss, name, domain, codes);
}

} // namespace Persee

} // namespace Stos
