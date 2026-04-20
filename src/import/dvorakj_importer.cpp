#include "import/dvorakj_importer.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace layoutrewrite::importer {

namespace {

using layoutrewrite::core::EngineKind;
using layoutrewrite::core::OutputKey;
using layoutrewrite::core::Profile;
using layoutrewrite::core::Rule;
using layoutrewrite::core::Token;

struct Block {
    std::string header;
    std::vector<std::string> lines;
};

std::string trim(std::string value) {
    auto is_space = [](unsigned char ch) { return std::isspace(ch) != 0; };
    value.erase(value.begin(),
                std::find_if_not(value.begin(), value.end(), is_space));
    value.erase(std::find_if_not(value.rbegin(), value.rend(), is_space).base(),
                value.end());
    return value;
}

std::string removeBom(std::string text) {
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF) {
        return text.substr(3);
    }
    return text;
}

std::string removeComments(const std::string &text) {
    std::string out;
    out.reserve(text.size());
    bool in_comment = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (!in_comment && i + 1 < text.size() && text[i] == '/' && text[i + 1] == '*') {
            in_comment = true;
            ++i;
            continue;
        }
        if (in_comment && i + 1 < text.size() && text[i] == '*' && text[i + 1] == '/') {
            in_comment = false;
            ++i;
            continue;
        }
        if (!in_comment) {
            out.push_back(text[i]);
        }
    }
    return out;
}

std::vector<Block> parseBlocks(const std::string &text) {
    std::vector<Block> blocks;
    std::istringstream stream(text);
    std::string line;
    Block current;
    bool in_block = false;

    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const auto stripped = trim(line);
        if (!in_block) {
            if (!stripped.empty() && stripped.back() == '[') {
                current = Block{trim(stripped.substr(0, stripped.size() - 1)), {}};
                in_block = true;
            }
            continue;
        }

        if (stripped == "]") {
            blocks.push_back(std::move(current));
            current = Block{};
            in_block = false;
            continue;
        }
        current.lines.push_back(line);
    }

    if (in_block) {
        throw std::runtime_error("Unterminated DvorakJ block");
    }
    return blocks;
}

std::vector<std::string> splitTopLevel(const std::string &input, char delimiter) {
    std::vector<std::string> parts;
    std::string current;
    int depth_brace = 0;
    int depth_bracket = 0;
    int depth_paren = 0;
    for (char ch : input) {
        switch (ch) {
        case '{':
            ++depth_brace;
            current.push_back(ch);
            break;
        case '}':
            --depth_brace;
            current.push_back(ch);
            break;
        case '[':
            ++depth_bracket;
            current.push_back(ch);
            break;
        case ']':
            --depth_bracket;
            current.push_back(ch);
            break;
        case '(':
            ++depth_paren;
            current.push_back(ch);
            break;
        case ')':
            --depth_paren;
            current.push_back(ch);
            break;
        default:
            if (ch == delimiter && depth_brace == 0 && depth_bracket == 0 &&
                depth_paren == 0) {
                parts.push_back(trim(current));
                current.clear();
            } else {
                current.push_back(ch);
            }
            break;
        }
    }
    parts.push_back(trim(current));
    return parts;
}

std::string canonicalAlias(std::string alias) {
    alias = trim(alias);
    if (alias.size() >= 2 &&
        ((alias.front() == '{' && alias.back() == '}') ||
         (alias.front() == '[' && alias.back() == ']'))) {
        return trim(alias.substr(1, alias.size() - 2));
    }
    return alias;
}

std::string scancodeToken(int row, int column) {
    auto format = [](int value) {
        std::ostringstream stream;
        stream << "_sc" << std::uppercase << std::hex << std::setw(3) << std::setfill('0')
               << value;
        return stream.str();
    };

    static const int row1[] = {0x002, 0x003, 0x004, 0x005, 0x006, 0x007, 0x008,
                               0x009, 0x00A, 0x00B, 0x00C, 0x00D, 0x07D};
    static const int row2[] = {0x010, 0x011, 0x012, 0x013, 0x014, 0x015, 0x016,
                               0x017, 0x018, 0x019, 0x01A, 0x01B};
    static const int row3[] = {0x01E, 0x01F, 0x020, 0x021, 0x022, 0x023, 0x024,
                               0x025, 0x026, 0x027, 0x028, 0x02B};
    static const int row4[] = {0x02C, 0x02D, 0x02E, 0x02F, 0x030, 0x031, 0x032,
                               0x033, 0x034, 0x035, 0x073};

    if (row == 1 && column >= 1 && column <= static_cast<int>(std::size(row1))) {
        return format(row1[column - 1]);
    }
    if (row == 2 && column >= 1 && column <= static_cast<int>(std::size(row2))) {
        return format(row2[column - 1]);
    }
    if (row == 3 && column >= 1 && column <= static_cast<int>(std::size(row3))) {
        return format(row3[column - 1]);
    }
    if (row == 4 && column >= 1 && column <= static_cast<int>(std::size(row4))) {
        return format(row4[column - 1]);
    }
    return {};
}

