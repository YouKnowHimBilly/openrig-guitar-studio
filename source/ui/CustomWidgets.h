#pragma once

#include "StudioLookAndFeel.h"
#include "../dsp/ChromaticTuner.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace openrig::ui {

class PowerLedButton final : public juce::ToggleButton {
public:
    explicit PowerLedButton(juce::Colour ledAccent = palette::accentAmber)
        : accent(ledAccent)
    {
        setClickingTogglesState(true);
    }

    void paintButton(juce::Graphics& g, bool isHovered, bool) override
    {
        const auto bounds = getLocalBounds().toFloat();
        const float d = std::min(bounds.getWidth(), bounds.getHeight()) - 4.0f;
        const auto circle = juce::Rectangle<float>(d, d).withCentre(bounds.getCentre());

        const bool on = getToggleState();
        if (on)
        {
            g.setColour(accent.withAlpha(0.28f));
            g.fillEllipse(circle.expanded(2.5f));
            g.setColour(accent);
            g.fillEllipse(circle);
            g.setColour(juce::Colours::white.withAlpha(0.65f));
            g.fillEllipse(circle.reduced(d * 0.3f).translated(-d * 0.1f, -d * 0.1f));
        }
        else
        {
            g.setColour(isHovered ? juce::Colour(0xff3b4456) : juce::Colour(0xff252b37));
            g.fillEllipse(circle);
            g.setColour(palette::borderSubtle);
            g.drawEllipse(circle, 1.0f);
        }
    }

private:
    juce::Colour accent;
};

class KnobControl final : public juce::Component {
public:
    KnobControl(juce::AudioProcessorValueTreeState& apvts,
                const juce::String& paramId,
                const juce::String& labelText,
                juce::Colour accentColour,
                const juce::String& suffix = {})
        : unitSuffix(suffix)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setColour(juce::Slider::rotarySliderFillColourId, accentColour);
        slider.onValueChange = [this] { updateValueText(); };
        addAndMakeVisible(slider);

        titleLabel.setText(labelText, juce::dontSendNotification);
        titleLabel.setJustificationType(juce::Justification::centred);
        titleLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, palette::textSecondary);
        addAndMakeVisible(titleLabel);

        valueLabel.setJustificationType(juce::Justification::centred);
        valueLabel.setFont(juce::FontOptions(10.5f));
        valueLabel.setColour(juce::Label::textColourId, palette::textPrimary);
        addAndMakeVisible(valueLabel);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider);
        updateValueText();
    }

    void resized() override
    {
        auto area = getLocalBounds();
        titleLabel.setBounds(area.removeFromTop(14));
        valueLabel.setBounds(area.removeFromBottom(13));
        slider.setBounds(area);
    }

private:
    void updateValueText()
    {
        const double v = slider.getValue();
        juce::String txt;
        if (std::abs(v) >= 1000.0)
            txt = juce::String(v / 1000.0, 1) + "k";
        else if (std::abs(v) >= 100.0)
            txt = juce::String(juce::roundToInt(v));
        else
            txt = juce::String(v, 1);
        valueLabel.setText(txt + unitSuffix, juce::dontSendNotification);
    }

    juce::Slider slider;
    juce::Label titleLabel;
    juce::Label valueLabel;
    juce::String unitSuffix;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class LevelMeterBar final : public juce::Component {
public:
    explicit LevelMeterBar(const juce::String& labelText) : caption(labelText) {}

    void setLevel(float peakLinear) noexcept
    {
        const float db = juce::Decibels::gainToDecibels(peakLinear, -60.0f);
        levelNorm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto area = getLocalBounds().toFloat();
        auto labelArea = area.removeFromBottom(13.0f);
        g.setColour(palette::textMuted);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(caption, labelArea, juce::Justification::centred);

        area = area.reduced(2.0f, 1.0f);
        g.setColour(juce::Colour(0xff0d1015));
        g.fillRoundedRectangle(area, 3.0f);

        constexpr int kSegments = 14;
        const float gap = 1.5f;
        const float segH = (area.getHeight() - gap * (kSegments + 1)) / static_cast<float>(kSegments);
        const int lit = static_cast<int>(std::round(levelNorm * kSegments));

        for (int i = 0; i < kSegments; ++i)
        {
            const float y = area.getBottom() - gap - static_cast<float>(i + 1) * segH - static_cast<float>(i) * gap;
            const juce::Rectangle<float> seg(area.getX() + 2.0f, y, area.getWidth() - 4.0f, std::max(1.5f, segH));
            juce::Colour c = palette::accentEmerald;
            if (i >= kSegments - 2)
                c = palette::accentRed;
            else if (i >= kSegments - 5)
                c = palette::accentAmber;

            g.setColour(i < lit ? c : c.withAlpha(0.14f));
            g.fillRoundedRectangle(seg, 1.0f);
        }
    }

private:
    juce::String caption;
    float levelNorm = 0.0f;
};

