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

#include "vnm/wiener/options.h"

#include "backends/keymapper/action.h"
#include "backends/keymapper/standard-actions.h"
#include "common/config-manager.h"
#include "common/translation.h"
#include "engines/metaengine.h"
#include "gui/ThemeEval.h"
#include "gui/widget.h"

namespace VNM {

namespace Wiener {

static const char kTimeoutOption[] = "wiener_timeout_percent";

int readQuizTimeoutPercent(const Common::String &target) {
	const int percent = ConfMan.getInt(kTimeoutOption, target);
	return percent >= 100 && percent <= 250 && percent % 50 == 0 ? percent : 100;
}

class TimeoutOptionsWidget : public GUI::OptionsContainerWidget {
public:
	TimeoutOptionsWidget(GUI::GuiObject *boss, const Common::String &name, const Common::String &target,
			const ExtraGuiOption *alphaDissolves)
		: GUI::OptionsContainerWidget(boss, name, "WienerGameOptions", target),
		  _alphaDissolves(nullptr), _alphaDissolvesOption(alphaDissolves) {
		_label = new GUI::StaticTextWidget(widgetsBoss(), _dialogLayout + ".TimeoutLabel", Common::U32String());
		_slider = new GUI::SliderWidget(widgetsBoss(), _dialogLayout + ".Timeout",
				_("Time to buzz and answer, including each bonus picture."), kTimeoutChanged);
		_slider->setMinValue(0);
		_slider->setMaxValue(3);
		if (_alphaDissolvesOption)
			_alphaDissolves = new GUI::CheckboxWidget(widgetsBoss(), _dialogLayout + ".AlphaDissolves",
					_(_alphaDissolvesOption->label), _(_alphaDissolvesOption->tooltip));
	}

	void load() override {
		_slider->setValue((readQuizTimeoutPercent(_domain) - 100) / 50);
		if (_alphaDissolves)
			_alphaDissolves->setState(ConfMan.getBool(_alphaDissolvesOption->configOption, _domain));
		updateLabel();
	}

	bool save() override {
		const int percent = 100 + 50 * _slider->getValue();
		const bool timeoutChanged = percent != readQuizTimeoutPercent(_domain);
		const bool alphaChanged = _alphaDissolves &&
				_alphaDissolves->getState() != ConfMan.getBool(_alphaDissolvesOption->configOption, _domain);
		if (timeoutChanged)
			ConfMan.setInt(kTimeoutOption, percent, _domain);
		if (alphaChanged)
			ConfMan.setBool(_alphaDissolvesOption->configOption, _alphaDissolves->getState(), _domain);
		return timeoutChanged || alphaChanged;
	}

	void handleCommand(GUI::CommandSender *sender, uint32 cmd, uint32 data) override {
		if (cmd == kTimeoutChanged)
			updateLabel();
		else
			GUI::OptionsContainerWidget::handleCommand(sender, cmd, data);
	}

private:
	enum { kTimeoutChanged = 'wTmo' };
	GUI::StaticTextWidget *_label;
	GUI::SliderWidget *_slider;
	GUI::CheckboxWidget *_alphaDissolves;
	const ExtraGuiOption *const _alphaDissolvesOption;

	void updateLabel() {
		const int percent = 100 + 50 * _slider->getValue();
		if (percent == 100)
			_label->setLabel(_("Timeout duration: Normal (100%)"));
		else
			_label->setLabel(Common::U32String::format(_("Timeout duration: %d%%"), percent));
	}

