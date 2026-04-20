#include "fcitx/key_tokenizer.h"

#include <iomanip>
#include <sstream>

namespace layoutrewrite::fcitxaddon {

std::optional<layoutrewrite::core::Token>
KeyTokenizer::tokenize(const fcitx::KeyEvent &event) const {
    if (event.isRelease()) {
        return std::nullopt;
    }
    if (event.rawKey().code() != 0) {
        return layoutrewrite::core::Token{scancodeId(event.rawKey().code())};
    }
    const auto text = event.key().toString();
    if (text.empty()) {
        return std::nullopt;
    }
    return layoutrewrite::core::Token{text};
}

std::string KeyTokenizer::scancodeId(uint32_t code) const {
    std::ostringstream stream;
    stream << "_sc" << std::uppercase << std::hex << std::setw(3) << std::setfill('0')
           << code;
    return stream.str();
}

} // namespace layoutrewrite::fcitxaddon
