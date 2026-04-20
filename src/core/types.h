#pragma once

#include <string>

namespace layoutrewrite::core {

enum class KeyPhase {
    Press,
    Release,
};

struct Token {
    std::string id;
    KeyPhase phase = KeyPhase::Press;

    bool operator==(const Token &other) const {
        return id == other.id && phase == other.phase;
    }
    bool operator!=(const Token &other) const { return !(*this == other); }
};

struct OutputKey {
    std::string id;

    bool operator==(const OutputKey &other) const { return id == other.id; }
    bool operator!=(const OutputKey &other) const { return !(*this == other); }
};

inline OutputKey outputFromToken(const Token &token) { return OutputKey{token.id}; }

} // namespace layoutrewrite::core
