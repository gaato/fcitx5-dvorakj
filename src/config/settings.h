#pragma once

#include <string>
#include <vector>

namespace layoutrewrite::config {

enum class EnabledMode {
    Off,
    Auto,
    ForceOn,
};

struct Settings {
    EnabledMode enabled_mode = EnabledMode::Auto;
    std::string toggle_key = "Control+Alt+Shift+L";
    bool only_for_japanese_ime = true;
    std::string direct_profile = "direct-basic";
    std::string japanese_profile = "dvorakjp";
    std::vector<std::string> allow_ime_unique_names;
    std::vector<std::string> deny_ime_unique_names;
    std::string rule_directory;
    int timeout_ms = 250;
    bool flush_on_focus_out = true;
    bool flush_on_ime_switch = true;
};

} // namespace layoutrewrite::config
