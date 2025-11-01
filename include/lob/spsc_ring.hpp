#pragma once

#include <atomic>
#include <cassert>
#include <cstdint>

namespace lob {

// Lock-free single-producer single-consumer ring buffer
template <typename T, size_t Capacity>
class SPSCRing {
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be power of 2");
    static constexpr size_t Mask = Capacity - 1;

public:
    SPSCRing() : head_(0), tail_(0) {}

    // Producer: returns false if full
    bool push(const T& item) {
        size_t head = head_.load(std::memory_order_relaxed);
        size_t next = (head + 1) & Mask;
        
        // Check if full (tail would wrap to head)
        if (next == tail_.load(std::memory_order_acquire)) {
            return false;
        }
        
        buffer_[head] = item;
        head_.store(next, std::memory_order_release);
        return true;
    }

    // Consumer: returns false if empty
    bool pop(T& item) {
        size_t tail = tail_.load(std::memory_order_relaxed);
        
        if (tail == head_.load(std::memory_order_acquire)) {
            return false;
        }
        
        item = buffer_[tail];
        tail_.store((tail + 1) & Mask, std::memory_order_release);
        return true;
    }

    bool empty() const {
        return tail_.load(std::memory_order_relaxed) == 
               head_.load(std::memory_order_relaxed);
    }

    size_t size() const {
        size_t h = head_.load(std::memory_order_relaxed);
        size_t t = tail_.load(std::memory_order_relaxed);
        return (h >= t) ? (h - t) : (Capacity - t + h);
    }

private:
    alignas(64) std::atomic<size_t> head_;  // producer writes
    alignas(64) std::atomic<size_t> tail_;  // consumer writes
    T buffer_[Capacity];
};

}

