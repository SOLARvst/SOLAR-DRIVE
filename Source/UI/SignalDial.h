#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include "RoverLookAndFeel.h"

namespace SolarDrive
{
    /** Round level dial with tick marks and dB values that responds to the
        live audio level (uses the same vu source as the main meter).        */
    class SignalDial : public juce::Component,
                       private juce::Timer
    {
    public:
        explicit SignalDial (SolarDriveProcessor& p) : processor (p)
        {
            startTimerHz (30);
        }

        ~SignalDial() override = default;

        void paint (juce::Graphics& g) override
        {
            auto bounds = getLocalBounds().toFloat().reduced (2.0f);
            const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
            auto circle = juce::Rectangle<float> (diameter, diameter).withCentre (bounds.getCentre());
            const auto centre = circle.getCentre();

            const float outerR = diameter * 0.48f;
            const float innerR = diameter * 0.34f;
            const float startAngle = juce::degreesToRadians (-135.0f);
            const float endAngle   = juce::degreesToRadians ( 135.0f);

            // Background dark glass
            {
                juce::ColourGradient grad (juce::Colour (0xff0d141e), centre.x, circle.getY(),
                                           juce::Colour (0xff04070b), centre.x, circle.getBottom(), false);
                g.setGradientFill (grad);
                g.fillEllipse (circle);
            }
            g.setColour (Theme::FrameEdge);
            g.drawEllipse (circle, 1.0f);

            // ── Minor tick marks (lines) ──────────────────────────────────────
            const int totalTicks = 31;
            for (int i = 0; i < totalTicks; ++i)
            {
                const float t = (float) i / (float) (totalTicks - 1);
                const float a = juce::jmap (t, startAngle, endAngle);
                const auto p1 = centre.getPointOnCircumference (outerR,        a);
                const auto p2 = centre.getPointOnCircumference (outerR - 4.0f, a);
                g.setColour (Theme::PanelLine);
                g.drawLine ({ p1, p2 }, 0.6f);
            }

            // ── Major tick marks + dB labels ──────────────────────────────────
            struct Mark { float t; const char* label; bool red; };
            const Mark marks[] = {
                { 0.00f, "-40", false },
                { 0.25f, "-20", false },
                { 0.45f, "-10", false },
                { 0.60f,  "-6", false },
                { 0.72f,  "-3", false },
                { 0.85f,   "0", true  },
                { 1.00f,  "+3", true  }
            };

            for (const auto& m : marks)
            {
                const float a = juce::jmap (m.t, startAngle, endAngle);
                const auto p1 = centre.getPointOnCircumference (outerR,        a);
                const auto p2 = centre.getPointOnCircumference (outerR - 9.0f, a);
                g.setColour (m.red ? Theme::Magenta : Theme::Accent);
                g.drawLine ({ p1, p2 }, 1.6f);

                const auto labelPos = centre.getPointOnCircumference (outerR - 19.0f, a);
                g.setColour (m.red ? Theme::Magenta : Theme::TextDim);
                g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(),
                                       diameter * 0.085f, juce::Font::bold));
                g.drawText (m.label,
                            juce::Rectangle<float> (28.0f, 13.0f).withCentre (labelPos),
                            juce::Justification::centred);
            }

            // ── Active arc - responds to signal (cyan, magenta in red zone) ──
            const float t = juce::jlimit (0.0f, 1.0f, displayedLevel);
            const float arcEnd = juce::jmap (t, startAngle, endAngle);

            if (t > 0.001f)
            {
                juce::Path arc;
                arc.addCentredArc (centre.x, centre.y, innerR + 6.0f, innerR + 6.0f,
                                   0.0f, startAngle, arcEnd, true);
                // Outer glow
                g.setColour (Theme::AccentGlow);
                g.strokePath (arc, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));
                // Core
                g.setColour (t > 0.85f ? Theme::Magenta : Theme::Accent);
                g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));
            }

            // ── Needle (amber, glowing) ───────────────────────────────────────
            {
                const auto tip = centre.getPointOnCircumference (outerR - 12.0f, arcEnd);
                g.setColour (juce::Colour (0x88ffb74a));
                g.drawLine ({ centre, tip }, 4.0f);
                g.setColour (Theme::Amber);
                g.drawLine ({ centre, tip }, 1.6f);
            }

            // Centre pivot
            g.setColour (juce::Colour (0xff0a0f15));
            g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (centre));
            g.setColour (Theme::AccentDim);
            g.drawEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (centre), 1.0f);

            // dB unit label
            g.setColour (Theme::TextDim);
            g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(),
                                   diameter * 0.075f, juce::Font::plain));
            g.drawText ("dB",
                        juce::Rectangle<float> (40.0f, 14.0f)
                            .withCentre ({ centre.x, centre.y + innerR * 0.55f }),
                        juce::Justification::centred);
        }

    private:
        void timerCallback() override
        {
            const float raw = processor.getVuLevel();
            // Map linear amplitude -> dB -> 0..1 (where 0=−40dB, 1=+3dB)
            const float db = juce::Decibels::gainToDecibels (raw, -60.0f);
            const float scaled = juce::jlimit (0.0f, 1.0f, (db + 40.0f) / 43.0f);
            displayedLevel += 0.30f * (scaled - displayedLevel);
            repaint();
        }

        SolarDriveProcessor& processor;
        float displayedLevel { 0.0f };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SignalDial)
    };
}
