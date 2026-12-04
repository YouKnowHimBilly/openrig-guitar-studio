#pragma once

#include "../PluginProcessor.h"
#include "CustomWidgets.h"
#include "StudioLookAndFeel.h"

namespace openrig {

class OpenRigAudioProcessorEditor final
    : public juce::AudioProcessorEditor
    , private juce::Timer
{
public:
    explicit OpenRigAudioProcessorEditor(OpenRigAudioProcessor&);
    ~OpenRigAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    bool isAboutPopupVisible() const noexcept { return aboutPopup.isVisible(); }
    juce::Rectangle<int> getLogoHoverBounds() const noexcept { return logoBounds; }
    juce::Rectangle<int> getAboutPopupBounds() const noexcept { return aboutPopup.getBounds(); }
    ui::AboutHoverPopup& getAboutPopup() noexcept { return aboutPopup; }

private:
    struct PresetEntry {
        bool isUser = false;
        int index = 0;
    };

    void timerCallback() override;
    void populatePresets();
    void applyPresetEntry(const PresetEntry& entry);
    void updateIrButtonLabel();
    void updateNamButtonLabel();
    void openCustomIrChooser();
    void openNamFileChooser();
    void openSavePresetChooser();
    void openLoadPresetChooser();
    void toggleSignalChainNode(int index);
    void toggleBoolParam(const char* paramId, bool targetState);
    void paintSignalChainBar(juce::Graphics& g, juce::Rectangle<int> bounds);
    void paintOpenRigLogo(juce::Graphics& g, juce::Rectangle<float> bounds);

    OpenRigAudioProcessor& audioProcessor;
    ui::StudioLookAndFeel lookAndFeel;

    // Top bar controls (Category + Search + Filtered Presets + Save/Load)
    juce::ComboBox categoryBox;
    juce::TextEditor searchBox;
    juce::TextButton prevPresetBtn { "<" };
    juce::ComboBox presetBox;
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton savePresetBtn { "Save" };
    juce::TextButton loadPresetBtn { "Load" };

    std::vector<PresetEntry> filteredPresets;

    ui::TunerWidget tunerWidget;
    ui::LevelMeterBar inMeter { "IN" };
    ui::LevelMeterBar outMeterL { "L" };
    ui::LevelMeterBar outMeterR { "R" };

    // Section panels
    ui::ModulePanel inputPanel   { "INPUT & GATE", ui::palette::accentEmerald };
    ui::ModulePanel ampPanel     { "AMPLIFIER", ui::palette::accentAmber };
    ui::ModulePanel cabPanel     { "CABINET & MIC", ui::palette::accentOrange };
    ui::ModulePanel outputPanel  { "OUTPUT", ui::palette::accentEmerald };

    ui::ModulePanel compPanel    { "PRE 1: COMP / WAH", ui::palette::accentCyan };
    ui::ModulePanel drivePanel   { "PRE 2: DRIVE / FUZZ", ui::palette::accentOrange };
    ui::ModulePanel modPanel     { "POST 1: MODULATION", ui::palette::accentViolet };
    ui::ModulePanel delayPanel   { "POST 2: DELAY", ui::palette::accentBlue };
    ui::ModulePanel reverbPanel  { "POST 3: REVERB", ui::palette::accentCyan };

    // Power LEDs + toggles
    ui::PowerLedButton gatePowerBtn   { ui::palette::accentEmerald };
    ui::PowerLedButton compPowerBtn   { ui::palette::accentCyan };
    ui::PowerLedButton drivePowerBtn  { ui::palette::accentOrange };
    ui::PowerLedButton ampPowerBtn    { ui::palette::accentAmber };
    ui::PowerLedButton cabPowerBtn    { ui::palette::accentOrange };
    ui::PowerLedButton modPowerBtn    { ui::palette::accentViolet };
    ui::PowerLedButton delayPowerBtn  { ui::palette::accentBlue };
    ui::PowerLedButton reverbPowerBtn { ui::palette::accentCyan };

    juce::TextButton ampBrightBtn     { "BRIGHT" };
    juce::TextButton loadNamBtn       { "Load NAM" };
    juce::TextButton clearNamBtn      { "X" };
    juce::TextButton delaySyncBtn     { "SYNC" };
    juce::TextButton limiterBtn       { "LIMITER" };
    juce::TextButton loadIrBtn        { "Load IR..." };
    juce::TextButton clearIrBtn       { "Reset" };

    // Model selectors
    juce::ComboBox compModeBox;
    juce::ComboBox driveTypeBox;
    juce::ComboBox ampModelBox;
    juce::ComboBox cabModelBox;
    juce::ComboBox modTypeBox;
    juce::ComboBox delayTypeBox;
    juce::ComboBox reverbTypeBox;

    // Knobs
    std::unique_ptr<ui::KnobControl> kInputTrim, kGateThresh;
    std::unique_ptr<ui::KnobControl> kCompSustain, kCompLevel;
    std::unique_ptr<ui::KnobControl> kDriveGain, kDriveTone, kDriveLevel;
    std::unique_ptr<ui::KnobControl> kAmpGain, kAmpBass, kAmpMid, kAmpTreble, kAmpPresence, kAmpMaster;
    std::unique_ptr<ui::KnobControl> kCabMicPos, kCabLowCut, kCabHighCut, kCabRoom;
    std::unique_ptr<ui::KnobControl> kModRate, kModDepth, kModMix;
    std::unique_ptr<ui::KnobControl> kDelayTime, kDelayFeedback, kDelayMix;
    std::unique_ptr<ui::KnobControl> kReverbDecay, kReverbTone, kReverbMix;
    std::unique_ptr<ui::KnobControl> kOutputLevel;

    // APVTS button & combo attachments
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ButtonAtt> aGatePower, aCompPower, aDrivePower, aAmpPower, aCabPower, aModPower, aDelayPower, aReverbPower;
    std::unique_ptr<ButtonAtt> aAmpBright, aDelaySync, aLimiter;
    std::unique_ptr<ComboAtt>  aCompMode, aDriveType, aAmpModel, aCabModel, aModType, aDelayType, aReverbType;

    std::unique_ptr<juce::FileChooser> activeChooser;
    ui::AboutHoverPopup aboutPopup;
    juce::Rectangle<int> logoBounds { 12, 4, 174, 62 };
    juce::Rectangle<int> signalChainBounds;
    std::array<juce::Rectangle<int>, 7> signalChainNodeBounds;
    int hoveredChainNode = -1;
    int savedPostFxMask = 0b100; // Default to Reverb if POST FX was never active before

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenRigAudioProcessorEditor)
};

} // namespace openrig
