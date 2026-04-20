#include "fcitx/key_replayer.h"

#include <stdexcept>

#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>

namespace layoutrewrite::fcitxaddon {

namespace {

uint32_t parseScancode(const std::string &id) {
    return static_cast<uint32_t>(std::stoul(id.substr(3), nullptr, 16));
}

} // namespace

void KeyReplayer::replay(
    fcitx::InputContext *input_context,
    const std::vector<layoutrewrite::core::OutputKey> &output) const {
    for (const auto &item : output) {
        fcitx::KeyEvent event(input_context, keyFromOutput(item), false, 0);
        input_context->keyEvent(event);
    }
}

fcitx::Key KeyReplayer::keyFromOutput(
    const layoutrewrite::core::OutputKey &output) const {
    if (output.id.rfind("_sc", 0) == 0) {
        return fcitx::Key(FcitxKey_None, fcitx::KeyState::NoState, parseScancode(output.id));
    }
    if (output.id == "BackSpace") {
        return fcitx::Key(FcitxKey_BackSpace);
    }
    if (output.id == "Return") {
        return fcitx::Key(FcitxKey_Return);
    }
    if (output.id == "space") {
        return fcitx::Key(FcitxKey_space);
    }
    if (output.id == "Escape") {
        return fcitx::Key(FcitxKey_Escape);
    }
    if (output.id.size() == 1) {
        return fcitx::Key(output.id);
    }
    return fcitx::Key(output.id);
}

} // namespace layoutrewrite::fcitxaddon
