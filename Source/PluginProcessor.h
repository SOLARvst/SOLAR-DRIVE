#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "Parameters.h"
#include "DSP/TiltFilter.h"
#include "DSP/DriveStage.h"
#include "DSP/VuMeter.h"

class SolarDriveProcessor : public juce::AudioProcessor
{
public:
    SolarDriveProcessor();
    ~SolarDriveProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SOLAR DRIVE"; }
    bool acceptsMidi()  const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int  getNumPrograms() override        { return 1; }
    int  getCurrentProgram() override     { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    /** GUI uses these to drive the VU meter.
        VU shows INPUT level when bypass is ON, OUTPUT level when bypass is OFF.  */
    float getVuLevel() const noexcept;

private:
    SolarDrive::TiltFilter tiltFilter;
    SolarDrive::DriveStage driveStageL, driveStageR;
    SolarDrive::VuMeter    vuInput, vuOutput;

    // Cached parameter pointers (atomic)
    std::atomic<float>* pInputGain  { nullptr };
    std::atomic<float>* pOutputGain { nullptr };
    std::atomic<float>* pDrive      { nullptr };
    std::atomic<float>* pTilt       { nullptr };
    std::atomic<float>* pBoost      { nullptr };
    std::atomic<float>* pHardMode   { nullptr };
    std::atomic<float>* pBypass     { nullptr };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SolarDriveProcessor)
};
