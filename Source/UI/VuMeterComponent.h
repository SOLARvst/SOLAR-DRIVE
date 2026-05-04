#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include "RoverLookAndFeel.h"

namespace SolarDrive
{
    /** Futuristic VU - no numeric scale, no tick marks.
        A glassy half-dome with a glowing cyan arc that fills with level,
        tipped with an amber needle. Brand mark in the centre.  */
    class VuMeterComponent : public juce::Component,
                             private juce::Timer
    {
    public:
        explicit VuMeterComponent (SolarDriveProcessor& p) : processor (p)
        {
            startTimerHz (30);
        }

        ~VuMeterComponent() override = default;

        void paint (juce::Graphics& g) override
        {
            auto bounds = getLocalBounds().toFloat().reduced (4.0f);
            const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight() * 2.0f);
            auto face = juce::Rectangle<float> (diameter, diameter)
                            .withCentre ({ bounds.getCentreX(), bounds.getBottom() - 8.0f });

            const auto centre = juce::Point<float> (face.getCentreX(), face.getBottom() - face.getHeight() * 0.05f);
            const float radiusOuter = face.getWidth() * 0.46f;
            const float radiusInner = face.getWidth() * 0.30f;

            const float startAngle = juce::degreesToRadians (-90.0f);
            const float endAngle   = juce::degreesToRadians ( 90.0f);

            // Half-dome glass background
            {
                juce::Path dome;
                dome.addCentredArc (centre.x, centre.y, radiusOuter + 6.0f, radiusOuter + 6.0f,
                                    0.0f, startAngle, endAngle, true);
                dome.lineTo (centre.x + radiusOuter + 6.0f, centre.y);
                dome.lineTo (centre.x - radiusOuter - 6.0f, centre.y);
                dome.closeSubPath();

                juce::ColourGradient grad (juce::Colour (0xff0d141e), centre.x, centre.y - radiusOuter,
                                           juce::Colour (0xff04070b), centre.x, centre.y, false);
                g.setGradientFill (grad);
                g.fillPath (dome);

                g.setColour (Theme::FrameEdge);
                g.strokePath (dome, juce::PathStrokeType (1.2f));
            }

            // Background arc track (no ticks, no numbers)
            {
                juce::Path track;
                track.addCentredArc (centre.x, centre.y,
                                     (radiusOuter + radiusInner) * 0.5f,
                                     (radiusOuter + radiusInner) * 0.5f,
                                     0.0f, startAngle, endAngle, true);
                g.setColour (juce::Colour (0xff0f1722));
                g.strokePath (track, juce::PathStrokeType (radiusOuter - radiusInner,
                                                           juce::PathStrokeType::curved,
                                                           juce::PathStrokeType::butt));
            }

            // Active level arc (cyan -> magenta when over the top)
            const float t = juce::jlimit (0.0f, 1.0f, displayedLevel);
            const float fillEnd = juce::jmap (t, startAngle, endAngle);

            {
                juce::Path arc;
                arc.addCentredArc (centre.x, centre.y,
                                   (radiusOuter + radiusInner) * 0.5f,
                                   (radiusOuter + radiusInner) * 0.5f,
                                   0.0f, startAngle, fillEnd, true);

                // Outer glow
                g.setColour (Theme::AccentGlow);
                g.strokePath (arc, juce::PathStrokeType (radiusOuter - radiusInner + 8.0f,
                                                         juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::butt));
                // Core fill - blends to magenta in red-zone
                const auto fillCol = (t > 0.85f) ? Theme::Magenta : Theme::Accent;
                g.setColour (fillCol);
                g.strokePath (arc, juce::PathStrokeType (radiusOuter - radiusInner,
                                                         juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::butt));
            }

            // Needle (amber, glowing)
            {
                const auto tip = centre.getPointOnCircumference (radiusOuter - 4.0f, fillEnd);
                // Glow
                g.setColour (juce::Colour (0x88ffb74a));
                g.drawLine ({ centre, tip }, 5.0f);
                // Core
                g.setColour (Theme::Amber);
                g.drawLine ({ centre, tip }, 2.0f);
            }

            // Pivot
            g.setColour (juce::Colour (0xff0a0f15));
            g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (centre));
            g.setColour (Theme::AccentDim);
            g.drawEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (centre), 1.0f);

            // Brand text near centre
            g.setColour (Theme::TextDim);
            g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(),
                                   diameter * 0.055f, juce::Font::plain));
            g.drawText ("VU",
                        juce::Rectangle<float> (60.0f, 18.0f)
                            .withCentre ({ centre.x, centre.y - radiusInner * 0.55f }),
                        juce::Justification::centred);

            g.setColour (Theme::Accent);
            g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(),
                                   diameter * 0.045f, juce::Font::bold));
            g.drawText ("ALMA",
                        juce::Rectangle<float> (80.0f, 14.0f)
                            .withCentre ({ centre.x, centre.y + 16.0f }),
                        juce::Justification::centred);
        }

    private:
        void timerCallback() override
        {
            const float raw = processor.getVuLevel();
            const float scaled = juce::jlimit (0.0f, 1.0f, std::sqrt (raw));
            displayedLevel += 0.30f * (scaled - displayedLevel);
            repaint();
        }

        SolarDriveProcessor& processor;
        float displayedLevel { 0.0f };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VuMeterComponent)
    };
}
