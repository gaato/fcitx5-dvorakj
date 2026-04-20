#pragma once

#include <string>
#include <variant>
#include <vector>

#include "core/types.h"

namespace layoutrewrite::core {

struct PassThrough {};

struct Buffering {
    std::vector<Token> pending;
};

struct Rewritten {
    std::vector<OutputKey> output;
};

struct FlushAndPass {
    std::vector<OutputKey> output;
    Token pass;
};

struct FlushOnly {
    std::vector<OutputKey> output;
};

using Decision =
    std::variant<PassThrough, Buffering, Rewritten, FlushAndPass, FlushOnly>;

inline std::string decisionName(const Decision &decision) {
    if (std::holds_alternative<PassThrough>(decision)) {
        return "PassThrough";
    }
    if (std::holds_alternative<Buffering>(decision)) {
        return "Buffering";
    }
    if (std::holds_alternative<Rewritten>(decision)) {
        return "Rewritten";
    }
    if (std::holds_alternative<FlushAndPass>(decision)) {
        return "FlushAndPass";
    }
    return "FlushOnly";
}

} // namespace layoutrewrite::core
