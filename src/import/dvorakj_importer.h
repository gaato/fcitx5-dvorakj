#pragma once

#include <filesystem>
#include <string>

#include "core/profile.h"

namespace layoutrewrite::importer {

struct DvorakJImportOptions {
    std::string profile_id;
    std::string profile_name;
    layoutrewrite::core::ProfileTarget target =
        layoutrewrite::core::ProfileTarget::Japanese;
    int timeout_ms = 250;
};

class DvorakJImporter {
public:
    layoutrewrite::core::Profile importFile(const std::filesystem::path &path,
                                            const DvorakJImportOptions &options) const;
};

} // namespace layoutrewrite::importer
