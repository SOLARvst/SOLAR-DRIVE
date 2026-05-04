#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace SolarDrive
{
    namespace Theme
    {
        // ── Futuristic palette ─────────────────────────────────────────────
        const juce::Colour BgTop      { 0xff0b1018 };  // deep navy black
        const juce::Colour BgBottom   { 0xff05080c };  // near black
        const juce::Colour PanelLine  { 0xff1f2a3a };  // panel separator
        const juce::Colour FrameEdge  { 0xff2d3b50 };  // chassis edge

        const juce::Colour Accent     { 0xff00e5ff };  // cyan / electric blue
        const juce::Colour AccentDim  { 0xff007a8f };  // dim cyan
        const juce::Colour AccentGlow { 0x6600e5ff };  // cyan glow alpha
        const juce::Colour Magenta    { 0xffff2f8f };  // magenta accent
        const juce::Colour Amber      { 0xffffb74a };  // VU needle amber

        const juce::Colour TextMain   { 0xffe8f4ff };  // bright text
        const juce::Colour TextDim    { 0xff7a8a9d };  // dim label
        const juce::Colour KnobTop    { 0xff1c2632 };  // knob body top
        const juce::Colour KnobBot    { 0xff05080c };  // knob body bottom
    }

    /** Futuristic rotary: dark glass body with a cyan glowing arc indicator. */
    class RoverLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        RoverLookAndFeel()
        {
            setColour (juce::Slider::rotarySliderFillColourId,    Theme::Accent);
            setColour (juce::Slider::rotarySliderOutlineColourId, Theme::PanelLine);
            setColour (juce::Slider::thumbColourId,               Theme::Accent);
            setColour (juce::Label::textColourId,                 Theme::TextMain);
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float startAngle, float endAngle,
                               juce::Slider&) override
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
            const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
            auto circle = juce::Rectangle<float> (diameter, diameter).withCentre (bounds.getCentre());
            const auto centre = circle.getCentre();

            const float outerR = diameter * 0.50f;
            const float arcR   = diameter * 0.44f;
            const float bodyR  = diameter * 0.34f;
            const float angle  = startAngle + sliderPos * (endAngle - startAngle);

            // Outer dark ring (frame)
            g.setColour (Theme::FrameEdge);
            g.drawEllipse (circle.reduced (1.0f), 1.2f);

            // Background arc track
            {
                juce::Path track;
                track.addCentredArc (centre.x, centre.y, arcR, arcR,
                                     0.0f, startAngle, endAngle, true);
                g.setColour (juce::Colour (0xff111923));
                g.strokePath (track, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved,
                                                           juce::PathStrokeType::rounded));
            }

            // Active arc - cyan glow (drawn twice for soft glow)
            {
                juce::Path arc;
                arc.addCentredArc (centre.x, centre.y, arcR, arcR,
                                   0.0f, startAngle, angle, true);
                g.setColour (Theme::AccentGlow);
                g.strokePath (arc, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));
                g.setColour (Theme::Accent);
                g.strokePath (arc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));
            }

            // Knob body (dark glass)
            {
                juce::ColourGradient grad (Theme::KnobTop, centre.x, circle.getY(),
                                           Theme::KnobBot, centre.x, circle.getBottom(), false);
                g.setGradientFill (grad);
                g.fillEllipse (juce::Rectangle<float> (bodyR * 2.0f, bodyR * 2.0f).withCentre (centre));
            }

            // Inner edge highlight
            g.setColour (juce::Colours::white.withAlpha (0.05f));
            g.drawEllipse (juce::Rectangle<float> (bodyR * 2.0f, bodyR * 2.0f).withCentre (centre), 1.0f);

            // Top glossy highlight
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.fillEllipse (juce::Rectangle<float> (bodyR * 1.4f, bodyR * 0.55f)
                              .withCentre ({ centre.x, centre.y - bodyR * 0.45f }));

            // Indicator (glowing line from centre toward arc)
            const auto p1 = centre.getPointOnCircumference (bodyR * 0.20f, angle);
            const auto p2 = centre.getPointOnCircumference (bodyR * 0.95f, angle);

            // Glow halo
            g.setColour (Theme::AccentGlow);
            g.drawLine ({ p1, p2 }, 6.0f);
            // Bright core
            g.setColour (Theme::Accent);
            g.drawLine ({ p1, p2 }, 2.4f);

            // Centre cap
            g.setColour (juce::Colour (0xff0a0f15));
            g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (centre));
            g.setColour (Theme::AccentDim);
            g.drawEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (centre), 1.0f);

            (void) outerR;
        }

        juce::Font getLabelFont (juce::Label&) override
        {
            return juce::Font (juce::Font::getDefaultSansSerifFontName(), 14.0f, juce::Font::bold);
        }
    };

    /** Push-button toggle: dark hardware-style pad with a real LED indicator.
        LED is dim/dark when off, bright cyan with multi-layer glow when on.  */
    class RoverToggleLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                               bool /*highlighted*/, bool isDown) override
        {
            auto bounds = b.getLocalBounds().toFloat().reduced (3.0f);
            const float r = bounds.getHeight() * 0.32f;
            const bool on = b.getToggleState();

            // ── Pad body (always dark hardware look) ──────────────────────
            {
                juce::ColourGradient grad (juce::Colour (0xff1a2230), bounds.getCentreX(), bounds.getY(),
                                           juce::Colour (0xff05080c), bounds.getCentreX(), bounds.getBottom(), false);
                g.setGradientFill (grad);
                g.fillRoundedRectangle (bounds, r);
            }

            // Pressed: darken
            if (isDown)
            {
                g.setColour (juce::Colours::black.withAlpha (0.30f));
                g.fillRoundedRectangle (bounds, r);
            }

            // Border (slightly accentuated when ON)
            g.setColour (on ? Theme::AccentDim : Theme::FrameEdge);
            g.drawRoundedRectangle (bounds, r, on ? 1.2f : 1.0f);

            // Top inner highlight (gives a hardware "pad" look)
            {
                auto top = bounds.reduced (3.0f).withHeight (bounds.getHeight() * 0.35f);
                g.setColour (juce::Colours::white.withAlpha (0.06f));
                g.fillRoundedRectangle (top, r * 0.6f);
            }

            // ── LED indicator (centred) ───────────────────────────────────
            const float ledR  = bounds.getHeight() * 0.22f;
            const auto ledRect = juce::Rectangle<float> (ledR * 2.0f, ledR * 2.0f)
                                     .withCentre (bounds.getCentre());

            if (on)
            {
                // Outer glow halo (large, soft)
                g.setColour (Theme::Accent.withAlpha (0.25f));
                g.fillEllipse (ledRect.expanded (ledR * 1.6f));

                // Mid glow
                g.setColour (Theme::Accent.withAlpha (0.55f));
                g.fillEllipse (ledRect.expanded (ledR * 0.7f));

                // LED body - bright cyan
                juce::ColourGradient ledGrad (
                    juce::Colours::white,                ledRect.getCentreX(), ledRect.getY(),
                    Theme::Accent.darker (0.20f),        ledRect.getCentreX(), ledRect.getBottom(), false);
                g.setGradientFill (ledGrad);
                g.fillEllipse (ledRect);

                // Specular highlight
                g.setColour (juce::Colours::white.withAlpha (0.85f));
                g.fillEllipse (juce::Rectangle<float> (ledR * 0.7f, ledR * 0.5f)
                                  .withCentre ({ ledRect.getCentreX(),
                                                 ledRect.getCentreY() - ledR * 0.45f }));
            }
            else
            {
                // Off: dim recessed LED
                juce::ColourGradient offGrad (
                    juce::Colour (0xff10171f), ledRect.getCentreX(), ledRect.getY(),
                    juce::Colour (0xff05080c), ledRect.getCentreX(), ledRect.getBottom(), false);
                g.setGradientFill (offGrad);
                g.fillEllipse (ledRect);

                g.setColour (juce::Colour (0xff202a38));
                g.drawEllipse (ledRect, 0.8f);
            }
        }
    };

    /** Big stomp footswitch - circular cap with cyan ring when active. */
    class StompLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                               bool, bool shouldDrawAsDown) override
        {
            auto bounds = b.getLocalBounds().toFloat().reduced (4.0f);
            const float d = juce::jmin (bounds.getWidth(), bounds.getHeight());
            auto circle = juce::Rectangle<float> (d, d).withCentre (bounds.getCentre());
            const bool on = b.getToggleState();

            // Outer ring (chrome dark)
            juce::ColourGradient ring (juce::Colour (0xff2a3344), circle.getCentreX(), circle.getY(),
                                       juce::Colour (0xff080b11), circle.getCentreX(), circle.getBottom(), false);
            g.setGradientFill (ring);
            g.fillEllipse (circle);

            // Glow ring if ON (red)
            const juce::Colour ledRed     (0xffe43a3a);
            const juce::Colour ledRedGlow (0x66ff3a3a);

            if (on)
            {
                auto glow = circle.reduced (d * 0.06f);
                g.setColour (ledRedGlow);
                g.drawEllipse (glow, 4.0f);
                g.setColour (ledRed);
                g.drawEllipse (glow, 1.5f);
            }

            // Cap
            auto cap = circle.reduced (d * 0.18f);
            juce::ColourGradient capGrad (juce::Colour (0xff1a2230), cap.getCentreX(), cap.getY(),
                                          juce::Colour (0xff05080c), cap.getCentreX(), cap.getBottom(), false);
            g.setGradientFill (capGrad);
            g.fillEllipse (cap);

            if (shouldDrawAsDown)
            {
                g.setColour (juce::Colours::black.withAlpha (0.35f));
                g.fillEllipse (cap);
            }

            // Centre LED dot
            auto led = juce::Rectangle<float> (d * 0.18f, d * 0.18f).withCentre (cap.getCentre());
            if (on)
            {
                g.setColour (ledRedGlow);
                g.fillEllipse (led.expanded (d * 0.05f));
                g.setColour (ledRed);
            }
            else
            {
                g.setColour (juce::Colour (0xff2a3344));
            }
            g.fillEllipse (led);
        }
    };
}