struct AliasTable {
    std::unordered_map<std::string, std::vector<std::vector<std::string>>> entries;
};

std::vector<std::string> parseExprTerms(const std::string &expr) {
    std::vector<std::string> terms;
    for (std::size_t i = 0; i < expr.size();) {
        if (std::isspace(static_cast<unsigned char>(expr[i]))) {
            ++i;
            continue;
        }
        if (expr[i] == '(' || expr[i] == ')') {
            throw std::runtime_error("Simultaneous/chord syntax is unsupported in v1 importer");
        }
        if (expr[i] == '{' || expr[i] == '[') {
            const char closing = expr[i] == '{' ? '}' : ']';
            const auto end = expr.find(closing, i + 1);
            if (end == std::string::npos) {
                throw std::runtime_error("Unterminated alias token");
            }
            terms.push_back(canonicalAlias(expr.substr(i, end - i + 1)));
            i = end + 1;
            continue;
        }
        if (expr[i] == '-') {
            std::size_t end = i + 1;
            while (end < expr.size() &&
                   std::isxdigit(static_cast<unsigned char>(expr[end]))) {
                ++end;
            }
            terms.push_back(trim(expr.substr(i, end - i)));
            i = end;
            continue;
        }
        std::size_t end = i;
        while (end < expr.size() && expr[end] != '{' && expr[end] != '[' &&
               expr[end] != '(' && expr[end] != ')' &&
               !std::isspace(static_cast<unsigned char>(expr[end]))) {
            ++end;
        }
        terms.push_back(trim(expr.substr(i, end - i)));
        i = end;
    }
    return terms;
}

std::vector<std::vector<std::string>> expandAliasExpr(
    const std::string &expr,
    const AliasTable &aliases,
    std::set<std::string> &stack);

std::vector<std::vector<std::string>> expandAliasRef(const std::string &alias,
                                                     const AliasTable &aliases,
                                                     std::set<std::string> &stack) {
    if (alias.empty()) {
        return {{}};
    }
    if (alias[0] == '-') {
        std::string digits = alias.substr(1);
        std::ostringstream stream;
        stream << "_sc" << std::uppercase << std::setw(digits.size() == 2 ? 3 : digits.size())
               << std::setfill('0') << digits;
        return {{{stream.str()}}};
    }

    const auto key = canonicalAlias(alias);
    const auto iter = aliases.entries.find(key);
    if (iter == aliases.entries.end()) {
        throw std::runtime_error("Unknown DvorakJ alias: " + key);
    }
    if (!stack.insert(key).second) {
        throw std::runtime_error("Recursive DvorakJ alias: " + key);
    }

    std::vector<std::vector<std::string>> expanded;
    for (const auto &sequence : iter->second) {
        expanded.push_back(sequence);
    }
    stack.erase(key);
    return expanded;
}

std::vector<std::vector<std::string>> expandAliasExpr(
    const std::string &expr,
    const AliasTable &aliases,
    std::set<std::string> &stack) {
    const auto terms = parseExprTerms(expr);
    std::vector<std::vector<std::string>> result{{}};
    for (const auto &term : terms) {
        std::vector<std::vector<std::string>> next;
        const auto expanded = expandAliasRef(term, aliases, stack);
        for (const auto &prefix : result) {
            for (const auto &suffix : expanded) {
                auto merged = prefix;
                merged.insert(merged.end(), suffix.begin(), suffix.end());
                next.push_back(std::move(merged));
            }
        }
        result = std::move(next);
    }
    return result;
}

