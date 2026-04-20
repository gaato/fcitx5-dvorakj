#include "profile/profile_resolver.h"

#include <algorithm>

namespace layoutrewrite::profile {

namespace {

bool contains(const std::vector<std::string> &values, const std::string &needle) {
    return std::find(values.begin(), values.end(), needle) != values.end();
}

} // namespace

ResolvedProfile ProfileResolver::resolve(const layoutrewrite::config::Settings &settings,
                                         bool runtime_enabled,
                                         const ImeInfo &ime_info) const {
    ResolvedProfile result;
    if (!runtime_enabled || settings.enabled_mode == layoutrewrite::config::EnabledMode::Off) {
        return result;
    }
    if (!settings.allow_ime_unique_names.empty() &&
        !contains(settings.allow_ime_unique_names, ime_info.unique_name)) {
        return result;
    }
    if (contains(settings.deny_ime_unique_names, ime_info.unique_name)) {
        return result;
    }

    const bool japanese_ime = ime_info.language_code == "ja";
    if (settings.enabled_mode == layoutrewrite::config::EnabledMode::Auto &&
        settings.only_for_japanese_ime && !japanese_ime) {
        return result;
    }

    result.enabled = true;
    if (japanese_ime) {
        result.target = layoutrewrite::core::ProfileTarget::Japanese;
        result.profile_id = settings.japanese_profile;
    } else {
        result.target = layoutrewrite::core::ProfileTarget::Direct;
        result.profile_id = settings.direct_profile;
    }
    return result;
}

} // namespace layoutrewrite::profile
