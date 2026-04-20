#include "fcitx/toggle_action.h"

#include "fcitx/addon.h"

namespace layoutrewrite::fcitxaddon {

ToggleAction::ToggleAction(LayoutRewrite *owner) : owner_(owner) { setCheckable(true); }

std::string ToggleAction::shortText(fcitx::InputContext *input_context) const {
    return owner_->actionShortText(input_context);
}

std::string ToggleAction::icon(fcitx::InputContext * /*input_context*/) const {
    return "input-keyboard";
}

bool ToggleAction::isChecked(fcitx::InputContext *input_context) const {
    return owner_->actionChecked(input_context);
}

std::string ToggleAction::longText(fcitx::InputContext *input_context) const {
    return owner_->actionLongText(input_context);
}

void ToggleAction::activate(fcitx::InputContext *input_context) {
    owner_->toggleRuntime(input_context);
}

} // namespace layoutrewrite::fcitxaddon