	void defineLayout(GUI::ThemeEval &layouts, const Common::String &name,
			const Common::String &overlayedLayout) const override {
		layouts.addDialog(name, overlayedLayout)
			.addLayout(GUI::ThemeLayout::kLayoutVertical)
				.addWidget("TimeoutLabel", "", -1, layouts.getVar("Globals.Line.Height"))
				.addWidget("Timeout", "Slider");
		if (_alphaDissolves)
			layouts.addWidget("AlphaDissolves", "Checkbox");
		layouts.closeLayout().closeDialog();
	}
};

void registerDefaultSettings() {
	ConfMan.registerDefault(kTimeoutOption, 100);
}

GUI::OptionsContainerWidget *buildEngineOptionsWidget(GUI::GuiObject *boss, const Common::String &name,
		const Common::String &target, const ExtraGuiOption *alphaDissolves) {
	return new TimeoutOptionsWidget(boss, name, target, alphaDissolves);
}

Common::KeymapArray initKeymaps(const char *target) {
	Common::Keymap *game = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "wiener-game", _("Game controls"));
	game->setPartialMatchAllowed(false);
	Common::Action *action = new Common::Action(Common::kStandardActionLeftClick, _("Left click"));
	action->setLeftClickEvent();
	action->addDefaultInputMapping("MOUSE_LEFT");
	action->addDefaultInputMapping("JOY_A");
	game->addAction(action);

	const Common::KeyActionEntry keys[] = {
		{"CONFIRM", Common::KeyState(Common::KEYCODE_RETURN, Common::ASCII_RETURN), "RETURN", _s("Confirm")},
		{"BUZZ1", Common::KeyState(Common::KEYCODE_q, 'q'), nullptr, _s("Player 1 buzzer (Q)")},
		{"BUZZ2", Common::KeyState(Common::KEYCODE_b, 'b'), nullptr, _s("Player 2 buzzer (B)")},
		{"BUZZ3", Common::KeyState(Common::KEYCODE_p, 'p'), nullptr, _s("Player 3 buzzer (P)")},
		{"ANSWER1", Common::KeyState(Common::KEYCODE_1, '1'), "1", _s("Answer 1")},
		{"ANSWER2", Common::KeyState(Common::KEYCODE_2, '2'), "2", _s("Answer 2")},
		{"ANSWER3", Common::KeyState(Common::KEYCODE_3, '3'), "3", _s("Answer 3")},
		{"ANSWER4", Common::KeyState(Common::KEYCODE_4, '4'), "4", _s("Answer 4")},
		{"ANSWER5", Common::KeyState(Common::KEYCODE_5, '5'), "5", _s("Answer 5")}
	};
	for (uint i = 0; i < ARRAYSIZE(keys); ++i) {
		action = new Common::Action(keys[i].id, _(keys[i].description));
		action->setKeyEvent(keys[i].ks);
		// Leave the letter keys raw: their original case also feeds script input flags.
		if (keys[i].defaultHwId)
			action->addDefaultInputMapping(keys[i].defaultHwId);
		game->addAction(action);
	}

	action = new Common::Action("ESCAPE", _("Cancel / Skip"));
	action->setCustomEngineActionEvent(kActionSkip);
	action->addDefaultInputMapping("ESCAPE");
	game->addAction(action);

	Common::Keymap *menu = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "wiener-menu", _("Game menu"));
	menu->setPartialMatchAllowed(false);
	action = new Common::Action(Common::kStandardActionOpenMainMenu, _("Game menu"));
	action->setCustomEngineActionEvent(kActionGameMenu);
	action->addDefaultInputMapping("SPACE");
	action->addDefaultInputMapping("F5");
	action->addDefaultInputMapping("JOY_LEFT_SHOULDER");
	menu->addAction(action);

	// Name entry disables the game and menu maps so that spaces and digits
	// type normally. Carry over even an explicitly empty Pause binding.
	const char *oldPause = "keymap_wiener-menu_PAUSE";
	const char *newPause = "keymap_wiener-controls_PAUSE";
	if (ConfMan.hasKey(oldPause, target)) {
		if (!ConfMan.hasKey(newPause, target))
			ConfMan.set(newPause, ConfMan.get(oldPause, target), target);
		ConfMan.removeKey(oldPause, target);
		ConfMan.flushToDisk();
	}
	Common::Keymap *controls = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "wiener-controls", _("Engine controls"));
	controls->setPartialMatchAllowed(false);
	action = new Common::Action(Common::kStandardActionPause, _("Pause"));
	action->setCustomEngineActionEvent(kActionPause);
	action->addDefaultInputMapping("C+p");
	controls->addAction(action);

	Common::KeymapArray maps;
	maps.push_back(game);
	maps.push_back(menu);
	maps.push_back(controls);
	return maps;
}

} // End of namespace Wiener

} // End of namespace VNM
