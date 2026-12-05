#include <doctest.h>

#include <drumtuna/LatestValue.h>
#include <drumtuna/SpscQueue.h>

#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

using namespace drumtuna;

TEST_CASE("SPSC queue delivers every accepted item in order")
{
    SpscQueue<std::uint32_t> queue;
    queue.prepare(1000);
    CHECK(queue.capacity() == 1024);

    constexpr std::uint32_t total = 2'000'000;
    std::atomic<bool> done { false };
    std::uint64_t accepted = 0;

    std::thread producer([&] {
        std::vector<std::uint32_t> block(97);
        std::uint32_t next = 0;
        while (next < total)
        {
            const auto n = std::min<std::uint32_t>(static_cast<std::uint32_t>(block.size()), total - next);
            for (std::uint32_t i = 0; i < n; ++i)
                block[i] = next + i;
            const auto pushed = queue.push(block.data(), n);
            accepted += pushed;
            next += n; // whatever did not fit is dropped, like audio when the analysis falls behind
        }
        done.store(true, std::memory_order_release);
    });

    std::vector<std::uint32_t> received(256);
    std::uint64_t count = 0;
    std::int64_t last = -1;
    bool ordered = true;
    for (;;)
    {
        const bool finished = done.load(std::memory_order_acquire);
        const auto n = queue.pop(received.data(), received.size());
        for (std::size_t i = 0; i < n; ++i)
        {
            ordered = ordered && static_cast<std::int64_t>(received[i]) > last;
            last = received[i];
        }
        count += n;
        if (finished && n == 0)
            break;
    }
    producer.join();

    CHECK(ordered);
    CHECK(count == accepted);
    CHECK(accepted + queue.droppedCount() == total);
}

TEST_CASE("Latest value never tears and never goes back in time")
{
    struct Value
    {
        std::uint64_t sequence = 0;
        std::uint64_t twice = 0;
        double payload[32] {};
    };

    LatestValue<Value> latest;
    std::atomic<bool> done { false };

    std::thread writer([&] {
        Value value;
        for (std::uint64_t i = 1; i <= 300'000; ++i)
        {
            value.sequence = i;
            value.twice = 2 * i;
            for (auto& p : value.payload)
                p = static_cast<double>(i);
            latest.publish(value);
        }
        done.store(true, std::memory_order_release);
    });

    bool consistent = true;
    std::uint64_t previous = 0;
    Value value;
    while (! done.load(std::memory_order_acquire))
    {
        latest.read(value);
        consistent = consistent && value.twice == 2 * value.sequence && value.sequence >= previous
                     && value.payload[31] == static_cast<double>(value.sequence);
        previous = value.sequence;
    }
    writer.join();
    latest.read(value);

    CHECK(consistent);
    CHECK(value.sequence == 300'000);
}
