#include <cstdlib>
#include <iostream>
#include <string>

#include "config/settings.h"
#include "profile/profile_resolver.h"

namespace {

void require(bool condition, const std::string &message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

} // namespace

int main() {
    layoutrewrite::config::Settings settings;
    settings.direct_profile = "direct-basic";
    settings.japanese_profile = "dvorakjp";
    settings.only_for_japanese_ime = true;

    layoutrewrite::profile::ProfileResolver resolver;

    auto resolved = resolver.resolve(
        settings, true, {"mozc", "ja", false});
    require(resolved.enabled, "japanese ime should enable");
    require(resolved.profile_id == "dvorakjp", "japanese profile chosen");

    resolved = resolver.resolve(settings, true, {"keyboard-us", "en", true});
    require(!resolved.enabled, "direct keyboard disabled in auto japanese-only mode");

    settings.enabled_mode = layoutrewrite::config::EnabledMode::ForceOn;
    resolved = resolver.resolve(settings, true, {"keyboard-us", "en", true});
    require(resolved.enabled, "force on enables direct profile");
    require(resolved.profile_id == "direct-basic", "direct profile chosen");

    settings.allow_ime_unique_names = {"mozc"};
    resolved = resolver.resolve(settings, true, {"keyboard-us", "en", true});
    require(!resolved.enabled, "allow list should block others");

    return 0;
}
