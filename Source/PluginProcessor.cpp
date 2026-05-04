#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace SolarDrive;

SolarDriveProcessor::SolarDriveProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
    pInputGain  = apvts.getRawParameterValue (ParamID::inputGain);
    pOutputGain = apvts.getRawParameterValue (ParamID::outputGain);
    pDrive      = apvts.getRawParameterValue (ParamID::drive);
    pTilt       = apvts.getRawParameterValue (ParamID::tilt);
    pBoost      = apvts.getRawParameterValue (ParamID::boost);
    pHardMode   = apvts.getRawParameterValue (ParamID::hardMode);
    pBypass     = apvts.getRawParameterValue (ParamID::bypass);
}

bool SolarDriveProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    const auto& mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::stereo()
     && mainOut != juce::AudioChannelSet::mono())
        return false;

    return mainIn == mainOut;
}

void SolarDriveProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    tiltFilter.prepare (sampleRate, 2);
    tiltFilter.reset();

    vuInput.prepare  (sampleRate);
    vuOutput.prepare (sampleRate);
    vuInput.reset();
    vuOutput.reset();
}

void SolarDriveProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                        juce::MidiBuffer& /*midi*/)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh      = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    // Clear unused channels (safety)
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    const float inGain   = pInputGain->load();
    const float outGain  = pOutputGain->load();
    const float driveAmt = pDrive->load();
    const float tilt     = pTilt->load();
    const bool  boost    = pBoost->load()    > 0.5f;
    const bool  hard     = pHardMode->load() > 0.5f;
    const bool  bypass   = pBypass->load()   > 0.5f;

    // ─── Capture INPUT level for VU (post input-gain, pre-process) ──────────
    {
        // Use a temporary mono mixdown for metering
        juce::AudioBuffer<float> meterIn (1, numSamples);
        meterIn.clear();
        for (int ch = 0; ch < numCh; ++ch)
            meterIn.addFrom (0, 0, buffer, ch, 0, numSamples, inGain / juce::jmax (1, numCh));
        vuInput.pushBlock (meterIn.getReadPointer (0), numSamples);
    }

    if (bypass)
    {
        // Soft bypass: pass-through. Input VU already filled above.
        // Mirror to output VU as zero-ish (unused) just to avoid stale reading.
        vuOutput.pushBlock (buffer.getReadPointer (0), numSamples);
        return;
    }

    // ─── Stage 1: Input gain ────────────────────────────────────────────────
    buffer.applyGain (inGain);

    // ─── Stage 2: Boost (x10) ───────────────────────────────────────────────
    if (boost)
        buffer.applyGain (10.0f);

    // ─── Stage 3: Tilt Filter ───────────────────────────────────────────────
    tiltFilter.setTilt (tilt);
    {
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        tiltFilter.process (ctx);
    }

    // ─── Stage 4: Drive / Clipping (per-channel) ────────────────────────────
    driveStageL.setDrive (driveAmt);
    driveStageL.setHardMode (hard);
    driveStageR.setDrive (driveAmt);
    driveStageR.setHardMode (hard);

    if (numCh > 0)
    {
        auto* L = buffer.getWritePointer (0);
        for (int i = 0; i < numSamples; ++i)
            L[i] = driveStageL.processSample (L[i]);
    }
    if (numCh > 1)
    {
        auto* R = buffer.getWritePointer (1);
        for (int i = 0; i < numSamples; ++i)
            R[i] = driveStageR.processSample (R[i]);
    }

    // ─── Stage 5: Output gain ───────────────────────────────────────────────
    buffer.applyGain (outGain);

    // ─── Output VU (post everything) ────────────────────────────────────────
    {
        juce::AudioBuffer<float> meterOut (1, numSamples);
        meterOut.clear();
        for (int ch = 0; ch < numCh; ++ch)
            meterOut.addFrom (0, 0, buffer, ch, 0, numSamples,
                              1.0f / juce::jmax (1, numCh));
        vuOutput.pushBlock (meterOut.getReadPointer (0), numSamples);
    }
}

float SolarDriveProcessor::getVuLevel() const noexcept
{
    const bool bypass = pBypass != nullptr && pBypass->load() > 0.5f;
    return bypass ? vuInput.getLevel() : vuOutput.getLevel();
}

juce::AudioProcessorEditor* SolarDriveProcessor::createEditor()
{
    return new SolarDriveEditor (*this);
}

void SolarDriveProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
    {
        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        copyXmlToBinary (*xml, destData);
    }
}

void SolarDriveProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// ─── Plugin entry point ─────────────────────────────────────────────────────
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SolarDriveProcessor();
}
