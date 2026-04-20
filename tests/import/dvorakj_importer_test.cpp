#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "import/dvorakj_importer.h"

namespace {

using layoutrewrite::core::OutputKey;
using layoutrewrite::importer::DvorakJImportOptions;
using layoutrewrite::importer::DvorakJImporter;

void require(bool condition, const std::string &message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

std::vector<std::string> toIds(const std::vector<OutputKey> &output) {
    std::vector<std::string> ids;
    for (const auto &item : output) {
        ids.push_back(item.id);
    }
    return ids;
}

} // namespace

int main() {
    const std::filesystem::path path = std::filesystem::path(LAYOUTREWRITE_SOURCE_DIR) /
        "参考用/dvorakj_2023/data/lang/jpn/順に打鍵する配列/Dvorak 配列系/DvorakJP/"
        "DvorakJP（Cを常に出力する MS-IME 版）.txt";

    DvorakJImporter importer;
    const auto profile =
        importer.importFile(path, {"dvorakjp-imported", "Imported DvorakJP"});

    require(profile.id == "dvorakjp-imported", "profile id");
    require(!profile.rules.empty(), "rules imported");

    bool found_c_position_rule = false;
    for (const auto &rule : profile.rules) {
        if (rule.input.size() == 2 && rule.input[0].id == "_sc017" &&
            rule.input[1].id == "_sc010") {
            const auto ids = toIds(rule.output);
            if (ids == std::vector<std::string>{"BackSpace", "k", "a", "i"}) {
                found_c_position_rule = true;
                break;
            }
        }
    }
    require(found_c_position_rule, "representative c-position rule imported");
    return 0;
}