AliasTable parseOptionInput(const Block &block) {
    AliasTable aliases;
    for (const auto &line : block.lines) {
        const auto trimmed = trim(line);
        if (trimmed.empty()) {
            continue;
        }
        const auto separator = trimmed.find('|');
        if (separator == std::string::npos) {
            continue;
        }
        const auto lhs = canonicalAlias(trim(trimmed.substr(0, separator)));
        const auto rhs = trim(trimmed.substr(separator + 1));
        std::vector<std::vector<std::string>> alternatives;
        for (const auto &alt : splitTopLevel(rhs, ',')) {
            if (alt.empty()) {
                continue;
            }
            try {
                std::set<std::string> stack;
                if (!aliases.entries.empty() &&
                    aliases.entries.find(canonicalAlias(alt)) != aliases.entries.end()) {
                    const auto expanded = expandAliasRef(alt, aliases, stack);
                    alternatives.insert(alternatives.end(), expanded.begin(), expanded.end());
                } else {
                    const auto expanded = expandAliasExpr(alt, aliases, stack);
                    alternatives.insert(alternatives.end(), expanded.begin(), expanded.end());
                }
            } catch (const std::runtime_error &) {
                continue;
            }
        }
        if (!alternatives.empty()) {
            aliases.entries[lhs] = std::move(alternatives);
        }
    }
    return aliases;
}

std::vector<OutputKey> parseOutputSequence(const std::string &text) {
    std::vector<OutputKey> output;
    for (std::size_t i = 0; i < text.size();) {
        if (text[i] == '{') {
            const auto end = text.find('}', i + 1);
            if (end == std::string::npos) {
                throw std::runtime_error("Unterminated output command");
            }
            auto command = trim(text.substr(i + 1, end - i - 1));
            if (command.rfind("BS", 0) == 0) {
                int count = 1;
                if (command.size() > 2) {
                    count = std::stoi(trim(command.substr(2)));
                }
                for (int n = 0; n < count; ++n) {
                    output.push_back(OutputKey{"BackSpace"});
                }
            } else if (command == "Enter") {
                output.push_back(OutputKey{"Return"});
            } else if (command == "Space") {
                output.push_back(OutputKey{"space"});
            } else {
                throw std::runtime_error("Unsupported DvorakJ output command: {" + command + "}");
            }
            i = end + 1;
            continue;
        }
        output.push_back(OutputKey{std::string(1, text[i])});
        ++i;
    }
    return output;
}

std::vector<std::string> blockSelectors(const std::string &header) {
    if (header.empty()) {
        return {{}};
    }
    return splitTopLevel(header, ',');
}

std::vector<Rule> parseRules(const std::vector<Block> &blocks, const AliasTable &aliases) {
    std::vector<Rule> rules;
    for (const auto &block : blocks) {
        if (block.header == "-option-input") {
            continue;
        }
        const auto selectors = blockSelectors(block.header);
        int row = 0;
        for (const auto &line : block.lines) {
            ++row;
            int column = 0;
            for (auto cell : splitTopLevel(line, '|')) {
                ++column;
                cell = trim(cell);
                if (cell.empty()) {
                    continue;
                }
                cell = trim(cell);
                const auto scancode = scancodeToken(row, column);
                if (scancode.empty()) {
                    continue;
                }
                for (const auto &selector : selectors) {
                    try {
                        std::set<std::string> stack;
                        const auto prefixes =
                            selector.empty() ? std::vector<std::vector<std::string>>{{}}
                                             : expandAliasExpr(selector, aliases, stack);
                        const auto output = parseOutputSequence(cell);
                        for (const auto &prefix : prefixes) {
                            Rule rule;
                            for (const auto &item : prefix) {
                                rule.input.push_back(Token{item});
                            }
                            rule.input.push_back(Token{scancode});
                            rule.output = output;
                            rules.push_back(std::move(rule));
                        }
                    } catch (const std::runtime_error &) {
                        continue;
                    }
                }
            }
        }
    }
    return rules;
}

std::string readFile(const std::filesystem::path &path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream.is_open()) {
        throw std::runtime_error("Failed to open DvorakJ file: " + path.string());
    }
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return buffer.str();
}

} // namespace

Profile DvorakJImporter::importFile(const std::filesystem::path &path,
                                    const DvorakJImportOptions &options) const {
    auto text = readFile(path);
    text = removeBom(text);
    text = removeComments(text);

    const auto blocks = parseBlocks(text);
    const auto iter = std::find_if(blocks.begin(), blocks.end(), [](const Block &block) {
        return block.header == "-option-input";
    });
    if (iter == blocks.end()) {
        throw std::runtime_error("DvorakJ importer requires -option-input block");
    }

    const auto aliases = parseOptionInput(*iter);
    Profile profile;
    profile.id = options.profile_id;
    profile.name = options.profile_name;
    profile.target = options.target;
    profile.engine_kind = EngineKind::Sequential;
    profile.timeout_ms = options.timeout_ms;
    profile.rules = parseRules(blocks, aliases);
    return profile;
}

} // namespace layoutrewrite::importer