class TunerWidget final : public juce::Component {
public:
    void setReading(const dsp::TunerReading& r)
    {
        reading = r;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff0d1016));
        g.fillRoundedRectangle(bounds, 6.0f);
        g.setColour(palette::borderSubtle);
        g.drawRoundedRectangle(bounds.reduced(0.5f), 6.0f, 1.0f);

        const bool inTune = reading.valid && std::abs(reading.cents) <= 5.0f;
        const auto noteCol = !reading.valid ? palette::textMuted : (inTune ? palette::accentEmerald : palette::accentAmber);

        // Note name on left
        auto left = bounds.withWidth(54.0f).reduced(4.0f);
        g.setColour(noteCol);
        g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
        g.drawText(reading.getNoteName(), left, juce::Justification::centred);

        // Tuning bar on right
        auto right = bounds.withTrimmedLeft(54.0f).reduced(6.0f, 5.0f);
        auto bar = right.removeFromTop(14.0f);

        g.setColour(juce::Colour(0xff1e2430));
        g.fillRoundedRectangle(bar, 3.0f);

        const float midX = bar.getCentreX();
        g.setColour(palette::textMuted);
        g.drawVerticalLine(static_cast<int>(midX), bar.getY() + 1.0f, bar.getBottom() - 1.0f);

        if (reading.valid)
        {
            const float norm = juce::jlimit(-1.0f, 1.0f, reading.cents / 50.0f);
            const float markerX = midX + norm * (bar.getWidth() * 0.46f);
            g.setColour(inTune ? palette::accentEmerald : palette::accentAmber);
            g.fillRoundedRectangle(markerX - 3.0f, bar.getY() + 2.0f, 6.0f, bar.getHeight() - 4.0f, 2.0f);
        }

        // Frequency / cents caption
        g.setColour(palette::textSecondary);
        g.setFont(juce::FontOptions(10.0f));
        juce::String sub = reading.valid
            ? (juce::String(reading.frequencyHz, 1) + " Hz  (" + (reading.cents >= 0.0f ? "+" : "") + juce::String(juce::roundToInt(reading.cents)) + "c)")
            : "TUNER READY";
        g.drawText(sub, right, juce::Justification::centred, false);
    }

private:
    dsp::TunerReading reading{};
};

class ModulePanel final : public juce::Component {
public:
    ModulePanel(const juce::String& titleText, juce::Colour accentColour)
        : title(titleText), accent(accentColour)
    {}

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        g.setColour(palette::bgPanel);
        g.fillRoundedRectangle(bounds, 8.0f);

        // Header strip
        auto header = bounds.withHeight(30.0f);
        g.setColour(palette::bgHeader);
        g.fillRoundedRectangle(header, 8.0f);
        g.fillRect(header.withTrimmedTop(16.0f));

        // Top accent bar
        g.setColour(accent);
        g.fillRoundedRectangle(bounds.getX() + 1.0f, bounds.getY() + 1.0f, bounds.getWidth() - 2.0f, 3.0f, 2.0f);

        // Border
        g.setColour(palette::borderSubtle);
        g.drawRoundedRectangle(bounds.reduced(0.5f), 8.0f, 1.0f);

        // Title
        g.setColour(palette::textPrimary);
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText(title, header.reduced(34.0f, 2.0f), juce::Justification::centredLeft);
    }

    juce::Rectangle<int> getContentBounds() const noexcept
    {
        return getLocalBounds().withTrimmedTop(32).reduced(8, 6);
    }

    juce::Rectangle<int> getPowerButtonBounds() const noexcept
    {
        return { 8, 5, 22, 22 };
    }

private:
    juce::String title;
    juce::Colour accent;
};

class AboutHoverPopup final : public juce::Component {
public:
    AboutHoverPopup()
    {
        setInterceptsMouseClicks(true, true);
        setAlwaysOnTop(true);

        linkButton.setButtonText("https://github.com/YouKnowHimBilly/openrig-guitar-studio");
        linkButton.setURL(juce::URL("https://github.com/YouKnowHimBilly/openrig-guitar-studio"));
        linkButton.setFont(juce::FontOptions(11.0f, juce::Font::bold), false, juce::Justification::centredLeft);
        linkButton.setColour(juce::HyperlinkButton::textColourId, palette::accentAmber);
        linkButton.setTooltip("Open OpenRig Guitar Studio on GitHub");
        addAndMakeVisible(linkButton);
    }

    void resized() override
    {
        auto textArea = getLocalBounds().reduced(12, 8);
        textArea.removeFromTop(35); // space for Author + "For more info. visit:"
        linkButton.setBounds(textArea);
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // Subtle outer shadow
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillRoundedRectangle(bounds.translated(0.0f, 2.0f), 8.0f);

        // Card background
        g.setColour(juce::Colour(0xff171c25));
        g.fillRoundedRectangle(bounds, 7.0f);

        // Top amber accent strip
        g.setColour(palette::accentAmber);
        g.fillRoundedRectangle(bounds.getX() + 1.0f, bounds.getY() + 1.0f, bounds.getWidth() - 2.0f, 2.5f, 1.5f);

        // Border
        g.setColour(palette::accentAmber.withAlpha(0.65f));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 7.0f, 1.0f);

        auto textArea = bounds.reduced(12.0f, 8.0f);
        textArea.removeFromTop(2.0f);

        g.setColour(palette::textPrimary);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText("Authored by Brian DiMaria and Gemini 4 Neon",
                   textArea.removeFromTop(18.0f), juce::Justification::centredLeft, false);

        g.setColour(palette::textSecondary);
        g.setFont(juce::FontOptions(11.0f));
        g.drawText("For more info. visit:",
                   textArea.removeFromTop(15.0f), juce::Justification::centredLeft, false);
    }

    juce::HyperlinkButton& getLinkButton() noexcept { return linkButton; }

private:
    juce::HyperlinkButton linkButton;
};

} // namespace openrig::ui
