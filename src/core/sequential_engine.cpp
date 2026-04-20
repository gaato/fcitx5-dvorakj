#include "core/sequential_engine.h"

#include <algorithm>
#include <utility>

namespace layoutrewrite::core {

namespace {

bool isSingleRawPassThrough(const std::vector<OutputKey> &output,
                            const Token &current,
                            bool had_pending_before) {
    return !had_pending_before && output.size() == 1 && output.front().id == current.id;
}

} // namespace

SequentialEngine::SequentialEngine() = default;

SequentialEngine::~SequentialEngine() = default;

void SequentialEngine::loadProfile(Profile profile) {
    profile_ = std::move(profile);
    reset();
    rebuildIndex();
}

Decision SequentialEngine::feed(const Token &token) {
    const bool had_pending_before = !buffer_.empty();
    buffer_.push_back(token);
    last_key_time_ = std::chrono::steady_clock::now();
    has_last_key_time_ = true;

    std::vector<OutputKey> emitted;
    while (!buffer_.empty()) {
        const auto info = match(buffer_);
        if (info.has_prefix) {
            if (info.exact_rule != nullptr && !info.can_extend) {
                emitted.insert(emitted.end(), info.exact_rule->output.begin(),
                               info.exact_rule->output.end());
                buffer_.clear();
                return decisionFromOutput(emitted, token, had_pending_before);
            }
            if (emitted.empty()) {
                return Buffering{buffer_};
            }
            return Rewritten{emitted};
        }

        std::size_t matched_size = 0;
        if (const auto *exact = longestExactPrefix(buffer_, &matched_size)) {
            emitted.insert(emitted.end(), exact->output.begin(), exact->output.end());
            buffer_.erase(buffer_.begin(), buffer_.begin() + static_cast<std::ptrdiff_t>(matched_size));
            continue;
        }

        emitted.push_back(outputFromToken(buffer_.front()));
        buffer_.erase(buffer_.begin());
    }

    return decisionFromOutput(emitted, token, had_pending_before);
}

Decision SequentialEngine::flush() {
    auto output = flushBufferToOutput();
    has_last_key_time_ = false;
    return FlushOnly{output};
}

Decision SequentialEngine::flushExpired(std::chrono::steady_clock::time_point now) {
    if (buffer_.empty() || !has_last_key_time_) {
        return FlushOnly{};
    }
    if (profile_.timeout_ms <= 0) {
        return FlushOnly{};
    }
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - last_key_time_);
    if (elapsed.count() < profile_.timeout_ms) {
        return FlushOnly{};
    }
    return flush();
}

void SequentialEngine::reset() {
    buffer_.clear();
    has_last_key_time_ = false;
}

void SequentialEngine::rebuildIndex() {
    root_ = TrieNode{};
    for (const auto &rule : profile_.rules) {
        auto *node = &root_;
        for (const auto &token : rule.input) {
            auto &child = node->children[token.id];
            if (!child) {
                child = std::make_unique<TrieNode>();
            }
            node = child.get();
        }
        node->rule = &rule;
    }
}

SequentialEngine::MatchInfo SequentialEngine::match(
    const std::vector<Token> &tokens) const {
    const TrieNode *node = &root_;
    for (const auto &token : tokens) {
        const auto iter = node->children.find(token.id);
        if (iter == node->children.end()) {
            return {};
        }
        node = iter->second.get();
    }
    MatchInfo info;
    info.has_prefix = true;
    info.can_extend = !node->children.empty();
    info.exact_rule = node->rule;
    return info;
}

const Rule *SequentialEngine::longestExactPrefix(const std::vector<Token> &tokens,
                                                 std::size_t *matched_size) const {
    const TrieNode *node = &root_;
    const Rule *best = nullptr;
    std::size_t best_size = 0;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const auto iter = node->children.find(tokens[i].id);
        if (iter == node->children.end()) {
            break;
        }
        node = iter->second.get();
        if (node->rule != nullptr) {
            best = node->rule;
            best_size = i + 1;
        }
    }
    if (matched_size != nullptr) {
        *matched_size = best_size;
    }
    return best;
}

std::vector<OutputKey> SequentialEngine::flushBufferToOutput() {
    std::vector<OutputKey> emitted;
    while (!buffer_.empty()) {
        std::size_t matched_size = 0;
        if (const auto *exact = longestExactPrefix(buffer_, &matched_size)) {
            emitted.insert(emitted.end(), exact->output.begin(), exact->output.end());
            buffer_.erase(buffer_.begin(), buffer_.begin() + static_cast<std::ptrdiff_t>(matched_size));
            continue;
        }
        emitted.push_back(outputFromToken(buffer_.front()));
        buffer_.erase(buffer_.begin());
    }
    return emitted;
}

Decision SequentialEngine::decisionFromOutput(const std::vector<OutputKey> &output,
                                              const Token &current,
                                              bool had_pending_before) const {
    if (output.empty()) {
        return Buffering{buffer_};
    }
    if (isSingleRawPassThrough(output, current, had_pending_before)) {
        return PassThrough{};
    }
    return Rewritten{output};
}

} // namespace layoutrewrite::core
