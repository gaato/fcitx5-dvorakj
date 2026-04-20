#pragma once

#include <optional>
#include <string>

#include <fcitx/event.h>

#include "core/types.h"

namespace layoutrewrite::fcitxaddon {

class KeyTokenizer {
public:
    std::optional<layoutrewrite::core::Token> tokenize(const fcitx::KeyEvent &event) const;
    std::string scancodeId(uint32_t code) const;
};

} // namespace layoutrewrite::fcitxaddon
