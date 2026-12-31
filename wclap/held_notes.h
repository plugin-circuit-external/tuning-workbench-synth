// The notes the engine gets, for the editor in the page. Written by the audio thread, read by the main thread.
#pragma once

#include <array>
#include <atomic>
#include <cstdint>

struct HeldNotes
{
    using Bits = std::array<uint32_t, 4>;

    void follow (const juce::MidiBuffer& midi) noexcept
    {
        for (const auto event : midi)
        {
            if (event.numBytes < 3)
                continue;

            const auto kind = event.data[0] & 0xf0;
            const auto number = (uint32_t) event.data[1] & 127u;
            const auto bit = 1u << (number % 32);

            if (kind == 0x90 && event.data[2] > 0)
            {
                held[number / 32].fetch_or (bit, std::memory_order_relaxed);
                struck[number / 32].fetch_or (bit, std::memory_order_relaxed);
            }
            else if (kind == 0x80 || kind == 0x90)
            {
                held[number / 32].fetch_and (~bit, std::memory_order_relaxed);
            }
            else if (kind == 0xb0 && (number == 120 || number == 123)) // all sound off, all notes off
            {
                clear();
            }
        }
    }

    void clear() noexcept
    {
        for (auto& word : held)
            word.store (0, std::memory_order_relaxed);
    }

    /** What is held, and what was played since the last call, however short. */
    Bits get() noexcept
    {
        Bits result;
        for (size_t i = 0; i < result.size(); ++i)
            result[i] = held[i].load (std::memory_order_relaxed) | struck[i].exchange (0, std::memory_order_relaxed);
        return result;
    }

private:
    std::array<std::atomic<uint32_t>, 4> held {}, struck {};
};
