#pragma once
#include <atomic>
#include <cmath>
#include <juce_core/juce_core.h>

namespace SolarDrive
{
    /**
     * Simple VU-style level follower with classic ballistics.
     * Attack ~10ms, Release ~300ms. Output is an envelope in linear
     * amplitude (0..~1+), readable from the GUI thread.
     */
    class VuMeter
    {
    public:
        void prepare (double sampleRateHz) noexcept
        {
            sampleRate  = sampleRateHz;
            attackCoef  = std::exp (-1.0 / (0.010 * sampleRate));   // 10 ms
            releaseCoef = std::exp (-1.0 / (0.300 * sampleRate));   // 300 ms
            envelope    = 0.0f;
            output.store (0.0f, std::memory_order_relaxed);
        }

        void reset() noexcept
        {
            envelope = 0.0f;
            output.store (0.0f, std::memory_order_relaxed);
        }

        /** Push one sample (audio thread). */
        inline void pushSample (float x) noexcept
        {
            const float rect = std::abs (x);
            const float coef = (rect > envelope) ? (float) attackCoef
                                                 : (float) releaseCoef;
            envelope = rect + coef * (envelope - rect);
        }

        /** Push a block (audio thread). Use the peak of the block then store. */
        inline void pushBlock (const float* data, int numSamples) noexcept
        {
            for (int i = 0; i < numSamples; ++i)
                pushSample (data[i]);

            output.store (envelope, std::memory_order_relaxed);
        }

        /** Read the current value (GUI thread). */
        float getLevel() const noexcept
        {
            return output.load (std::memory_order_relaxed);
        }

    private:
        double sampleRate  { 44100.0 };
        double attackCoef  { 0.0 };
        double releaseCoef { 0.0 };
        float  envelope    { 0.0f };
        std::atomic<float> output { 0.0f };
    };
}
