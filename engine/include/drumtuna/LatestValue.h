#pragma once

#include <array>
#include <atomic>
#include <type_traits>

namespace drumtuna
{

// Lock-free hand-over of the latest value from one writer thread to one reader thread (triple buffer).
// The writer never waits; the reader always gets a complete value, the newest one published.
template <typename T>
class LatestValue
{
    static_assert(std::is_trivially_copyable_v<T>);

public:
    void publish(const T& value) noexcept
    {
        buffers[static_cast<std::size_t>(writeIndex)] = value;
        writeIndex = middle.exchange(writeIndex | freshFlag, std::memory_order_acq_rel) & indexMask;
    }

    // Copies the newest value into out. Returns true if it is newer than the previous read.
    bool read(T& out) noexcept
    {
        bool fresh = false;
        if ((middle.load(std::memory_order_relaxed) & freshFlag) != 0)
        {
            readIndex = middle.exchange(readIndex, std::memory_order_acq_rel) & indexMask;
            fresh = true;
        }
        out = buffers[static_cast<std::size_t>(readIndex)];
        return fresh;
    }

private:
    static constexpr int indexMask = 3;
    static constexpr int freshFlag = 4;

    std::array<T, 3> buffers {};
    int writeIndex = 0;
    int readIndex = 1;
    std::atomic<int> middle { 2 };
};

} // namespace drumtuna
