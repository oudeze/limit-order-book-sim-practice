#pragma once

#include <chrono>
#include <cstdint>

namespace lob {

// Microsecond timestamps for latency measurement
inline uint64_t now_us() {
    auto now = std::chrono::steady_clock::now();
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(
        now.time_since_epoch()
    );
    return static_cast<uint64_t>(us.count());
}

// Simple latency timer
struct LatencyTimer {
    uint64_t start_us;
    
    LatencyTimer() : start_us(now_us()) {}
    
    uint64_t elapsed_us() const {
        return now_us() - start_us;
    }
    
    void reset() {
        start_us = now_us();
    }
};

}

