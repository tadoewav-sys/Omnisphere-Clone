#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace nexus
{
class AudioTelemetry
{
public:
    static constexpr std::size_t scopeSize = 256;
    using Scope = std::array<float, scopeSize>;

    void reset() noexcept
    {
        for (auto& sample : scopeRing)
            sample.store(0.0f, std::memory_order_relaxed);

        writeIndex = 0;
        decimator = 0;
        publishedIndex.store(0, std::memory_order_release);
        publish(0.0f, 0);
    }

    void push(float sample) noexcept
    {
        if (++decimator == 4)
        {
            decimator = 0;
            scopeRing[writeIndex % ringSize].store(sample, std::memory_order_relaxed);
            ++writeIndex;
        }
    }

    void publish(float samplePeak, int activeVoices) noexcept
    {
        publishedIndex.store(writeIndex, std::memory_order_release);
        peak.store(samplePeak, std::memory_order_relaxed);
        voices.store(activeVoices, std::memory_order_relaxed);
    }

    [[nodiscard]] Scope readScope() const noexcept
    {
        const auto end = publishedIndex.load(std::memory_order_acquire);
        const auto start = end - static_cast<std::uint32_t>(scopeSize);
        Scope result {};
        for (std::size_t i = 0; i < result.size(); ++i)
            result[i] = scopeRing[(start + i) % ringSize].load(std::memory_order_relaxed);
        return result;
    }

    [[nodiscard]] float readPeak() const noexcept { return peak.load(std::memory_order_relaxed); }
    [[nodiscard]] int readVoiceCount() const noexcept { return voices.load(std::memory_order_relaxed); }

private:
    static constexpr std::size_t ringSize = 2048;
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free && std::atomic<float>::is_always_lock_free
                  && std::atomic<int>::is_always_lock_free);
    std::array<std::atomic<float>, ringSize> scopeRing {};
    std::atomic<std::uint32_t> publishedIndex { 0 };
    std::atomic<float> peak { 0.0f };
    std::atomic<int> voices { 0 };
    std::uint32_t writeIndex = 0;
    int decimator = 0;
};
}
