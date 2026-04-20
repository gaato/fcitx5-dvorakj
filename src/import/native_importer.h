#pragma once

#include <filesystem>

#include "core/profile.h"

namespace layoutrewrite::importer {

class NativeTomlImporter {
public:
    layoutrewrite::core::Profile importFile(const std::filesystem::path &path) const;
};

} // namespace layoutrewrite::importer
