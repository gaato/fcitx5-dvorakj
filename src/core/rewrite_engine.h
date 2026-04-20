#pragma once

#include <chrono>
#include <vector>

#include "core/decision.h"
#include "core/profile.h"

namespace layoutrewrite::core {

class RewriteEngine {
public:
    virtual ~RewriteEngine() = default;

    virtual void loadProfile(Profile profile) = 0;
    virtual Decision feed(const Token &token) = 0;
    virtual Decision flush() = 0;
    virtual Decision flushExpired(std::chrono::steady_clock::time_point now) = 0;
    virtual void reset() = 0;
    virtual const std::vector<Token> &pending() const = 0;
};

} // namespace layoutrewrite::core
