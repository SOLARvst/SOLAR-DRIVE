#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace SolarDrive
{
    namespace ParamID
    {
        static constexpr auto inputGain  = "inputGain";
        static constexpr auto outputGain = "outputGain";
        static constexpr auto drive      = "drive";
        static constexpr auto tilt       = "tilt";
        static constexpr auto boost      = "boost";
        static constexpr auto hardMode   = "hardMode";
        static constexpr auto bypass     = "bypass";
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        using namespace juce;
        std::vector<std::unique_ptr<RangedAudioParameter>> params;

        // Input Gain: 0.0 .. 2.0 (default 1.0 = unity)
        params.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { ParamID::inputGain, 1 }, "Input",
            NormalisableRange<float> (0.0f, 2.0f, 0.001f), 1.0f));

        // Output Gain: 0.0 .. 2.0 (default 1.0 = unity)
        params.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { ParamID::outputGain, 1 }, "Output",
            NormalisableRange<float> (0.0f, 2.0f, 0.001f), 1.0f));

        // Drive: 0.0 .. 1.0
        params.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { ParamID::drive, 1 }, "Drive",
            NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.3f));

        // Tilt Filter: -1.0 (Dark) .. +1.0 (Bright), 0 = flat
        params.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { ParamID::tilt, 1 }, "Tilt",
            NormalisableRange<float> (-1.0f, 1.0f, 0.001f), 0.0f));

        // Boost toggle (x10 before tilt filter)
        params.push_back (std::make_unique<AudioParameterBool> (
            ParameterID { ParamID::boost, 1 }, "Boost", false));

        // Overdrive Mode: false = SOFT, true = HARD
        params.push_back (std::make_unique<AudioParameterBool> (
            ParameterID { ParamID::hardMode, 1 }, "Hard Mode", false));

        // Bypass (soft bypass)
        params.push_back (std::make_unique<AudioParameterBool> (
            ParameterID { ParamID::bypass, 1 }, "Bypass", false));

        return { params.begin(), params.end() };
    }
}
