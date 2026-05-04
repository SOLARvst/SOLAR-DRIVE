#include "PluginEditor.h"

using namespace SolarDrive;

SolarDriveEditor::SolarDriveEditor (SolarDriveProcessor& p)
    : juce::AudioProcessorEditor (p),
      processor (p),
      consoleMeter (p)
{
    // Reduced 20% from 820x540 -> 656x432
    setSize (656, 432);

    // ─── Knobs ──────────────────────────────────────────────────────────────
    styleKnob (inputKnob);
    styleKnob (outputKnob);
    styleKnob (driveKnob);
    styleKnob (tiltKnob);

    addAndMakeVisible (inputKnob);
    addAndMakeVisible (outputKnob);
    addAndMakeVisible (driveKnob);
    addAndMakeVisible (tiltKnob);

    // ─── Labels ─────────────────────────────────────────────────────────────
    styleLabel (inputLabel,  "INPUT",  10.0f);
    styleLabel (outputLabel, "OUTPUT", 10.0f);
    styleLabel (driveLabel,  "DRIVE",  13.0f);
    styleLabel (tiltLabel,   "TILT",   10.0f);

    styleLabel (boostLabel, "BOOST", 9.0f);
    styleLabel (hardLabel,  "HARD",  9.0f);
    styleLabel (softLabel,  "SOFT",  9.0f);

    styleLabel (tiltDarkLabel,   "DARK",   8.0f, false);
    styleLabel (tiltBrightLabel, "BRIGHT", 8.0f, false);

    styleLabel (brandLabel,   "made by SOLARvst", 9.0f, false);
    styleLabel (productLabel, "SOLAR  DRIVE", 21.0f);
    productLabel.setColour (juce::Label::textColourId, Theme::Accent);

    styleLabel (bypassLabel, "BYPASS", 8.0f, false);

    tiltDarkLabel  .setColour (juce::Label::textColourId, Theme::TextDim);
    tiltBrightLabel.setColour (juce::Label::textColourId, Theme::TextDim);
    brandLabel     .setColour (juce::Label::textColourId, Theme::TextDim);
    bypassLabel    .setColour (juce::Label::textColourId, Theme::TextDim);

    addAndMakeVisible (inputLabel);
    addAndMakeVisible (outputLabel);
    addAndMakeVisible (driveLabel);
    addAndMakeVisible (tiltLabel);
    addAndMakeVisible (boostLabel);
    addAndMakeVisible (hardLabel);
    addAndMakeVisible (softLabel);
    addAndMakeVisible (tiltDarkLabel);
    addAndMakeVisible (tiltBrightLabel);
    addAndMakeVisible (bypassLabel);
    // brandLabel is no longer used as a Label - drawn in paint() with mixed fonts.

    // ─── Toggles ────────────────────────────────────────────────────────────
    boostToggle.setLookAndFeel (&toggleLnF);
    hardToggle.setLookAndFeel  (&toggleLnF);
    bypassFootswitch.setLookAndFeel (&stompLnF);
    bypassFootswitch.setClickingTogglesState (true);

    addAndMakeVisible (boostToggle);
    addAndMakeVisible (hardToggle);
    addAndMakeVisible (bypassFootswitch);

    // ─── Console Meter (top center, analog console style) ──────────────────
    addAndMakeVisible (consoleMeter);

    // ─── Attachments ────────────────────────────────────────────────────────
    aIn     = std::make_unique<SAtt> (processor.apvts, ParamID::inputGain,  inputKnob);
    aOut    = std::make_unique<SAtt> (processor.apvts, ParamID::outputGain, outputKnob);
    aDrive  = std::make_unique<SAtt> (processor.apvts, ParamID::drive,      driveKnob);
    aTilt   = std::make_unique<SAtt> (processor.apvts, ParamID::tilt,       tiltKnob);
    aBoost  = std::make_unique<BAtt> (processor.apvts, ParamID::boost,      boostToggle);
    aHard   = std::make_unique<BAtt> (processor.apvts, ParamID::hardMode,   hardToggle);
    aBypass = std::make_unique<BAtt> (processor.apvts, ParamID::bypass,     bypassFootswitch);
}

SolarDriveEditor::~SolarDriveEditor()
{
    inputKnob.setLookAndFeel (nullptr);
    outputKnob.setLookAndFeel (nullptr);
    driveKnob.setLookAndFeel (nullptr);
    tiltKnob.setLookAndFeel (nullptr);
    boostToggle.setLookAndFeel (nullptr);
    hardToggle.setLookAndFeel (nullptr);
    bypassFootswitch.setLookAndFeel (nullptr);
}

