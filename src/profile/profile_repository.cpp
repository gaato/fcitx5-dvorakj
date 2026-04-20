#include "profile/profile_repository.h"

#include <cctype>

namespace layoutrewrite::profile {

namespace {

std::string sanitizeId(std::string value) {
    for (char &ch : value) {
        if (!std::isalnum(static_cast<unsigned char>(ch))) {
            ch = '-';
        } else {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
    }
    return value;
}

} // namespace

void ProfileRepository::clear() { profiles_.clear(); }

void ProfileRepository::upsert(layoutrewrite::core::Profile profile) {
    profiles_[profile.id] = std::move(profile);
}

void ProfileRepository::loadDirectory(const std::filesystem::path &directory) {
    if (!std::filesystem::exists(directory)) {
        return;
    }
    for (const auto &entry : std::filesystem::directory_iterator(directory)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        const auto extension = entry.path().extension().string();
        if (extension == ".toml") {
            upsert(native_importer_.importFile(entry.path()));
            continue;
        }
        if (extension == ".txt") {
            const auto stem = sanitizeId(entry.path().stem().string());
            upsert(dvorakj_importer_.importFile(
                entry.path(),
                {stem, entry.path().stem().string(),
                 layoutrewrite::core::ProfileTarget::Japanese, 250}));
        }
    }
}

std::optional<layoutrewrite::core::Profile>
ProfileRepository::find(const std::string &id) const {
    const auto iter = profiles_.find(id);
    if (iter == profiles_.end()) {
        return std::nullopt;
    }
    return iter->second;
}

} // namespace layoutrewrite::profile
