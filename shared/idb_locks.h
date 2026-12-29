#pragma once
// Whose turn it is with an address's databases (IndexedDB): pages, their workers and other
// tabs each run their own transactions, and only here do they meet. Asked for, not waited
// for: one that can't go on yet asks again soon, and has its place in the line meanwhile.
// One that's gone without a word loses its place, or its turn, after a while.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

namespace fbx::shared {

class IdbLocks {
public:
    enum Mode : uint8_t { Read = 0, Write = 1, Whole = 2 };   // Whole: the database to itself
    using Clock = std::chrono::steady_clock;
    static constexpr std::chrono::seconds kWaiting{3}, kHeld{20};   // since it last asked
    static constexpr size_t kMost = 1024;

    // Whether `token` has its turn now. Asked again while it has it: for longer.
    bool ask(const std::string& token, const std::string& database, Mode mode, std::vector<std::string> scope, Clock::time_point now = Clock::now()) {
        std::erase_if(line_, [now](const Turn& t) { return now >= t.until; });
        auto at = std::find_if(line_.begin(), line_.end(), [&](const Turn& t) { return t.token == token; });
        if (at == line_.end()) {
            if (line_.size() >= kMost) return false;
            at = line_.insert(line_.end(), Turn{token, database, mode, std::move(scope), false, now});
        }
        at->held = at->held || std::none_of(line_.begin(), at, [&](const Turn& before) { return apart(before, *at); });
        at->until = now + (at->held ? kHeld : kWaiting);
        return at->held;
    }
    void done(const std::string& token) {
        std::erase_if(line_, [&](const Turn& t) { return t.token == token; });
    }

private:
    struct Turn {
        std::string              token, database;
        Mode                     mode;
        std::vector<std::string> scope;
        bool                     held;
        Clock::time_point        until;
    };
    // Whether these two can't be at once.
    static bool apart(const Turn& a, const Turn& b) {
        if (a.database != b.database) return false;
        if (a.mode == Whole || b.mode == Whole) return true;
        if (a.mode == Read && b.mode == Read) return false;
        return std::any_of(a.scope.begin(), a.scope.end(), [&](const std::string& s) { return std::find(b.scope.begin(), b.scope.end(), s) != b.scope.end(); });
    }
    std::vector<Turn> line_;
};

}  // namespace fbx::shared
