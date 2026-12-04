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
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const bool enabled = slider.isEnabled();
        const auto activeAccent = enabled ? accent : palette::textMuted;

        // Track background arc
        const float arcRadius = radius - 2.5f;
        juce::Path bgArc;
        bgArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff272e3b));
        g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active value arc
        if (sliderPos > 0.001f)
        {
            juce::Path valArc;
            valArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
            g.setColour(activeAccent);
            g.strokePath(valArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Machined knob cap
        const float capR = radius * 0.72f;
        const juce::ColourGradient capGrad(
            juce::Colour(0xff343c4b), centre.x, centre.y - capR,
            juce::Colour(0xff191d25), centre.x, centre.y + capR, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

        g.setColour(juce::Colour(0xff454f62).withAlpha(0.75f));
        g.drawEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // Pointer notch
        juce::Path pointer;
        const float ptrLen = capR * 0.68f;
        pointer.addRoundedRectangle(-1.4f, -capR + 3.0f, 2.8f, ptrLen, 1.2f);
        g.setColour(enabled ? palette::textPrimary : palette::textMuted);
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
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
