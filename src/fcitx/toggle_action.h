#pragma once

#include <fcitx/action.h>

namespace layoutrewrite::fcitxaddon {

class LayoutRewrite;

class ToggleAction : public fcitx::Action {
public:
    explicit ToggleAction(LayoutRewrite *owner);

    std::string shortText(fcitx::InputContext *input_context) const override;
    std::string icon(fcitx::InputContext *input_context) const override;
    bool isChecked(fcitx::InputContext *input_context) const override;
    std::string longText(fcitx::InputContext *input_context) const override;
    void activate(fcitx::InputContext *input_context) override;

private:
    LayoutRewrite *owner_;
};

} // namespace layoutrewrite::fcitxaddon
