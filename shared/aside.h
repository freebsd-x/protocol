#pragma once

// Work off a program's event loop, on a thread of its own. std::thread throws where the system can't
// make one just then, and that ended the whole program (the desktop, with everything open in it, on 2026-12-26:
// "thread constructor failed: Cannot allocate memory", while a virtual machine had the memory).
// So: aside(work) never throws. What can't start now is kept, and started by a thread that's
// been there since the beginning, as soon as it can be: late, but neither lost nor on the
// caller's thread.

#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <system_error>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>

namespace fbx {

class Aside {
public:
    using Start = std::function<void(const std::function<void()>&)>;      // throws std::system_error when it can't
    explicit Aside(Start start = [](const std::function<void()>& w) { std::thread(w).detach(); }) : start_(std::move(start)) {}
    Aside(const Aside&) = delete;
    Aside& operator=(const Aside&) = delete;

    // At the start, while there's room for it.
    void ready() noexcept {
        std::lock_guard lk(m_);
        if (spare_) return;
        try { std::thread([this] { later(); }).detach(); spare_ = true; } catch (const std::system_error&) {}
    }
    void run(std::function<void()> work) noexcept {
        ready();
        try { start_(work); return; } catch (const std::system_error& e) {
            std::cerr << "a thread couldn't be started (" << e.what() << "); trying again\n";
        }
        { std::lock_guard lk(m_); waiting_.push_back(std::move(work)); }
        cv_.notify_one();
    }

private:
    void later() {
        std::unique_lock lk(m_);
        for (;;) {
            cv_.wait(lk, [this] { return !waiting_.empty(); });
            const auto work = std::move(waiting_.front());
            waiting_.pop_front();
            lk.unlock();
            for (;;) {
                try { start_(work); break; } catch (const std::system_error&) { std::this_thread::sleep_for(std::chrono::milliseconds(100)); }
            }
            lk.lock();
        }
    }
    Start start_;
    std::mutex m_;
    std::condition_variable cv_;
    std::deque<std::function<void()>> waiting_;
    bool spare_ = false;
};

// (Never taken down: its thread is there until the program ends.)
inline Aside& theAside() { static Aside* const a = new Aside; return *a; }

// As std::thread(work, args...).detach().
template <class F, class... A>
void aside(F&& work, A&&... args) noexcept {
    auto all = std::make_shared<std::tuple<std::decay_t<F>, std::decay_t<A>...>>(std::forward<F>(work), std::forward<A>(args)...);
    theAside().run([all] { std::apply([](auto& f, auto&... a) { (void)std::invoke(std::move(f), std::move(a)...); }, *all); });
}

}  // namespace fbx
