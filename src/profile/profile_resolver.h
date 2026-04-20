#pragma once

#include <string>

#include "config/settings.h"
#include "core/profile.h"

namespace layoutrewrite::profile {

struct ImeInfo {
    std::string unique_name;
    std::string language_code;
    bool is_keyboard = false;
};

struct ResolvedProfile {
    bool enabled = false;
    std::string profile_id;
    layoutrewrite::core::ProfileTarget target = layoutrewrite::core::ProfileTarget::Any;
};

class ProfileResolver {
public:
    ResolvedProfile resolve(const layoutrewrite::config::Settings &settings,
                            bool runtime_enabled,
                            const ImeInfo &ime_info) const;
};

} // namespace layoutrewrite::profile