void SolarDriveEditor::styleKnob (juce::Slider& s)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setLookAndFeel (&knobLnF);
    s.setRotaryParameters (juce::degreesToRadians (-135.0f),
                           juce::degreesToRadians ( 135.0f),
                           true);
}

void SolarDriveEditor::styleLabel (juce::Label& l, const juce::String& text, float fontSize, bool bold)
{
    l.setText (text, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(), fontSize,
                            bold ? juce::Font::bold : juce::Font::plain));
    l.setColour (juce::Label::textColourId, Theme::TextMain);
}

void SolarDriveEditor::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    // Background gradient
    juce::ColourGradient bg (Theme::BgTop,    b.getCentreX(), b.getY(),
                             Theme::BgBottom, b.getCentreX(), b.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRect (b);

    // Subtle grid
    g.setColour (juce::Colour (0x10ffffff));
    for (int x = 0; x < (int) b.getWidth(); x += 32)
        g.drawLine ((float) x, 0.0f, (float) x, b.getHeight(), 0.5f);
    for (int y = 0; y < (int) b.getHeight(); y += 32)
        g.drawLine (0.0f, (float) y, b.getWidth(), (float) y, 0.5f);

    // Outer chassis frame
    auto frame = b.reduced (5.0f);
    g.setColour (Theme::FrameEdge);
    g.drawRoundedRectangle (frame, 10.0f, 1.2f);
    g.setColour (Theme::Accent.withAlpha (0.20f));
    g.drawRoundedRectangle (frame.reduced (2.5f), 8.0f, 0.8f);

    // Top bar
    auto topBar = juce::Rectangle<float> (frame.getX() + 8.0f, frame.getY() + 8.0f,
                                          frame.getWidth() - 16.0f, 40.0f);
    {
        juce::ColourGradient barGrad (juce::Colour (0xff0e1620), topBar.getCentreX(), topBar.getY(),
                                      juce::Colour (0xff05080c), topBar.getCentreX(), topBar.getBottom(), false);
        g.setGradientFill (barGrad);
        g.fillRoundedRectangle (topBar, 5.0f);
        g.setColour (Theme::PanelLine);
        g.drawRoundedRectangle (topBar, 5.0f, 1.0f);
    }
    {
        // Cyan dot + glow
        g.setColour (Theme::AccentGlow);
        g.fillEllipse (topBar.getX() + 11.0f, topBar.getCentreY() - 8.0f, 16.0f, 16.0f);
        g.setColour (Theme::Accent);
        g.fillEllipse (topBar.getX() + 15.0f, topBar.getCentreY() - 4.0f, 8.0f, 8.0f);

        // Title - "SOLAR" white (large, with extra letter spacing), "DRIVE" cyan
        juce::Font solarFont ("Impact", 28.0f, juce::Font::plain);
        solarFont.setExtraKerningFactor (0.10f);
        const juce::Font driveFont (juce::Font::getDefaultSansSerifFontName(), 17.0f, juce::Font::bold);
        const int titleX = (int) topBar.getX() + 32;
        const int titleY = (int) topBar.getY();
        const int titleH = (int) topBar.getHeight();

        g.setFont (solarFont);
        const int solarW = solarFont.getStringWidth ("SOLAR ");
        g.setColour (Theme::TextMain);
        g.drawText ("SOLAR",
                    juce::Rectangle<int> (titleX, titleY, solarW, titleH),
                    juce::Justification::centredLeft);

        g.setFont (driveFont);
        g.setColour (Theme::Accent);
        g.drawText ("DRIVE",
                    juce::Rectangle<int> (titleX + solarW, titleY, 200, titleH),
                    juce::Justification::centredLeft);

        // Subtitle right
        g.setColour (Theme::TextDim);
        g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(), 9.0f, juce::Font::plain));
        g.drawText ("STEREO  OVERDRIVE  //  ANALOG  HEAT",
                    juce::Rectangle<int> ((int) topBar.getX() + 200, (int) topBar.getY(),
                                          (int) topBar.getWidth() - 210, (int) topBar.getHeight()),
                    juce::Justification::centredRight);
    }

    // Section divider
    g.setColour (Theme::PanelLine);
    g.drawLine (frame.getX() + 16.0f, 232.0f, frame.getRight() - 16.0f, 232.0f, 1.0f);

    // Tilt arrows (DARK <- knob -> BRIGHT)
    {
        const float cx = 157.0f;
        const float cy = 318.0f;
        const float r  = 60.0f;
        g.setColour (Theme::TextDim);

        juce::Path arrL;
        arrL.startNewSubPath (cx - r * 0.65f, cy + r * 0.40f);
        arrL.quadraticTo (cx - r * 0.95f, cy + r * 0.65f, cx - r * 1.05f, cy + r * 0.95f);
        g.strokePath (arrL, juce::PathStrokeType (1.0f));

        juce::Path arrR;
        arrR.startNewSubPath (cx + r * 0.65f, cy + r * 0.40f);
        arrR.quadraticTo (cx + r * 0.95f, cy + r * 0.65f, cx + r * 1.05f, cy + r * 0.95f);
        g.strokePath (arrR, juce::PathStrokeType (1.0f));
    }

    // Footswitch alcove
    {
        auto alcove = juce::Rectangle<float> (455.0f, 258.0f, 120.0f, 110.0f);
        g.setColour (juce::Colour (0xff0a0f15));
        g.fillRoundedRectangle (alcove, 8.0f);
        g.setColour (Theme::PanelLine);
        g.drawRoundedRectangle (alcove, 8.0f, 1.0f);
    }

    // ── "made by SOLARvst" signature - bottom-right corner, larger ──
    {
        const juce::Font scriptFont ("Segoe Script", 19.0f, juce::Font::italic);
        const juce::Font solarMid   ("Impact",       18.0f, juce::Font::plain);

        const int w1 = scriptFont.getStringWidth ("made by ");
        const int w2 = solarMid  .getStringWidth ("SOLAR");
        const int w3 = scriptFont.getStringWidth ("vst");
        const int totalW = w1 + w2 + w3;

        // Anchor right edge near the inner frame edge
        const int rightX = (int) frame.getRight() - 14;
        const int yLine  = (int) frame.getBottom() - 32;
        const int rowH   = 26;

        int x = rightX - totalW;

        // "made by "
        g.setColour (Theme::Accent.withAlpha (0.85f));
        g.setFont (scriptFont);
        g.drawText ("made by ",
                    juce::Rectangle<int> (x, yLine, w1 + 6, rowH),
                    juce::Justification::centredLeft);
        x += w1;

        // "SOLAR"
        g.setColour (Theme::TextMain);
        g.setFont (solarMid);
        g.drawText ("SOLAR",
                    juce::Rectangle<int> (x, yLine, w2 + 4, rowH),
                    juce::Justification::centredLeft);
        x += w2;

        // "vst"
        g.setColour (Theme::Accent.withAlpha (0.85f));
        g.setFont (scriptFont);
        g.drawText ("vst",
                    juce::Rectangle<int> (x, yLine, w3 + 6, rowH),
                    juce::Justification::centredLeft);
    }
}

