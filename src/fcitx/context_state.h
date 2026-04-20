#pragma once

#include <chrono>
#include <memory>
#include <string>

#include <fcitx/inputcontextproperty.h>

#include "core/rewrite_engine.h"

namespace layoutrewrite::fcitxaddon {

class ContextState : public fcitx::InputContextProperty {
public:
    bool runtime_enabled = true;
    bool suppress_reentry = false;
    std::string active_profile_id;
    std::unique_ptr<layoutrewrite::core::RewriteEngine> engine;
    std::chrono::steady_clock::time_point last_key_time{};
    bool has_last_key_time = false;

    void clearRewriteState() {
        active_profile_id.clear();
        engine.reset();
        has_last_key_time = false;
    }

    void copyTo(fcitx::InputContextProperty *other) override {
        auto *state = static_cast<ContextState *>(other);
        state->runtime_enabled = runtime_enabled;
    }

    bool needCopy() const override { return true; }
};

} // namespace layoutrewrite::fcitxaddon
