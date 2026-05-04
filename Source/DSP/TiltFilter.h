#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace SolarDrive
{
    /**
     * Tilt EQ filter:
     *  tilt < 0  -> Dark   (boost lows, cut highs)
     *  tilt = 0  -> Flat
     *  tilt > 0  -> Bright (cut lows, boost highs)
     *
     * Implementation: low-shelf and high-shelf around 1 kHz,
     * with opposite gains driven by the tilt parameter.
     */
    class TiltFilter
    {
    public:
        void prepare (double sampleRateHz, int numChannels)
        {
            sampleRate = sampleRateHz;

            juce::dsp::ProcessSpec spec;
            spec.sampleRate       = sampleRateHz;
            spec.maximumBlockSize = 4096;
            spec.numChannels      = (juce::uint32) numChannels;

            lowShelf.prepare (spec);
            highShelf.prepare (spec);

            setTilt (0.0f);
        }

        void reset()
        {
            lowShelf.reset();
            highShelf.reset();
        }

        /** tilt: -1..+1 */
        void setTilt (float tilt)
        {
            tilt = juce::jlimit (-1.0f, 1.0f, tilt);

            // Maximum +/- 12 dB at extremes
            const float maxDb   = 12.0f;
            const float lowGain = juce::Decibels::decibelsToGain (-tilt * maxDb);
            const float hiGain  = juce::Decibels::decibelsToGain ( tilt * maxDb);

            const float pivotHz = 1000.0f;

            *lowShelf.state  = *juce::dsp::IIR::Coefficients<float>::makeLowShelf
                (sampleRate, pivotHz, 0.7071f, lowGain);
            *highShelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf
                (sampleRate, pivotHz, 0.7071f, hiGain);
        }

        template <typename ProcessContext>
        void process (const ProcessContext& ctx) noexcept
        {
            lowShelf.process  (ctx);
            highShelf.process (ctx);
        }

    private:
        double sampleRate { 44100.0 };
        juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                       juce::dsp::IIR::Coefficients<float>> lowShelf;
        juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                       juce::dsp::IIR::Coefficients<float>> highShelf;
    };
}
