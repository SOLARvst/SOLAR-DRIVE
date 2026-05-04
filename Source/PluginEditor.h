#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "UI/RoverLookAndFeel.h"
#include "UI/ConsoleMeter.h"

class SolarDriveEditor : public juce::AudioProcessorEditor
{
public:
    explicit SolarDriveEditor (SolarDriveProcessor&);
    ~SolarDriveEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    SolarDriveProcessor& processor;

    SolarDrive::RoverLookAndFeel        knobLnF;
    SolarDrive::RoverToggleLookAndFeel  toggleLnF;
    SolarDrive::StompLookAndFeel        stompLnF;

    juce::Slider inputKnob, outputKnob, driveKnob, tiltKnob;
    juce::Label  inputLabel, outputLabel, driveLabel, tiltLabel;
    juce::Label  boostLabel, hardLabel, softLabel, tiltDarkLabel, tiltBrightLabel;
    juce::Label  brandLabel, productLabel, bypassLabel;

    juce::ToggleButton boostToggle, hardToggle, bypassFootswitch;

    SolarDrive::ConsoleMeter consoleMeter;

    using SAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SAtt> aIn, aOut, aDrive, aTilt;
    std::unique_ptr<BAtt> aBoost, aHard, aBypass;

    void styleKnob (juce::Slider&);
    void styleLabel (juce::Label&, const juce::String& text, float fontSize, bool bold = true);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SolarDriveEditor)
};
