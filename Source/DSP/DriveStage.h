#pragma once
#include <cmath>
#include <juce_core/juce_core.h>

namespace SolarDrive
{
    /**
     * Overdrive stage with two voicings:
     *
     *   SOFT: tanh-based smooth saturation, warm harmonic content,
     *         gentle compression-like behaviour. Inspired by tube/op-amp
     *         soft-clipping (Tube Screamer-ish, but not a clone).
     *
     *   HARD: aggressive asymmetric clipping with a higher pre-gain
     *         and a hard ceiling. Bites earlier, sounds rougher.
     *
     * Both modes apply pre-gain (drive 0..1 mapped to 1..30x), the
     * non-linearity, and a small make-up trim to keep loudness sane.
     */
    class DriveStage
    {
    public:
        void setDrive (float driveAmount01) noexcept
        {
            drive01 = juce::jlimit (0.0f, 1.0f, driveAmount01);
            // Drive curve: 1x .. 30x, exponential feel
            preGain = 1.0f + driveAmount01 * driveAmount01 * 29.0f;
        }

        void setHardMode (bool hard) noexcept { hardMode = hard; }

        inline float processSample (float x) noexcept
        {
            const float driven = x * preGain;

            if (hardMode)
            {
                // Hard mode: extra pre-gain push + clipping
                const float pushed = driven * 1.5f;
                const float clipped = juce::jlimit (-1.0f, 1.0f, pushed);
                // Slight asymmetry for harmonic richness
                const float asym = clipped + 0.05f * clipped * clipped;
                // Make-up: ~0.7 keeps overall level reasonable
                return asym * 0.7f;
            }
            else
            {
                // Soft mode: tanh saturation
                const float sat = std::tanh (driven);
                // Make-up: blend in a touch of original cleanness at low drive
                const float wet = sat * 0.85f;
                return wet;
            }
        }

    private:
        float drive01  { 0.0f };
        float preGain  { 1.0f };
        bool  hardMode { false };
    };
}
