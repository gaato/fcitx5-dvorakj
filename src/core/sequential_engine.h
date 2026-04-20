#pragma once

#include <chrono>
#include <memory>
#include <unordered_map>
#include <vector>

#include "core/rewrite_engine.h"

namespace layoutrewrite::core {

class SequentialEngine final : public RewriteEngine {
public:
    SequentialEngine();
    ~SequentialEngine() override;

    void loadProfile(Profile profile) override;
    Decision feed(const Token &token) override;
    Decision flush() override;
    Decision flushExpired(std::chrono::steady_clock::time_point now) override;
    void reset() override;
    const std::vector<Token> &pending() const override { return buffer_; }

private:
    struct TrieNode {
        std::unordered_map<std::string, std::unique_ptr<TrieNode>> children;
        const Rule *rule = nullptr;
    };

    struct MatchInfo {
        bool has_prefix = false;
        bool can_extend = false;
        const Rule *exact_rule = nullptr;
    };

    void rebuildIndex();
    MatchInfo match(const std::vector<Token> &tokens) const;
    const Rule *longestExactPrefix(const std::vector<Token> &tokens,
                                   std::size_t *matched_size) const;
    std::vector<OutputKey> flushBufferToOutput();
    Decision decisionFromOutput(const std::vector<OutputKey> &output,
                                const Token &current,
                                bool had_pending_before) const;

    Profile profile_;
    TrieNode root_;
    std::vector<Token> buffer_;
    std::chrono::steady_clock::time_point last_key_time_{};
    bool has_last_key_time_ = false;
};

} // namespace layoutrewrite::core
