#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include "RoverLookAndFeel.h"

namespace SolarDrive
{
    /** Classic analog console-style horizontal LED meter.
        Inspired by SSL / Neve / API master section bar meters:
        an inset dark window with numbered dB scale on top, tick marks,
        and a row of green → yellow → red LED segments that respond to
        the live signal level. Includes a smoothed peak-hold indicator.   */
    class ConsoleMeter : public juce::Component,
                         private juce::Timer
    {
    public:
        explicit ConsoleMeter (SolarDriveProcessor& p) : processor (p)
        {
            startTimerHz (40);
        }

        ~ConsoleMeter() override = default;

        void paint (juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced (2.0f);

            // ── Outer chrome bezel ─────────────────────────────────────────
            {
                juce::ColourGradient grad (juce::Colour (0xff2c3340), b.getCentreX(), b.getY(),
                                           juce::Colour (0xff0a0d12), b.getCentreX(), b.getBottom(), false);
                g.setGradientFill (grad);
                g.fillRoundedRectangle (b, 6.0f);
            }
            g.setColour (juce::Colour (0xff070a10));
            g.drawRoundedRectangle (b, 6.0f, 1.0f);

            // ── Inset window (the "glass" the LEDs sit behind) ─────────────
            const float padX = 12.0f;
            const float padTop = 18.0f;
            const float padBot = 8.0f;
            auto window = juce::Rectangle<float> (b.getX() + padX, b.getY() + padTop,
                                                  b.getWidth() - padX * 2.0f,
                                                  b.getHeight() - padTop - padBot);

            {
                juce::ColourGradient inset (juce::Colour (0xff05080c), window.getCentreX(), window.getY(),
                                            juce::Colour (0xff0a0f15), window.getCentreX(), window.getBottom(), false);
                g.setGradientFill (inset);
                g.fillRoundedRectangle (window, 3.0f);
            }
            g.setColour (juce::Colour (0xff000000).withAlpha (0.7f));
            g.drawRoundedRectangle (window, 3.0f, 1.2f);

            // ── dB scale on top + tick marks ───────────────────────────────
            // mapping: 0..1 along the meter = -40..+3 dB
            struct Mark { const char* label; float t; bool red; };
            const Mark marks[] = {
                { "-40", 0.00f, false },
                { "-30", 0.18f, false },
                { "-20", 0.34f, false },
                { "-10", 0.55f, false },
                {  "-7", 0.65f, false },
                {  "-5", 0.72f, false },
                {  "-3", 0.79f, false },
                {   "0", 0.86f, true  },
                {  "+3", 1.00f, true  }
            };

            const float labelY = b.getY() + 2.0f;

            // Numbers
            g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(), 9.0f, juce::Font::bold));
            for (const auto& m : marks)
            {
                const float cx = window.getX() + window.getWidth() * m.t;
                g.setColour (m.red ? juce::Colour (0xffe43a3a) : juce::Colour (0xffd0d8e2));
                g.drawText (m.label,
                            juce::Rectangle<float> (24.0f, 12.0f).withCentre ({ cx, labelY + 5.0f }),
                            juce::Justification::centred);
            }

            // Tick marks (between top numbers and the LED window)
            const float tickTop = labelY + 12.0f;
            const float tickBot = window.getY() - 1.0f;
            for (const auto& m : marks)
            {
                const float cx = window.getX() + window.getWidth() * m.t;
                g.setColour (m.red ? juce::Colour (0xffe43a3a) : juce::Colour (0xff9aa6b6));
                g.drawLine (cx, tickTop, cx, tickBot, 1.2f);
            }
            // Minor sub-ticks
            for (int i = 0; i < 22; ++i)
            {
                const float t = (float) i / 21.0f;
                const float cx = window.getX() + window.getWidth() * t;
                g.setColour (juce::Colour (0xff556070));
                g.drawLine (cx, tickBot - 3.0f, cx, tickBot, 0.6f);
            }

            // ── LED segments inside the window ─────────────────────────────
            const int   numSegs = 36;
            const float segGap  = 1.6f;
            const float segW    = (window.getWidth() - segGap * (numSegs + 1)) / (float) numSegs;
            const float segH    = window.getHeight() - 4.0f;
            const float segY    = window.getY() + 2.0f;

            const float level = juce::jlimit (0.0f, 1.0f, displayedLevel);
            const float peak  = juce::jlimit (0.0f, 1.0f, peakHold);

            const int litCount  = juce::roundToInt (level * (float) numSegs);
            const int peakIndex = juce::roundToInt (peak  * (float) numSegs) - 1;

            for (int i = 0; i < numSegs; ++i)
            {
                const float x = window.getX() + segGap + (segW + segGap) * (float) i;
                auto seg = juce::Rectangle<float> (x, segY, segW, segH);

                const float t = (float) i / (float) (numSegs - 1);

                // Colour zone for THIS segment
                juce::Colour onCol;
                if      (t < 0.55f) onCol = juce::Colour (0xff32d27a);  // green
                else if (t < 0.86f) onCol = juce::Colour (0xfff2c84a);  // yellow
                else                onCol = juce::Colour (0xffe43a3a);  // red

                const bool isLit  = (i < litCount);
                const bool isPeak = (i == peakIndex);

                if (isLit)
                {
                    // Glow halo
                    g.setColour (onCol.withAlpha (0.35f));
                    g.fillRect (seg.expanded (0.0f, 1.0f));
                    // Bright core
                    g.setColour (onCol);
                    g.fillRect (seg);
                    // Top highlight
                    g.setColour (juce::Colours::white.withAlpha (0.15f));
                    g.fillRect (seg.removeFromTop (segH * 0.35f));
                }
                else
                {
                    // Dim background (faint trace of the colour)
                    g.setColour (onCol.withAlpha (0.10f));
                    g.fillRect (seg);
                }

                // Peak hold marker (bright single segment)
                if (isPeak && peak > 0.02f)
                {
                    g.setColour (onCol.brighter (0.4f));
                    g.fillRect (seg);
                    g.setColour (juce::Colours::white.withAlpha (0.55f));
                    g.fillRect (seg.removeFromTop (segH * 0.4f));
                }
            }
        }

    private:
        void timerCallback() override
        {
            const float raw = processor.getVuLevel();
            const float db  = juce::Decibels::gainToDecibels (raw, -60.0f);
            const float scaled = juce::jlimit (0.0f, 1.0f, (db + 40.0f) / 43.0f);

            // Smooth bar
            const float coeff = (scaled > displayedLevel) ? 0.55f : 0.18f;
            displayedLevel += coeff * (scaled - displayedLevel);

            // Peak hold logic
            if (scaled >= peakHold)
            {
                peakHold     = scaled;
                peakHoldTicks = peakHoldFrames;
            }
            else if (peakHoldTicks > 0)
            {
                --peakHoldTicks;
            }
            else
            {
                peakHold = juce::jmax (0.0f, peakHold - 0.012f);
            }

            repaint();
        }

        SolarDriveProcessor& processor;
        float displayedLevel { 0.0f };
        float peakHold       { 0.0f };
        int   peakHoldTicks  { 0 };
        const int peakHoldFrames { 28 };  // ~0.7s at 40Hz

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConsoleMeter)
    };
}
