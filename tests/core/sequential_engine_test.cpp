#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "core/sequential_engine.h"

namespace {

using namespace layoutrewrite::core;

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

Profile sampleProfile() {
    Profile profile;
    profile.id = "sample";
    profile.name = "sample";
    profile.timeout_ms = 10;
    profile.rules = {
        Rule{{Token{"c"}}, {OutputKey{"k"}}},
        Rule{{Token{"n"}, Token{";"}}, {OutputKey{"n"}, OutputKey{"a"}, OutputKey{"n"}, OutputKey{"n"}}},
        Rule{{Token{"h"}, Token{"n"}, Token{"q"}},
             {OutputKey{"h"}, OutputKey{"y"}, OutputKey{"o"}, OutputKey{"n"}, OutputKey{"n"}}},
    };
    return profile;
}

} // namespace

int main() {
    SequentialEngine engine;
    engine.loadProfile(sampleProfile());

    auto decision = engine.feed(Token{"c"});
    require(std::holds_alternative<Rewritten>(decision), "single rule rewrites immediately");
    require(toIds(std::get<Rewritten>(decision).output) == std::vector<std::string>{"k"},
            "single rule output");

    engine.reset();
    decision = engine.feed(Token{"n"});
    require(std::holds_alternative<Buffering>(decision), "prefix should buffer");
    decision = engine.feed(Token{";"});
    require(std::holds_alternative<Rewritten>(decision), "complete prefix rewrites");
    require(toIds(std::get<Rewritten>(decision).output) ==
                (std::vector<std::string>{"n", "a", "n", "n"}),
            "n; output");

    engine.reset();
    decision = engine.feed(Token{"h"});
    require(std::holds_alternative<Buffering>(decision), "h buffers");
    decision = engine.feed(Token{"n"});
    require(std::holds_alternative<Buffering>(decision), "hn buffers");
    decision = engine.feed(Token{"x"});
    require(std::holds_alternative<Rewritten>(decision), "mismatch flushes raw buffer");
    require(toIds(std::get<Rewritten>(decision).output) ==
                (std::vector<std::string>{"h", "n", "x"}),
            "mismatch should raw flush");

    engine.reset();
    decision = engine.feed(Token{"h"});
    require(std::holds_alternative<Buffering>(decision), "timeout case start");
    const auto flushed = engine.flush();
    require(std::holds_alternative<FlushOnly>(flushed), "flush returns flushonly");
    require(toIds(std::get<FlushOnly>(flushed).output) == (std::vector<std::string>{"h"}),
            "flush should emit raw token");

    engine.reset();
    decision = engine.feed(Token{"n"});
    require(std::holds_alternative<Buffering>(decision), "expired flush start");
    const auto expired = engine.flushExpired(std::chrono::steady_clock::now() +
                                             std::chrono::milliseconds(20));
    require(std::holds_alternative<FlushOnly>(expired), "expired flush decision");
    require(toIds(std::get<FlushOnly>(expired).output) == (std::vector<std::string>{"n"}),
            "expired flush emits raw");

    return 0;
}
