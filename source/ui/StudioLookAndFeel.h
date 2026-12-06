#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace openrig::ui {

namespace palette {
    inline const juce::Colour bgDark        { 0xff111318 };
    inline const juce::Colour bgPanel       { 0xff191d25 };
    inline const juce::Colour bgHeader      { 0xff202632 };
    inline const juce::Colour borderSubtle  { 0xff2e3646 };
    inline const juce::Colour textPrimary   { 0xffeef2f7 };
    inline const juce::Colour textSecondary { 0xff9aa5b8 };
    inline const juce::Colour textMuted     { 0xff657085 };

    inline const juce::Colour accentAmber   { 0xfff59e0b };
    inline const juce::Colour accentOrange  { 0xfff97316 };
    inline const juce::Colour accentEmerald { 0xff10b981 };
    inline const juce::Colour accentCyan    { 0xff06b6d4 };
    inline const juce::Colour accentViolet  { 0xff8b5cf6 };
    inline const juce::Colour accentBlue    { 0xff3b82f6 };
    inline const juce::Colour accentRed     { 0xffef4444 };
}

class StudioLookAndFeel final : public juce::LookAndFeel_V4 {
public:
    StudioLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId, palette::bgDark);
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff141820));
        setColour(juce::ComboBox::textColourId, palette::textPrimary);
        setColour(juce::ComboBox::outlineColourId, palette::borderSubtle);
        setColour(juce::ComboBox::arrowColourId, palette::textSecondary);
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff181c24));
        setColour(juce::PopupMenu::textColourId, palette::textPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, palette::accentAmber.withAlpha(0.25f));
        setColour(juce::PopupMenu::highlightedTextColourId, palette::textPrimary);
        setColour(juce::TextButton::buttonColourId, juce::Colour(0xff232a36));
        setColour(juce::TextButton::buttonOnColourId, palette::accentAmber);
        setColour(juce::TextButton::textColourOffId, palette::textPrimary);
        setColour(juce::TextButton::textColourOnId, juce::Colour(0xff111318));
        setColour(juce::Label::textColourId, palette::textPrimary);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(2.0f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        if (radius <= 6.0f)
            return;

        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const bool enabled = slider.isEnabled();
        const auto activeAccent = enabled ? accent : palette::textMuted;

        const float tickOuterR  = radius - 1.0f;
        const float tickInnerR  = radius * 0.77f;
        const float knurlOuterR = radius * 0.73f;
        const float knurlInnerR = knurlOuterR - std::max(1.3f, radius * 0.042f);
        const float faceR       = radius * 0.61f;
        const float glowRingR   = faceR * 0.77f;

        // 1. Outer radial tick ring (dark tinted unlit ticks + lit sweep up to sliderPos)
        const int numTicks = (radius >= 40.0f) ? 41 : ((radius >= 27.0f) ? 33 : 27);
        const float tickW = std::clamp(radius * 0.046f, 1.3f, 2.4f);
        const auto unlitTickCol = juce::Colour(0xff14181f).interpolatedWith(activeAccent, 0.22f);

        for (int i = 0; i < numTicks; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const float sinA = std::sin(a);
            const float cosA = std::cos(a);

            const bool isLit = (t <= sliderPos + 0.002f) && (sliderPos > 0.001f);
            g.setColour(isLit ? activeAccent.withAlpha(0.72f) : unlitTickCol);

            juce::Path tick;
            tick.addLineSegment({ centre.x + sinA * tickInnerR, centre.y - cosA * tickInnerR,
                                  centre.x + sinA * tickOuterR, centre.y - cosA * tickOuterR }, tickW);
            g.strokePath(tick, juce::PathStrokeType(tickW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Subtle outer drop shadow under the knurled skirt
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillEllipse(centre.x - knurlOuterR, centre.y - knurlOuterR + 1.5f, knurlOuterR * 2.0f, knurlOuterR * 2.0f);

        // 2. Knurled / scalloped metallic skirt (rotates physically with angle)
        constexpr int numFlutes = 24;
        constexpr float twoPi = 6.28318530718f;
        juce::Path knurl;
        for (int i = 0; i < numFlutes; ++i)
        {
            const float a0 = angle + (static_cast<float>(i) / static_cast<float>(numFlutes)) * twoPi;
            const float aMid = a0 + (0.5f / static_cast<float>(numFlutes)) * twoPi;
            const float a1 = a0 + (1.0f / static_cast<float>(numFlutes)) * twoPi;

            const float p0x = centre.x + std::sin(a0) * knurlOuterR;
            const float p0y = centre.y - std::cos(a0) * knurlOuterR;
            const float pmx = centre.x + std::sin(aMid) * knurlInnerR;
            const float pmy = centre.y - std::cos(aMid) * knurlInnerR;
            const float p1x = centre.x + std::sin(a1) * knurlOuterR;
            const float p1y = centre.y - std::cos(a1) * knurlOuterR;

            if (i == 0)
                knurl.startNewSubPath(p0x, p0y);
            knurl.quadraticTo(pmx, pmy, p1x, p1y);
        }
        knurl.closeSubPath();

        const juce::ColourGradient skirtGrad(
            juce::Colour(0xff424a59), centre.x, centre.y - knurlOuterR,
            juce::Colour(0xff161a22), centre.x, centre.y + knurlOuterR, false);
        g.setGradientFill(skirtGrad);
        g.fillPath(knurl);

        g.setColour(juce::Colour(0xff5b6578).withAlpha(0.45f));
        g.strokePath(knurl, juce::PathStrokeType(0.9f));

        // Inner machined bezel ring
        g.setColour(juce::Colour(0xff2c3340));
        g.drawEllipse(centre.x - faceR - 1.0f, centre.y - faceR - 1.0f, (faceR + 1.0f) * 2.0f, (faceR + 1.0f) * 2.0f, 1.1f);

        // 3. Dark matte knob face
        const juce::ColourGradient faceGrad(
            juce::Colour(0xff171b22), centre.x, centre.y - faceR,
            juce::Colour(0xff0b0d12), centre.x, centre.y + faceR, false);
        g.setGradientFill(faceGrad);
        g.fillEllipse(centre.x - faceR, centre.y - faceR, faceR * 2.0f, faceR * 2.0f);

        // 4. Full 360-degree glowing accent ring inside the knob face
        const float ringStroke = std::clamp(radius * 0.056f, 1.7f, 3.0f);
        g.setColour(activeAccent.withAlpha(0.22f));
        g.drawEllipse(centre.x - glowRingR, centre.y - glowRingR, glowRingR * 2.0f, glowRingR * 2.0f, ringStroke * 2.2f);
        g.setColour(activeAccent);
        g.drawEllipse(centre.x - glowRingR, centre.y - glowRingR, glowRingR * 2.0f, glowRingR * 2.0f, ringStroke);

        // 5. Aligned radial pointer: from inner glowing ring to face edge + bright outer tick
        const float ptrSin = std::sin(angle);
        const float ptrCos = std::cos(angle);
        const float ptrW   = std::max(ringStroke * 1.05f, tickW * 1.15f);

        // Inner pointer bar (glowing ring -> knob face edge)
        g.setColour(activeAccent);
        g.drawLine(centre.x + ptrSin * glowRingR, centre.y - ptrCos * glowRingR,
                   centre.x + ptrSin * (faceR + 0.5f), centre.y - ptrCos * (faceR + 0.5f), ptrW);

        // Outer pointer tick (glowing accent across the outer tick ring)
        g.setColour(activeAccent.withAlpha(0.32f));
        juce::Path outerPtrHalo;
        outerPtrHalo.addLineSegment({ centre.x + ptrSin * (tickInnerR - 0.5f), centre.y - ptrCos * (tickInnerR - 0.5f),
                                      centre.x + ptrSin * (tickOuterR + 0.5f), centre.y - ptrCos * (tickOuterR + 0.5f) }, ptrW * 1.9f);
        g.strokePath(outerPtrHalo, juce::PathStrokeType(ptrW * 1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(activeAccent.brighter(0.15f));
        juce::Path outerPtr;
        outerPtr.addLineSegment({ centre.x + ptrSin * (tickInnerR - 0.5f), centre.y - ptrCos * (tickInnerR - 0.5f),
                                  centre.x + ptrSin * (tickOuterR + 0.5f), centre.y - ptrCos * (tickOuterR + 0.5f) }, ptrW);
        g.strokePath(outerPtr, juce::PathStrokeType(ptrW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool,
                      int, int, int, int, juce::ComboBox& box) override
    {
        const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
        g.setColour(juce::Colour(0xff141820));
        g.fillRoundedRectangle(bounds, 5.0f);
        g.setColour(box.hasKeyboardFocus(true) ? palette::accentAmber : palette::borderSubtle);
        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

        // Chevron arrow
        juce::Path arrow;
        const float cx = static_cast<float>(width) - 13.0f;
        const float cy = static_cast<float>(height) * 0.5f;
        arrow.startNewSubPath(cx - 4.0f, cy - 2.0f);
        arrow.lineTo(cx, cy + 2.5f);
        arrow.lineTo(cx + 4.0f, cy - 2.0f);
        g.setColour(palette::textSecondary);
        g.strokePath(arrow, juce::PathStrokeType(1.6f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
        auto col = backgroundColour;
        if (shouldDrawButtonAsDown)
            col = col.brighter(0.15f);
        else if (shouldDrawButtonAsHighlighted)
            col = col.brighter(0.08f);

        g.setColour(col);
        g.fillRoundedRectangle(bounds, 5.0f);
        g.setColour(button.getToggleState() ? col.brighter(0.25f) : palette::borderSubtle);
        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
    }
};

} // namespace openrig::ui
