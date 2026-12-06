#pragma once

#include <chrono>
#include <thread>

#include "core/types.h"

/**
 * @class Pacer
 * @brief Host-side real-time throttle for emulated CPU cycles.
 */
class Pacer {
public:
    virtual ~Pacer() = default;
    virtual void Reset() = 0;
    virtual void Wait(U32 cycles) = 0;
};

/**
 * @class RealTimePacer
 * @brief Sleeps until the emulated CPU has consumed its real-time budget.
 *
 * A monotonic deadline is advanced by cycles * cycleTime. This avoids
 * accumulating drift from per-instruction sleep_for() calls and lets the host
 * skip the sleep when the emulator is already behind (for example while the
 * process is paused by the OS).
 */
class RealTimePacer final : public Pacer {
public:
    explicit RealTimePacer(double clockHz)
        : cycleTime_(std::chrono::duration<double, std::nano>(
              1'000'000'000.0 / (clockHz > 0.0 ? clockHz : 1.0))) {}

    void Reset() override {
        started_ = false;
    }

    void Wait(const U32 cycles) override {
        if (cycles == 0)
            return;

        using Clock = std::chrono::steady_clock;
        const auto now = Clock::now();

        if (!started_) {
            deadline_ = now;
            started_ = true;
        }

        deadline_ += std::chrono::duration_cast<Clock::duration>(cycleTime_ * cycles);

        if (now < deadline_)
            std::this_thread::sleep_until(deadline_);
        else if (now - deadline_ > kMaxCatchUp)
            deadline_ = now;
    }

private:
    static constexpr std::chrono::milliseconds kMaxCatchUp{50};

    std::chrono::duration<double, std::nano> cycleTime_;
    std::chrono::steady_clock::time_point deadline_{};
    bool started_ = false;
};
