#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

namespace drumtuna
{

// Single-producer single-consumer queue. Wait-free and allocation free after prepare(), so the
// producer can be the audio thread. When the queue is full, new items are dropped and counted.
template <typename T>
class SpscQueue
{
    static_assert(std::is_trivially_copyable_v<T>);
    static_assert(std::atomic<std::size_t>::is_always_lock_free);
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free);

public:
    // Not thread safe: call it while neither side is running. Capacity is rounded up to a power of two.
    void prepare(std::size_t minimumCapacity)
    {
        std::size_t capacity = 1;
        while (capacity < minimumCapacity)
            capacity <<= 1;
        items.assign(capacity, T {});
        mask = capacity - 1;
        head.store(0, std::memory_order_relaxed);
        tail.store(0, std::memory_order_relaxed);
        dropped.store(0, std::memory_order_relaxed);
    }

    // Producer side. Returns how many items were queued.
    std::size_t push(const T* source, std::size_t count) noexcept
    {
        const auto writeIndex = head.load(std::memory_order_relaxed);
        const auto readIndex = tail.load(std::memory_order_acquire);
        const auto accepted = std::min(count, items.size() - (writeIndex - readIndex));
        for (std::size_t i = 0; i < accepted; ++i)
            items[(writeIndex + i) & mask] = source[i];
        head.store(writeIndex + accepted, std::memory_order_release);
        if (accepted < count)
            dropped.fetch_add(count - accepted, std::memory_order_relaxed);
        return accepted;
    }

    bool push(const T& item) noexcept { return push(&item, 1) == 1; }

    // Consumer side. Returns how many items were copied to destination.
    std::size_t pop(T* destination, std::size_t maxCount) noexcept
    {
        const auto readIndex = tail.load(std::memory_order_relaxed);
        const auto writeIndex = head.load(std::memory_order_acquire);
        const auto available = std::min(maxCount, writeIndex - readIndex);
        for (std::size_t i = 0; i < available; ++i)
            destination[i] = items[(readIndex + i) & mask];
        tail.store(readIndex + available, std::memory_order_release);
        return available;
    }

    std::size_t capacity() const noexcept { return items.size(); }
    std::uint64_t droppedCount() const noexcept { return dropped.load(std::memory_order_relaxed); }

private:
    std::vector<T> items;
    std::size_t mask = 0;
    alignas(64) std::atomic<std::size_t> head { 0 };
    alignas(64) std::atomic<std::size_t> tail { 0 };
    alignas(64) std::atomic<std::uint64_t> dropped { 0 };
};

} // namespace drumtuna
