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
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(1.5f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        if (radius <= 6.0f)
            return;

        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const bool enabled = slider.isEnabled();
        const auto activeAccent = enabled ? accent : palette::textMuted;

        // Compute illumination intensity (0.0 = barely illuminated, 1.0 = full bright glow):
        // - For bipolar dB knobs spanning 0.0 dB (e.g. -24..+12 dB, -12..+18 dB):
        //   at <= 0.0 dB intensity is 0.0 (barely illuminated), ramping smoothly to 1.0 at max +dB.
        // - For unipolar knobs (0..10, 0..100%, Hz, ms, Gate):
        //   ramps smoothly with sliderPos (0.0 -> 1.0).
        float intensity = sliderPos;
        const double minVal = slider.getMinimum();
        const double maxVal = slider.getMaximum();
        if (minVal < 0.0 && maxVal > 0.0)
        {
            const double val = slider.getValue();
            intensity = (val <= 0.0)
                ? 0.0f
                : static_cast<float>(std::clamp(val / maxVal, 0.0, 1.0));
        }
        if (!enabled)
            intensity = 0.0f;

        const float ringAlpha    = 0.22f + 0.78f * intensity;
        const float haloAlpha    = 0.04f + 0.34f * intensity;
        const float litTickAlpha = 0.24f + 0.76f * intensity;
        const float ptrAlpha     = 0.38f + 0.62f * intensity;
        const auto glowCol       = activeAccent.brighter(0.28f * intensity);

        const float tickOuterR  = radius - 0.75f;
        const float tickInnerR  = radius * 0.78f;
        const float tickLen     = tickOuterR - tickInnerR;
        const float knurlOuterR = radius * 0.72f;
        const float knurlInnerR = knurlOuterR - std::max(1.4f, radius * 0.044f);
        const float bezelR      = radius * 0.625f;
        const float faceR       = radius * 0.595f;
        const float glowRingR   = faceR * 0.78f;

        // 1. Crisp, well-spaced outer radial tick ring (exact vector pill shapes, zero double-stroke bloat)
        const int numTicks = (radius >= 42.0f) ? 31 : ((radius >= 28.0f) ? 25 : 21);
        const float tickW  = std::clamp(radius * 0.040f, 1.25f, 2.0f);
        const auto unlitTickCol = juce::Colour(0xff141820).interpolatedWith(activeAccent, 0.12f + 0.12f * intensity);

        juce::Path baseTick;
        baseTick.addRoundedRectangle(-tickW * 0.5f, -tickOuterR, tickW, tickLen, tickW * 0.5f);

        for (int i = 0; i < numTicks; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);

            const bool isLit = (t <= sliderPos + 0.002f) && (sliderPos > 0.001f);
            g.setColour(isLit ? glowCol.withAlpha(litTickAlpha) : unlitTickCol);
            g.fillPath(baseTick, juce::AffineTransform::rotation(a).translated(centre.x, centre.y));
        }

        // Subtle outer drop shadow under the knurled skirt
        g.setColour(juce::Colours::black.withAlpha(0.58f));
        g.fillEllipse(centre.x - knurlOuterR, centre.y - knurlOuterR + 1.4f, knurlOuterR * 2.0f, knurlOuterR * 2.0f);

        // 2. High-detail scalloped knurled metallic skirt (24 CNC-machined flutes rotating with angle)
        constexpr int numFlutes = 24;
        constexpr float twoPi = 6.28318530718f;
        juce::Path knurl;
        for (int i = 0; i < numFlutes; ++i)
        {
            const float step = twoPi / static_cast<float>(numFlutes);
            const float a0   = angle + static_cast<float>(i) * step;
            const float a1   = a0 + step * 0.28f;
            const float aMid = a0 + step * 0.50f;
            const float a2   = a0 + step * 0.72f;
            const float a3   = a0 + step;

            const auto pt = [&](float ang, float r) -> juce::Point<float> {
                return { centre.x + std::sin(ang) * r, centre.y - std::cos(ang) * r };
            };

            const auto p0 = pt(a0, knurlOuterR);
            const auto p1 = pt(a1, knurlOuterR);
            const auto pm = pt(aMid, knurlInnerR);
            const auto p2 = pt(a2, knurlOuterR);
            const auto p3 = pt(a3, knurlOuterR);

            if (i == 0)
                knurl.startNewSubPath(p0);
            knurl.lineTo(p1);
            knurl.quadraticTo(pm, p2);
            knurl.lineTo(p3);
        }
        knurl.closeSubPath();

        const juce::ColourGradient skirtGrad(
            juce::Colour(0xff4a5363), centre.x, centre.y - knurlOuterR,
            juce::Colour(0xff141820), centre.x, centre.y + knurlOuterR, false);
        g.setGradientFill(skirtGrad);
        g.fillPath(knurl);

        // Crisp metallic rim highlight along the knurl profile
        const juce::ColourGradient rimGrad(
            juce::Colour(0xff788399).withAlpha(0.65f), centre.x, centre.y - knurlOuterR,
            juce::Colour(0xff232936).withAlpha(0.50f), centre.x, centre.y + knurlOuterR, false);
        g.setGradientFill(rimGrad);
        g.strokePath(knurl, juce::PathStrokeType(0.85f));

        // Machined chamfer ring separating skirt and matte face
        const juce::ColourGradient bezelGrad(
            juce::Colour(0xff525c6e), centre.x, centre.y - bezelR,
            juce::Colour(0xff1a1f28), centre.x, centre.y + bezelR, false);
        g.setGradientFill(bezelGrad);
        g.fillEllipse(centre.x - bezelR, centre.y - bezelR, bezelR * 2.0f, bezelR * 2.0f);

        // 3. Deep matte black knob face with subtle radial sheen
        const juce::ColourGradient faceGrad(
            juce::Colour(0xff1a1e26), centre.x - faceR * 0.25f, centre.y - faceR * 0.75f,
            juce::Colour(0xff090b0f), centre.x, centre.y + faceR, true);
        g.setGradientFill(faceGrad);
        g.fillEllipse(centre.x - faceR, centre.y - faceR, faceR * 2.0f, faceR * 2.0f);

        // 4. Full 360-degree glowing accent ring inside the knob face (brightness scales with dB / level)
        const float ringStroke = std::clamp(radius * 0.056f, 1.6f, 2.8f);
        g.setColour(glowCol.withAlpha(haloAlpha));
        g.drawEllipse(centre.x - glowRingR, centre.y - glowRingR, glowRingR * 2.0f, glowRingR * 2.0f, ringStroke * 2.3f);
        g.setColour(glowCol.withAlpha(ringAlpha));
        g.drawEllipse(centre.x - glowRingR, centre.y - glowRingR, glowRingR * 2.0f, glowRingR * 2.0f, ringStroke);

        // 5. Crisp radial pointer: inner bar from glowing ring to face edge + glowing outer pointer tick
        const float ptrW = std::max(ringStroke * 1.05f, tickW * 1.25f);
        const auto rotToAngle = juce::AffineTransform::rotation(angle).translated(centre.x, centre.y);

        // Inner pointer bar (connects seamlessly to the 360-degree ring out to the face edge)
        juce::Path innerPtr;
        innerPtr.addRoundedRectangle(-ptrW * 0.5f, -(faceR + 0.6f), ptrW, (faceR + 0.6f) - glowRingR + ringStroke * 0.35f, ptrW * 0.35f);
        g.setColour(glowCol.withAlpha(ptrAlpha));
        g.fillPath(innerPtr, rotToAngle);

        // Outer glowing pointer tick (exact pill geometry aligned directly with inner pointer)
        juce::Path outerPtrHalo;
        outerPtrHalo.addRoundedRectangle(-ptrW * 0.85f, -(tickOuterR + 0.6f), ptrW * 1.7f, tickLen + 1.2f, ptrW * 0.85f);
        g.setColour(glowCol.withAlpha(haloAlpha * 0.9f));
        g.fillPath(outerPtrHalo, rotToAngle);

        juce::Path outerPtr;
        outerPtr.addRoundedRectangle(-ptrW * 0.5f, -(tickOuterR + 0.4f), ptrW, tickLen + 0.8f, ptrW * 0.5f);
        g.setColour(glowCol.withAlpha(ptrAlpha));
        g.fillPath(outerPtr, rotToAngle);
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
