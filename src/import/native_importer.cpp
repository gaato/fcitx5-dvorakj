#include "import/native_importer.h"

#include <stdexcept>
#include <string>

#include <toml++/toml.hpp>

namespace layoutrewrite::importer {

namespace {

using layoutrewrite::core::EngineKind;
using layoutrewrite::core::OutputKey;
using layoutrewrite::core::Profile;
using layoutrewrite::core::ProfileTarget;
using layoutrewrite::core::Rule;
using layoutrewrite::core::Token;

std::string requiredString(const toml::table &table, const char *key) {
    if (const auto value = table[key].value<std::string>()) {
        return *value;
    }
    throw std::runtime_error(std::string("Missing string field: ") + key);
}

int optionalInt(const toml::table &table, const char *key, int fallback) {
    if (const auto value = table[key].value<int64_t>()) {
        return static_cast<int>(*value);
    }
    return fallback;
}

ProfileTarget parseTarget(std::string value) {
    if (value == "direct") {
        return ProfileTarget::Direct;
    }
    if (value == "japanese") {
        return ProfileTarget::Japanese;
    }
    if (value == "any") {
        return ProfileTarget::Any;
    }
    throw std::runtime_error("Unsupported profile target: " + value);
}

EngineKind parseEngine(std::string value) {
    if (value == "sequential") {
        return EngineKind::Sequential;
    }
    if (value == "chorded") {
        return EngineKind::Chorded;
    }
    throw std::runtime_error("Unsupported engine kind: " + value);
}

std::vector<Token> parseInput(const toml::array &array) {
    std::vector<Token> input;
    input.reserve(array.size());
    for (const auto &value : array) {
        if (auto token = value.value<std::string>()) {
            input.push_back(Token{*token});
            continue;
        }
        throw std::runtime_error("Input array must contain strings");
    }
    return input;
}

std::vector<OutputKey> parseOutput(const toml::array &array) {
    std::vector<OutputKey> output;
    output.reserve(array.size());
    for (const auto &value : array) {
        if (auto token = value.value<std::string>()) {
            output.push_back(OutputKey{*token});
            continue;
        }
        throw std::runtime_error("Output array must contain strings");
    }
    return output;
}

} // namespace

Profile NativeTomlImporter::importFile(const std::filesystem::path &path) const {
    const auto result = toml::parse_file(path.string());
    Profile profile;
    profile.id = requiredString(result, "id");
    profile.name = requiredString(result, "name");
    profile.target = parseTarget(requiredString(result, "target"));
    profile.engine_kind = parseEngine(requiredString(result, "engine"));
    profile.timeout_ms = optionalInt(result, "timeout_ms", 250);

    const auto *rules = result["rules"].as_array();
    if (rules == nullptr) {
        throw std::runtime_error("rules array is required");
    }

    for (const auto &node : *rules) {
        const auto *table = node.as_table();
        if (table == nullptr) {
            throw std::runtime_error("each rules entry must be a table");
        }
        Rule rule;
        const auto *input = (*table)["input"].as_array();
        const auto *output = (*table)["output"].as_array();
        if (input == nullptr || output == nullptr) {
            throw std::runtime_error("rule.input and rule.output are required");
        }
        rule.input = parseInput(*input);
        rule.output = parseOutput(*output);
        if (const auto window = (*table)["window_title"].value<std::string>()) {
            rule.attributes.window_title = *window;
        }
        profile.rules.push_back(std::move(rule));
    }

    return profile;
}

} // namespace layoutrewrite::importer
