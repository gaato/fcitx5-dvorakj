#pragma once

#include <string>
#include <vector>

#include "core/types.h"

namespace layoutrewrite::core {

enum class EngineKind {
    Sequential,
    Chorded,
};

enum class ProfileTarget {
    Direct,
    Japanese,
    Any,
};

struct RuleAttributes {
    std::string window_title = "all";
    bool unsupported = false;
};

struct Rule {
    std::vector<Token> input;
    std::vector<OutputKey> output;
    RuleAttributes attributes;
};

struct Profile {
    std::string id;
    std::string name;
    ProfileTarget target = ProfileTarget::Any;
    EngineKind engine_kind = EngineKind::Sequential;
    int timeout_ms = 250;
    std::vector<Rule> rules;
};

} // namespace layoutrewrite::core