void SolarDriveEditor::resized()
{
    // ── Top row: Input | VU dome | Output ──
    const int knobSize = 100;

    inputKnob .setBounds ( 32, 65, knobSize, knobSize);
    outputKnob.setBounds (524, 65, knobSize, knobSize);

    inputLabel .setBounds (inputKnob.getX(),  inputKnob.getBottom() + 2, knobSize, 14);
    outputLabel.setBounds (outputKnob.getX(), outputKnob.getBottom() + 2, knobSize, 14);

    // Console meter centred on top (slim horizontal LED bar)
    consoleMeter.setBounds (170, 70, 316, 70);

    // ── Mid row: BOOST and HARD/SOFT toggles ──
    boostToggle.setBounds (170, 192, 70, 22);
    hardToggle .setBounds (415, 192, 70, 22);

    boostLabel.setBounds (170, 175, 70, 14);
    hardLabel .setBounds (415, 175, 70, 14);
    softLabel .setBounds (415, 215, 70, 14);

    // ── Bottom row: Tilt | Drive | Bypass ──
    tiltKnob  .setBounds ( 95, 248, 124, 124);
    driveKnob .setBounds (260, 240, 140, 140);

    tiltLabel .setBounds ( 95, tiltKnob.getBottom()  + 2, 124, 14);
    driveLabel.setBounds (260, driveKnob.getBottom() + 2, 140, 16);

    tiltDarkLabel  .setBounds ( 60, 388, 40, 12);
    tiltBrightLabel.setBounds (215, 388, 50, 12);

    // Bypass footswitch in alcove (right column)
    bypassFootswitch.setBounds (475, 268, 80, 80);
    bypassLabel    .setBounds (455, 350, 120, 14);
    // Brand text - centred along the bottom of the window
    // brandLabel position handled in paint()

}
