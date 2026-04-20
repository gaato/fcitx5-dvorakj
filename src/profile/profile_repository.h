#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>

#include "core/profile.h"
#include "import/dvorakj_importer.h"
#include "import/native_importer.h"

namespace layoutrewrite::profile {

class ProfileRepository {
public:
    void clear();
    void upsert(layoutrewrite::core::Profile profile);
    void loadDirectory(const std::filesystem::path &directory);
    std::optional<layoutrewrite::core::Profile> find(const std::string &id) const;

private:
    std::unordered_map<std::string, layoutrewrite::core::Profile> profiles_;
    layoutrewrite::importer::NativeTomlImporter native_importer_;
    layoutrewrite::importer::DvorakJImporter dvorakj_importer_;
};

} // namespace layoutrewrite::profile
