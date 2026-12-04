#include "PluginEditor.h"

namespace openrig {

namespace {
void layoutKnobRow(juce::Rectangle<int> bounds, std::initializer_list<juce::Component*> knobs)
{
    const int count = static_cast<int>(knobs.size());
    if (count <= 0)
        return;
    const int w = bounds.getWidth() / count;
    int i = 0;
    for (auto* k : knobs)
    {
        auto cell = bounds.withX(bounds.getX() + i * w).withWidth(w).reduced(2, 0);
        k->setBounds(cell);
        ++i;
    }
}
} // namespace

OpenRigAudioProcessorEditor::OpenRigAudioProcessorEditor(OpenRigAudioProcessor& p)
    : AudioProcessorEditor(&p)
    , audioProcessor(p)
{
    setLookAndFeel(&lookAndFeel);
    setResizable(true, true);
    setResizeLimits(1020, 660, 1560, 980);

    auto& apvts = audioProcessor.getAPVTS();
    using namespace params;

    // Top bar controls
    for (auto* c : std::initializer_list<juce::Component*>{
             &categoryBox, &searchBox, &prevPresetBtn, &presetBox, &nextPresetBtn,
             &savePresetBtn, &loadPresetBtn, &tunerWidget, &inMeter, &outMeterL, &outMeterR })
    {
        addAndMakeVisible(*c);
    }

    categoryBox.addItemList(getPresetCategories(), 1);
    categoryBox.setSelectedItemIndex(0, juce::dontSendNotification);
    categoryBox.onChange = [this] { populatePresets(); };

    searchBox.setTextToShowWhenEmpty("Search tone (e.g. tape, wah, metal)...", ui::palette::textMuted);
    searchBox.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff141820));
    searchBox.setColour(juce::TextEditor::outlineColourId, ui::palette::borderSubtle);
    searchBox.setColour(juce::TextEditor::focusedOutlineColourId, ui::palette::accentAmber);
    searchBox.setColour(juce::TextEditor::textColourId, ui::palette::textPrimary);
    searchBox.setFont(juce::FontOptions(12.5f));
    searchBox.onTextChange = [this] { populatePresets(); };

    populatePresets();
    presetBox.onChange = [this] {
        const int sel = presetBox.getSelectedItemIndex();
        if (sel >= 0 && sel < static_cast<int>(filteredPresets.size()))
            applyPresetEntry(filteredPresets[static_cast<size_t>(sel)]);
    };
    prevPresetBtn.onClick = [this] {
        const int n = static_cast<int>(filteredPresets.size());
        if (n > 0)
        {
            int curPos = presetBox.getSelectedItemIndex();
            if (curPos < 0) curPos = 0;
            const int nextPos = (curPos - 1 + n) % n;
            presetBox.setSelectedItemIndex(nextPos, juce::dontSendNotification);
            applyPresetEntry(filteredPresets[static_cast<size_t>(nextPos)]);
        }
    };
    nextPresetBtn.onClick = [this] {
        const int n = static_cast<int>(filteredPresets.size());
        if (n > 0)
        {
            int curPos = presetBox.getSelectedItemIndex();
            if (curPos < 0) curPos = -1;
            const int nextPos = (curPos + 1) % n;
            presetBox.setSelectedItemIndex(nextPos, juce::dontSendNotification);
            applyPresetEntry(filteredPresets[static_cast<size_t>(nextPos)]);
        }
    };
    savePresetBtn.onClick = [this] { openSavePresetChooser(); };
    loadPresetBtn.onClick = [this] { openLoadPresetChooser(); };

    // Section panels
    for (auto* panel : std::initializer_list<ui::ModulePanel*>{
             &inputPanel, &ampPanel, &cabPanel, &outputPanel,
             &compPanel, &drivePanel, &modPanel, &delayPanel, &reverbPanel })
    {
        addAndMakeVisible(*panel);
    }

    // Power LEDs inside their respective panel headers
    inputPanel.addAndMakeVisible(gatePowerBtn);
    compPanel.addAndMakeVisible(compPowerBtn);
    drivePanel.addAndMakeVisible(drivePowerBtn);
    ampPanel.addAndMakeVisible(ampPowerBtn);
    cabPanel.addAndMakeVisible(cabPowerBtn);
    modPanel.addAndMakeVisible(modPowerBtn);
    delayPanel.addAndMakeVisible(delayPowerBtn);
    reverbPanel.addAndMakeVisible(reverbPowerBtn);

    aGatePower   = std::make_unique<ButtonAtt>(apvts, gatePower, gatePowerBtn);
    aCompPower   = std::make_unique<ButtonAtt>(apvts, compPower, compPowerBtn);
    aDrivePower  = std::make_unique<ButtonAtt>(apvts, drivePower, drivePowerBtn);
    aAmpPower    = std::make_unique<ButtonAtt>(apvts, ampPower, ampPowerBtn);
    aCabPower    = std::make_unique<ButtonAtt>(apvts, cabPower, cabPowerBtn);
    aModPower    = std::make_unique<ButtonAtt>(apvts, modPower, modPowerBtn);
    aDelayPower  = std::make_unique<ButtonAtt>(apvts, delayPower, delayPowerBtn);
    aReverbPower = std::make_unique<ButtonAtt>(apvts, reverbPower, reverbPowerBtn);

    // Extra toggle buttons
    ampBrightBtn.setClickingTogglesState(true);
    delaySyncBtn.setClickingTogglesState(true);
    limiterBtn.setClickingTogglesState(true);
    ampPanel.addAndMakeVisible(ampBrightBtn);
    delayPanel.addAndMakeVisible(delaySyncBtn);
    outputPanel.addAndMakeVisible(limiterBtn);

    aAmpBright = std::make_unique<ButtonAtt>(apvts, ampBright, ampBrightBtn);
    aDelaySync = std::make_unique<ButtonAtt>(apvts, delaySync, delaySyncBtn);
    aLimiter   = std::make_unique<ButtonAtt>(apvts, limiterPower, limiterBtn);

    // Neural Amp Modeler (.nam) loader in Amplifier header bar
    ampPanel.addAndMakeVisible(loadNamBtn);
    ampPanel.addAndMakeVisible(clearNamBtn);
    loadNamBtn.setTooltip("Load a Neural Amp Modeler (.nam) capture");
    clearNamBtn.setTooltip("Unload NAM capture and return to built-in amps");
    loadNamBtn.onClick = [this] { openNamFileChooser(); };
    clearNamBtn.onClick = [this] {
        audioProcessor.clearNamModel();
        updateNamButtonLabel();
    };
    updateNamButtonLabel();

    // Custom IR buttons
    cabPanel.addAndMakeVisible(loadIrBtn);
    cabPanel.addAndMakeVisible(clearIrBtn);
    loadIrBtn.onClick = [this] { openCustomIrChooser(); };
    clearIrBtn.onClick = [this] {
        audioProcessor.clearCustomIr();
        updateIrButtonLabel();
    };
    updateIrButtonLabel();

    // Dropdowns
    auto setupChoice = [&](juce::ComboBox& box, ui::ModulePanel& parent, const juce::StringArray& items, const char* id, std::unique_ptr<ComboAtt>& att) {
        box.addItemList(items, 1);
        parent.addAndMakeVisible(box);
        att = std::make_unique<ComboAtt>(apvts, id, box);
    };

    setupChoice(compModeBox,   compPanel,   compModes(),   compMode,   aCompMode);
    setupChoice(driveTypeBox,  drivePanel,  driveTypes(),  driveType,  aDriveType);
    setupChoice(ampModelBox,   ampPanel,    ampModels(),   ampModel,   aAmpModel);
    ampModelBox.onChange = [this] {
        if (audioProcessor.getRigEngine().getNamAmp().isLoaded())
        {
            audioProcessor.clearNamModel();
            updateNamButtonLabel();
        }
    };
    setupChoice(cabModelBox,   cabPanel,    cabModels(),   cabModel,   aCabModel);
    setupChoice(modTypeBox,    modPanel,    modTypes(),    modType,    aModType);
    setupChoice(delayTypeBox,  delayPanel,  delayTypes(),  delayType,  aDelayType);
    setupChoice(reverbTypeBox, reverbPanel, reverbTypes(), reverbType, aReverbType);

    // Knobs
    auto makeKnob = [&](std::unique_ptr<ui::KnobControl>& dst, ui::ModulePanel& parent,
                        const char* id, const char* label, juce::Colour col, const char* unit = "") {
        dst = std::make_unique<ui::KnobControl>(apvts, id, label, col, unit);
        parent.addAndMakeVisible(*dst);
    };

    makeKnob(kInputTrim,    inputPanel,  inputTrim,     "TRIM",      ui::palette::accentEmerald, " dB");
    makeKnob(kGateThresh,   inputPanel,  gateThreshold, "GATE",      ui::palette::accentEmerald, " dB");

    makeKnob(kCompSustain,  compPanel,   compSustain,   "SUSTAIN/Q", ui::palette::accentCyan,    "%");
    makeKnob(kCompLevel,    compPanel,   compLevel,     "LEVEL",     ui::palette::accentCyan,    " dB");

    makeKnob(kDriveGain,    drivePanel,  driveGain,     "DRIVE",     ui::palette::accentOrange,  "%");
    makeKnob(kDriveTone,    drivePanel,  driveTone,     "TONE",      ui::palette::accentOrange,  "%");
    makeKnob(kDriveLevel,   drivePanel,  driveLevel,    "LEVEL",     ui::palette::accentOrange,  " dB");

    makeKnob(kAmpGain,      ampPanel,    ampGain,       "GAIN",      ui::palette::accentAmber);
    makeKnob(kAmpBass,      ampPanel,    ampBass,       "BASS",      ui::palette::accentAmber);
    makeKnob(kAmpMid,       ampPanel,    ampMid,        "MID",       ui::palette::accentAmber);
    makeKnob(kAmpTreble,    ampPanel,    ampTreble,     "TREBLE",    ui::palette::accentAmber);
    makeKnob(kAmpPresence,  ampPanel,    ampPresence,   "PRESENCE",  ui::palette::accentAmber);
    makeKnob(kAmpMaster,    ampPanel,    ampMaster,     "MASTER",    ui::palette::accentAmber);

    makeKnob(kCabMicPos,    cabPanel,    cabMicPos,     "OFF-AXIS",  ui::palette::accentOrange,  "%");
    makeKnob(kCabLowCut,    cabPanel,    cabLowCut,     "LOW CUT",   ui::palette::accentOrange,  " Hz");
    makeKnob(kCabHighCut,   cabPanel,    cabHighCut,    "HIGH CUT",  ui::palette::accentOrange,  " Hz");
    makeKnob(kCabRoom,      cabPanel,    cabRoom,       "ROOM",      ui::palette::accentOrange,  "%");

    makeKnob(kModRate,      modPanel,    modRate,       "RATE",      ui::palette::accentViolet,  " Hz");
    makeKnob(kModDepth,     modPanel,    modDepth,      "DEPTH",     ui::palette::accentViolet,  "%");
    makeKnob(kModMix,       modPanel,    modMix,        "MIX",       ui::palette::accentViolet,  "%");

    makeKnob(kDelayTime,    delayPanel,  delayTime,     "TIME",      ui::palette::accentBlue,    " ms");
    makeKnob(kDelayFeedback,delayPanel,  delayFeedback, "FEEDBACK",  ui::palette::accentBlue,    "%");
    makeKnob(kDelayMix,     delayPanel,  delayMix,      "MIX",       ui::palette::accentBlue,    "%");

    makeKnob(kReverbDecay,  reverbPanel, reverbDecay,   "DECAY",     ui::palette::accentCyan,    "%");
    makeKnob(kReverbTone,   reverbPanel, reverbTone,    "TONE",      ui::palette::accentCyan,    "%");
    makeKnob(kReverbMix,    reverbPanel, reverbMix,     "MIX",       ui::palette::accentCyan,    "%");

    makeKnob(kOutputLevel,  outputPanel, outputLevel,   "OUTPUT",    ui::palette::accentEmerald, " dB");

    addChildComponent(aboutPopup);

    setSize(1200, 740);
    startTimerHz(24);
}

OpenRigAudioProcessorEditor::~OpenRigAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void OpenRigAudioProcessorEditor::applyPresetEntry(const PresetEntry& entry)
{
    if (entry.isUser)
        audioProcessor.loadUserPreset(entry.index);
    else
        audioProcessor.setCurrentProgram(entry.index);

    updateIrButtonLabel();
    updateNamButtonLabel();
}

void OpenRigAudioProcessorEditor::populatePresets()
{
    audioProcessor.refreshUserPresets();

    const auto selectedCat = categoryBox.getText();
    const auto query = searchBox.getText().trim().toLowerCase();

    auto matchesQuery = [&](const juce::String& haystack) {
        if (query.isEmpty())
            return true;
        const auto lower = haystack.toLowerCase();
        for (const auto& token : juce::StringArray::fromTokens(query, " ", ""))
        {
            if (token.isNotEmpty() && !lower.contains(token))
                return false;
        }
        return true;
    };

    filteredPresets.clear();
    presetBox.clear(juce::dontSendNotification);

    const auto activeUserPath = audioProcessor.getActiveUserPresetPath();
    const int currentProg = audioProcessor.getCurrentProgram();
    int matchSelection = -1;

    // 1. User Presets from Documents/OpenRig Presets with [User] prefix
    if (selectedCat.isEmpty() || selectedCat == "All" || selectedCat == "User")
    {
        const auto& userFiles = audioProcessor.getUserPresetFiles();
        for (int i = 0; i < static_cast<int>(userFiles.size()); ++i)
        {
            const auto& f = userFiles[static_cast<size_t>(i)];
            const auto name = f.getFileNameWithoutExtension();
            if (!matchesQuery("user " + name))
                continue;

            const int itemIdx = static_cast<int>(filteredPresets.size());
            filteredPresets.push_back({ true, i });
            presetBox.addItem("[User]  " + name, itemIdx + 1);
            if (activeUserPath.isNotEmpty() && f.getFullPathName() == activeUserPath)
                matchSelection = itemIdx;
        }
    }

    // 2. Factory Presets
    const auto& presets = getFactoryPresets();
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
    {
        const auto& pr = presets[static_cast<size_t>(i)];
        if (selectedCat.isNotEmpty() && selectedCat != "All" && pr.category != selectedCat)
            continue;

        if (!matchesQuery(pr.name + " " + pr.category + " " + pr.tags))
            continue;

        const int itemIdx = static_cast<int>(filteredPresets.size());
        filteredPresets.push_back({ false, i });
        presetBox.addItem("[" + pr.category + "]  " + pr.name, itemIdx + 1);
        if (activeUserPath.isEmpty() && i == currentProg)
            matchSelection = itemIdx;
    }

    if (filteredPresets.empty())
    {
        presetBox.setTextWhenNothingSelected("No presets match filter");
    }
    else
    {
        presetBox.setSelectedItemIndex(matchSelection >= 0 ? matchSelection : 0, juce::dontSendNotification);
    }
}

void OpenRigAudioProcessorEditor::updateIrButtonLabel()
{
    const auto& cab = audioProcessor.getRigEngine().getCabinetSim();
    if (cab.isUsingCustomIr())
    {
        loadIrBtn.setButtonText("IR: " + cab.getCustomIrName().substring(0, 14));
        clearIrBtn.setEnabled(true);
    }
    else
    {
        loadIrBtn.setButtonText("Load IR...");
        clearIrBtn.setEnabled(false);
    }
}

void OpenRigAudioProcessorEditor::updateNamButtonLabel()
{
    const auto& nam = audioProcessor.getRigEngine().getNamAmp();
    if (nam.isLoaded())
    {
        const auto name = nam.getLoadedName();
        loadNamBtn.setButtonText("NAM: " + name.substring(0, 18));
        loadNamBtn.setColour(juce::TextButton::buttonColourId, ui::palette::accentAmber.withAlpha(0.28f));
        loadNamBtn.setColour(juce::TextButton::textColourOffId, ui::palette::accentAmber.brighter(0.2f));
        clearNamBtn.setVisible(true);
        ampModelBox.setAlpha(0.45f);
    }
    else
    {
        loadNamBtn.setButtonText("Load NAM");
        loadNamBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff232a36));
        loadNamBtn.setColour(juce::TextButton::textColourOffId, ui::palette::textPrimary);
        clearNamBtn.setVisible(false);
        ampModelBox.setAlpha(1.0f);
    }
    resized();
    repaint(signalChainBounds);
}

void OpenRigAudioProcessorEditor::openNamFileChooser()
{
    activeChooser = std::make_unique<juce::FileChooser>(
        "Select Neural Amp Modeler Capture (.nam)",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.nam");

    activeChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& chooser) {
            const auto file = chooser.getResult();
            if (file.existsAsFile())
            {
                audioProcessor.loadNamModel(file);
                updateNamButtonLabel();
            }
        });
}

void OpenRigAudioProcessorEditor::openCustomIrChooser()
{
    activeChooser = std::make_unique<juce::FileChooser>(
        "Select Cabinet Impulse Response (.wav / .aif)",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.wav;*.aif;*.aiff;*.flac");

    activeChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& chooser) {
            const auto file = chooser.getResult();
            if (file.existsAsFile())
            {
                audioProcessor.loadCustomIr(file);
                updateIrButtonLabel();
            }
        });
}

void OpenRigAudioProcessorEditor::openSavePresetChooser()
{
    const auto userDir = OpenRigAudioProcessor::getUserPresetsDirectory();
    activeChooser = std::make_unique<juce::FileChooser>(
        "Save OpenRig User Preset",
        userDir.getChildFile("My Custom Tone.openrig"),
        "*.openrig");

    activeChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& chooser) {
            auto file = chooser.getResult();
            if (file != juce::File{})
            {
                if (!file.hasFileExtension("openrig"))
                    file = file.withFileExtension("openrig");
                // Ensure presets are stored in Documents/OpenRig Presets so they appear in the dropdown
                const auto userDirTarget = OpenRigAudioProcessor::getUserPresetsDirectory();
                if (file.getParentDirectory() != userDirTarget)
                    file = userDirTarget.getChildFile(file.getFileName());

                if (audioProcessor.savePresetToFile(file))
                {
                    const auto cat = categoryBox.getText();
                    if (cat != "All" && cat != "User")
                        categoryBox.setSelectedItemIndex(0, juce::dontSendNotification);
                    searchBox.clear();
                    populatePresets();
                }
            }
        });
}

void OpenRigAudioProcessorEditor::openLoadPresetChooser()
{
    activeChooser = std::make_unique<juce::FileChooser>(
        "Load OpenRig Preset",
        OpenRigAudioProcessor::getUserPresetsDirectory(),
        "*.openrig;*.xml");

    activeChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& chooser) {
            const auto file = chooser.getResult();
            if (file.existsAsFile())
            {
                audioProcessor.loadPresetFromFile(file);
                populatePresets();
                updateIrButtonLabel();
                updateNamButtonLabel();
            }
        });
}

void OpenRigAudioProcessorEditor::timerCallback()
{
    auto& rig = audioProcessor.getRigEngine();
    inMeter.setLevel(rig.getInputPeak());
    outMeterL.setLevel(rig.getOutputPeakL());
    outMeterR.setLevel(rig.getOutputPeakR());
    tunerWidget.setReading(rig.getTuner().analyze());

    if (aboutPopup.isVisible())
    {
        const auto rel = getMouseXYRelative();
        if (!logoBounds.contains(rel) && !aboutPopup.getBounds().contains(rel))
            aboutPopup.setVisible(false);
    }

    repaint(signalChainBounds);
}

void OpenRigAudioProcessorEditor::toggleBoolParam(const char* paramId, bool targetState)
{
    if (auto* param = audioProcessor.getAPVTS().getParameter(paramId))
    {
        const float val = targetState ? 1.0f : 0.0f;
        param->beginChangeGesture();
        param->setValueNotifyingHost(val);
        param->endChangeGesture();
    }
}

void OpenRigAudioProcessorEditor::toggleSignalChainNode(int index)
{
    auto& apvts = audioProcessor.getAPVTS();
    using namespace params;

    auto isOn = [&](const char* id) {
        if (auto* v = apvts.getRawParameterValue(id))
            return v->load() >= 0.5f;
        return false;
    };

    switch (index)
    {
        case 0: toggleBoolParam(gatePower, !isOn(gatePower)); break;
        case 1: toggleBoolParam(compPower, !isOn(compPower)); break;
        case 2: toggleBoolParam(drivePower, !isOn(drivePower)); break;
        case 3: toggleBoolParam(ampPower, !isOn(ampPower)); break;
        case 4: toggleBoolParam(cabPower, !isOn(cabPower)); break;
        case 5: // POST FX group (Modulation + Delay + Reverb)
        {
            const bool modOn = isOn(modPower);
            const bool delayOn = isOn(delayPower);
            const bool reverbOn = isOn(reverbPower);
            const int mask = (modOn ? 1 : 0) | (delayOn ? 2 : 0) | (reverbOn ? 4 : 0);

            if (mask != 0)
            {
                savedPostFxMask = mask;
                toggleBoolParam(modPower, false);
                toggleBoolParam(delayPower, false);
                toggleBoolParam(reverbPower, false);
            }
            else
            {
                const int restore = (savedPostFxMask != 0) ? savedPostFxMask : 0b111;
                toggleBoolParam(modPower, (restore & 1) != 0);
                toggleBoolParam(delayPower, (restore & 2) != 0);
                toggleBoolParam(reverbPower, (restore & 4) != 0);
            }
            break;
        }
        case 6: toggleBoolParam(limiterPower, !isOn(limiterPower)); break;
        default: break;
    }

    repaint(signalChainBounds);
}

void OpenRigAudioProcessorEditor::mouseDoubleClick(const juce::MouseEvent& event)
{
    const auto pos = event.getPosition();
    for (int i = 0; i < static_cast<int>(signalChainNodeBounds.size()); ++i)
    {
        if (signalChainNodeBounds[static_cast<size_t>(i)].contains(pos))
        {
            toggleSignalChainNode(i);
            return;
        }
    }
    AudioProcessorEditor::mouseDoubleClick(event);
}

void OpenRigAudioProcessorEditor::mouseMove(const juce::MouseEvent& event)
{
    const auto pos = event.getPosition();

    const bool overLogoOrPopup = logoBounds.contains(pos)
                              || (aboutPopup.isVisible() && aboutPopup.getBounds().contains(pos));
    if (aboutPopup.isVisible() != overLogoOrPopup)
        aboutPopup.setVisible(overLogoOrPopup);

    int hit = -1;
    for (int i = 0; i < static_cast<int>(signalChainNodeBounds.size()); ++i)
    {
        if (signalChainNodeBounds[static_cast<size_t>(i)].contains(pos))
        {
            hit = i;
            break;
        }
    }

    if (hit != hoveredChainNode)
    {
        hoveredChainNode = hit;
        setMouseCursor(hit >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint(signalChainBounds);
    }
}

void OpenRigAudioProcessorEditor::mouseExit(const juce::MouseEvent&)
{
    const auto rel = getMouseXYRelative();
    if (aboutPopup.isVisible() && !logoBounds.contains(rel) && !aboutPopup.getBounds().contains(rel))
        aboutPopup.setVisible(false);

    if (hoveredChainNode != -1)
    {
        hoveredChainNode = -1;
        setMouseCursor(juce::MouseCursor::NormalCursor);
        repaint(signalChainBounds);
    }
}

void OpenRigAudioProcessorEditor::paintSignalChainBar(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    if (bounds.isEmpty())
        return;

    auto& apvts = audioProcessor.getAPVTS();
    using namespace params;

    auto isOn = [&](const char* id) {
        if (auto* v = apvts.getRawParameterValue(id))
            return v->load() >= 0.5f;
        return false;
    };

    const auto& nam = audioProcessor.getRigEngine().getNamAmp();
    const auto ampName = nam.isLoaded()
        ? ("NAM: " + nam.getLoadedName())
        : ampModels()[std::clamp(static_cast<int>(std::lround(apvts.getRawParameterValue(ampModel)->load())), 0, ampModels().size() - 1)];
    const auto cabName = audioProcessor.getRigEngine().getCabinetSim().isUsingCustomIr()
        ? ("IR: " + audioProcessor.getRigEngine().getCabinetSim().getCustomIrName())
        : cabModels()[std::clamp(static_cast<int>(std::lround(apvts.getRawParameterValue(cabModel)->load())), 0, cabModels().size() - 1)];

    struct ChainNode {
        juce::String title;
        juce::String sub;
        bool active;
        juce::Colour accent;
    };

    const std::array<ChainNode, 7> nodes {{
        { "GATE",   isOn(gatePower) ? "Active" : "Bypass", isOn(gatePower), ui::palette::accentEmerald },
        { "PRE 1",  isOn(compPower) ? compModes()[static_cast<int>(std::lround(apvts.getRawParameterValue(compMode)->load()))] : "Bypass", isOn(compPower), ui::palette::accentCyan },
        { "PRE 2",  isOn(drivePower) ? driveTypes()[static_cast<int>(std::lround(apvts.getRawParameterValue(driveType)->load()))] : "Bypass", isOn(drivePower), ui::palette::accentOrange },
        { "AMP",    isOn(ampPower) ? ampName : "Bypass", isOn(ampPower), ui::palette::accentAmber },
        { "CAB",    isOn(cabPower) ? cabName : "Bypass", isOn(cabPower), ui::palette::accentOrange },
        { "POST FX",
          juce::String((isOn(modPower) ? 1 : 0) + (isOn(delayPower) ? 1 : 0) + (isOn(reverbPower) ? 1 : 0)) + "/3 Active",
          isOn(modPower) || isOn(delayPower) || isOn(reverbPower),
          ui::palette::accentViolet },
        { "LIMITER", isOn(limiterPower) ? "-0.3 dBFS" : "Bypass", isOn(limiterPower), ui::palette::accentEmerald }
    }};

    g.setColour(juce::Colour(0xff141820));
    g.fillRect(bounds);
    g.setColour(ui::palette::borderSubtle);
    g.drawHorizontalLine(bounds.getBottom() - 1, 0.0f, static_cast<float>(getWidth()));

    const int arrowW = 14;
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        const auto& n = nodes[i];
        const auto box = signalChainNodeBounds[i].toFloat();
        const bool isHovered = (static_cast<int>(i) == hoveredChainNode);

        auto bgCol = n.active ? ui::palette::bgHeader : juce::Colour(0xff161a22);
        if (isHovered)
            bgCol = bgCol.brighter(0.12f);

        g.setColour(bgCol);
        g.fillRoundedRectangle(box, 5.0f);
        g.setColour(n.active ? n.accent.withAlpha(isHovered ? 0.9f : 0.55f) : (isHovered ? ui::palette::textSecondary : ui::palette::borderSubtle));
        g.drawRoundedRectangle(box.reduced(0.5f), 5.0f, 1.0f);

        // Status dot
        g.setColour(n.active ? n.accent : ui::palette::textMuted.withAlpha(0.35f));
        g.fillEllipse(box.getX() + 8.0f, box.getCentreY() - 3.5f, 7.0f, 7.0f);

        // Title + subtitle
        auto textArea = box.withTrimmedLeft(20.0f).reduced(2.0f, 2.0f);
        g.setColour(n.active ? ui::palette::textPrimary : ui::palette::textMuted);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText(n.title, textArea.removeFromTop(12.0f), juce::Justification::centredLeft, true);

        g.setColour(n.active ? ui::palette::textSecondary : ui::palette::textMuted.withAlpha(0.6f));
        g.setFont(juce::FontOptions(9.5f));
        g.drawText(n.sub, textArea, juce::Justification::centredLeft, true);

        if (i + 1 < nodes.size())
        {
            const auto arrowBox = juce::Rectangle<float>(box.getRight(), box.getY(), static_cast<float>(arrowW), box.getHeight());
            g.setColour(ui::palette::textMuted);
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.drawText(">", arrowBox, juce::Justification::centred);
        }
    }
}

void OpenRigAudioProcessorEditor::paintOpenRigLogo(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    const juce::Colour brandOrange { 0xfff59f17 };
    const juce::Colour taglineGrey { 0xff9fa7b3 };
    const juce::Colour cutoutDark  { 0xff181d26 };

    const float fontSize = 34.0f;
    juce::Font wordFont(juce::FontOptions("Avenir Next", fontSize, juce::Font::bold));
    if (wordFont.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
        wordFont = juce::Font(juce::FontOptions(fontSize, juce::Font::bold));

    auto inkBoundsOf = [&](const juce::String& text) {
        juce::GlyphArrangement ga;
        ga.addLineOfText(wordFont, text, 0.0f, 0.0f);
        juce::Path p;
        ga.createPath(p);
        return p.getBounds();
    };

    const auto openRInk = inkBoundsOf("OpenR");
    const auto nInk     = inkBoundsOf("n");
    const auto opInk    = inkBoundsOf("Op");
    const auto iInk     = inkBoundsOf("i");
    const auto gInk     = inkBoundsOf("g");

    const float startX    = bounds.getX();
    const float baselineY = bounds.getY() + 44.0f;

    // Exact ink x-height bounds from lowercase 'n' (strictly level with e, n, g)
    const float xTop    = baselineY + nInk.getY();
    const float xBottom = baselineY + nInk.getBottom();

    // Draw "OpenR" directly on exact alphabetic baseline
    juce::GlyphArrangement gaOpenR;
    gaOpenR.addLineOfText(wordFont, "OpenR", startX, baselineY);
    g.setColour(brandOrange);
    gaOpenR.draw(g);

    // Draw custom 'i' stem: exact x-height (strictly level with top of 'n' and baseline)
    const float stemW     = std::clamp(iInk.getWidth(), 4.2f, 5.4f);
    const float iGapLeft  = 3.4f;
    const float iGapRight = 3.2f;
    const float stemLeft  = startX + openRInk.getRight() + iGapLeft;
    const float iCenterX  = stemLeft + stemW * 0.5f;
    g.fillRect(juce::Rectangle<float>(stemLeft, xTop, stemW, xBottom - xTop));

    // Draw "g" on the exact same alphabetic baseline, compensating for its left bearing
    const float gDrawX = (stemLeft + stemW + iGapRight) - gInk.getX();
    juce::GlyphArrangement gaG;
    gaG.addLineOfText(wordFont, "g", gDrawX, baselineY);
    gaG.draw(g);

    // Draw guitar-pick 'i' dot directly above the x-height stem (tip sits right beside top-right of 'R')
    const float pickW       = 18.0f;
    const float pickH       = 19.0f;
    const float pickBottomY = xTop - 2.6f;
    const float pickTopY    = pickBottomY - pickH;
    const float px          = iCenterX;
    const float py          = pickTopY;

    juce::Path pick;
    pick.startNewSubPath(px, py);
    pick.cubicTo(px + pickW * 0.62f, py,
                 px + pickW * 0.58f, py + pickH * 0.46f,
                 px + pickW * 0.14f, pickBottomY - 1.3f);
    pick.quadraticTo(px, pickBottomY + 0.6f,
                     px - pickW * 0.14f, pickBottomY - 1.3f);
    pick.cubicTo(px - pickW * 0.58f, py + pickH * 0.46f,
                 px - pickW * 0.62f, py,
                 px, py);
    pick.closeSubPath();
    g.fillPath(pick);

    // Dark dial cutout centered in upper body of the pick
    const float dialCx = px;
    const float dialCy = py + pickH * 0.40f;
    const float dialR  = 3.6f;
    g.setColour(cutoutDark);
    g.fillEllipse(dialCx - dialR, dialCy - dialR, dialR * 2.0f, dialR * 2.0f);

    // Orange dial pointer inside dark circle (pointing ~1:30 o'clock)
    const float ptrAngle = 0.72f;
    g.setColour(brandOrange);
    g.drawLine(dialCx, dialCy,
               dialCx + std::sin(ptrAngle) * (dialR - 0.25f),
               dialCy - std::cos(ptrAngle) * (dialR - 0.25f), 1.35f);

    // Crisp radial tick marks around upper arc of dial (9 ticks matching uploaded mark)
    g.setColour(cutoutDark);
    constexpr int numTicks = 9;
    for (int t = 0; t < numTicks; ++t)
    {
        const float frac = static_cast<float>(t) / static_cast<float>(numTicks - 1);
        const float ang  = -2.25f + frac * 4.50f;
        const float r1   = dialR + 1.05f;
        const float r2   = dialR + 2.25f;
        g.drawLine(dialCx + std::sin(ang) * r1, dialCy - std::cos(ang) * r1,
                   dialCx + std::sin(ang) * r2, dialCy - std::cos(ang) * r2, 1.0f);
    }

    // Tagline "Feel Free to Play" tucked cleanly between 'p' descender and 'g' descender
    juce::Font tagFont(juce::FontOptions("Avenir Next", 10.6f, juce::Font::plain));
    g.setColour(taglineGrey);
    const float tagX = startX + opInk.getX() + (opInk.getRight() - opInk.getX()) * 0.77f;
    juce::GlyphArrangement gaTag;
    gaTag.addLineOfText(tagFont, "Feel Free to Play", tagX, baselineY + 11.5f);
    gaTag.draw(g);

    // Current version badge in the bottom-right corner of the logo area
#ifdef OPENRIG_VERSION_STRING
    const juce::String versionText = "v" + juce::String(OPENRIG_VERSION_STRING);
#else
    const juce::String versionText = "v1.2.1";
#endif
    g.setFont(juce::FontOptions("Avenir Next", 9.0f, juce::Font::plain));
    g.setColour(ui::palette::textMuted);
    g.drawText(versionText,
               juce::Rectangle<float>(bounds.getRight() - 48.0f, bounds.getBottom() - 12.0f, 46.0f, 12.0f),
               juce::Justification::bottomRight, false);
}

void OpenRigAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(ui::palette::bgDark);

    // Top studio bar background (70px)
    auto topBar = getLocalBounds().removeFromTop(70);
    juce::ColourGradient grad(juce::Colour(0xff1c222d), 0.0f, 0.0f,
                              juce::Colour(0xff13171f), 0.0f, 70.0f, false);
    g.setGradientFill(grad);
    g.fillRect(topBar);

    g.setColour(ui::palette::borderSubtle);
    g.drawHorizontalLine(69, 0.0f, static_cast<float>(getWidth()));

    // OpenRig vector brand logo
    paintOpenRigLogo(g, juce::Rectangle<float>(14.0f, 5.0f, 168.0f, 60.0f));

    paintSignalChainBar(g, signalChainBounds);
}

void OpenRigAudioProcessorEditor::resized()
{
    if (!kInputTrim || !kOutputLevel)
        return;

    auto area = getLocalBounds();

    // --- Top Bar (70px) ---
    logoBounds = { 12, 4, 174, 62 };
    // Flush against bottom of logoBounds (y = 65) so moving mouse down into the About card never hits a gap
    aboutPopup.setBounds(14, 65, 412, 74);
    aboutPopup.toFront(false);

    auto topBar = area.removeFromTop(70).reduced(12, 10);
    topBar.removeFromLeft(174); // brand logo space

    // Meters on far right
    auto metersArea = topBar.removeFromRight(90);
    inMeter.setBounds(metersArea.removeFromLeft(24));
    metersArea.removeFromLeft(8);
    outMeterL.setBounds(metersArea.removeFromLeft(24));
    metersArea.removeFromLeft(4);
    outMeterR.setBounds(metersArea.removeFromLeft(24));

    topBar.removeFromRight(10);
    tunerWidget.setBounds(topBar.removeFromRight(216));
    topBar.removeFromRight(12);

    // Two-row preset browser block: Top row = Preset selector + Save/Load; Bottom row = Category + Search
    auto presetTop = topBar.removeFromTop(24);
    prevPresetBtn.setBounds(presetTop.removeFromLeft(24));
    presetTop.removeFromLeft(3);
    loadPresetBtn.setBounds(presetTop.removeFromRight(46));
    presetTop.removeFromRight(3);
    savePresetBtn.setBounds(presetTop.removeFromRight(46));
    presetTop.removeFromRight(4);
    nextPresetBtn.setBounds(presetTop.removeFromRight(24));
    presetTop.removeFromRight(3);
    presetBox.setBounds(presetTop);

    topBar.removeFromTop(4);
    auto presetBottom = topBar.removeFromTop(22);
    categoryBox.setBounds(presetBottom.removeFromLeft(118));
    presetBottom.removeFromLeft(6);
    searchBox.setBounds(presetBottom);

    // --- Signal Chain Strip (38px) ---
    signalChainBounds = area.removeFromTop(38);
    {
        auto inner = signalChainBounds.reduced(12, 4);
        const int arrowW = 14;
        const int nodeW = (inner.getWidth() - arrowW * 6) / 7;
        for (size_t i = 0; i < signalChainNodeBounds.size(); ++i)
        {
            signalChainNodeBounds[i] = inner.removeFromLeft(nodeW);
            if (i + 1 < signalChainNodeBounds.size())
                inner.removeFromLeft(arrowW);
        }
    }

    // --- Main Grid ---
    area = area.reduced(12, 10);
    const int gap = 10;

    // Middle Row (~52% height): Input/Gate | Tube Amp | Cab/Mic | Output
    auto mainRow = area.removeFromTop(static_cast<int>(static_cast<float>(area.getHeight()) * 0.52f));
    const int ioW = 148;
    const int cabW = static_cast<int>(static_cast<float>(mainRow.getWidth() - 2 * ioW - 3 * gap) * 0.40f);

    inputPanel.setBounds(mainRow.removeFromLeft(ioW));
    mainRow.removeFromLeft(gap);
    outputPanel.setBounds(mainRow.removeFromRight(ioW));
    mainRow.removeFromRight(gap);
    cabPanel.setBounds(mainRow.removeFromRight(cabW));
    mainRow.removeFromRight(gap);
    ampPanel.setBounds(mainRow);

    area.removeFromTop(gap);

    // Bottom Row (Pedalboard & Post-FX): 5 equal modules
    const int modW = (area.getWidth() - 4 * gap) / 5;
    compPanel.setBounds(area.removeFromLeft(modW));
    area.removeFromLeft(gap);
    drivePanel.setBounds(area.removeFromLeft(modW));
    area.removeFromLeft(gap);
    modPanel.setBounds(area.removeFromLeft(modW));
    area.removeFromLeft(gap);
    delayPanel.setBounds(area.removeFromLeft(modW));
    area.removeFromLeft(gap);
    reverbPanel.setBounds(area);

    // --- Layout inside each panel ---
    gatePowerBtn.setBounds(inputPanel.getPowerButtonBounds());
    {
        auto c = inputPanel.getContentBounds();
        const int halfH = c.getHeight() / 2;
        kInputTrim->setBounds(c.removeFromTop(halfH).reduced(4));
        kGateThresh->setBounds(c.reduced(4));
    }

    {
        auto c = outputPanel.getContentBounds();
        limiterBtn.setBounds(c.removeFromBottom(28).reduced(4, 2));
        c.removeFromBottom(6);
        kOutputLevel->setBounds(c.reduced(4, 18));
    }

    ampPowerBtn.setBounds(ampPanel.getPowerButtonBounds());
    {
        // Place "Load NAM" (and clear "X" when active) in the right side of the AMPLIFIER header bar
        auto headerRight = juce::Rectangle<int>(ampPanel.getWidth() - 196, 6, 188, 20);
        if (clearNamBtn.isVisible())
        {
            clearNamBtn.setBounds(headerRight.removeFromRight(22));
            headerRight.removeFromRight(4);
            loadNamBtn.setBounds(headerRight);
        }
        else
        {
            loadNamBtn.setBounds(headerRight.removeFromRight(92));
        }

        auto c = ampPanel.getContentBounds();
        auto top = c.removeFromTop(28);
        ampBrightBtn.setBounds(top.removeFromRight(76));
        top.removeFromRight(8);
        ampModelBox.setBounds(top);

        c.removeFromTop(10);
        const int rowH = c.getHeight() / 2;
        layoutKnobRow(c.removeFromTop(rowH), { kAmpGain.get(), kAmpBass.get(), kAmpMid.get() });
        layoutKnobRow(c, { kAmpTreble.get(), kAmpPresence.get(), kAmpMaster.get() });
    }

    cabPowerBtn.setBounds(cabPanel.getPowerButtonBounds());
    {
        auto c = cabPanel.getContentBounds();
        auto top = c.removeFromTop(28);
        cabModelBox.setBounds(top);

        c.removeFromTop(6);
        auto irRow = c.removeFromTop(24);
        clearIrBtn.setBounds(irRow.removeFromRight(56));
        irRow.removeFromRight(6);
        loadIrBtn.setBounds(irRow);

        c.removeFromTop(8);
        const int rowH = c.getHeight() / 2;
        layoutKnobRow(c.removeFromTop(rowH), { kCabMicPos.get(), kCabRoom.get() });
        layoutKnobRow(c, { kCabLowCut.get(), kCabHighCut.get() });
    }

    compPowerBtn.setBounds(compPanel.getPowerButtonBounds());
    {
        auto c = compPanel.getContentBounds();
        compModeBox.setBounds(c.removeFromTop(26));
        c.removeFromTop(14);
        layoutKnobRow(c.reduced(0, 12), { kCompSustain.get(), kCompLevel.get() });
    }

    drivePowerBtn.setBounds(drivePanel.getPowerButtonBounds());
    {
        auto c = drivePanel.getContentBounds();
        driveTypeBox.setBounds(c.removeFromTop(26));
        c.removeFromTop(14);
        layoutKnobRow(c.reduced(0, 12), { kDriveGain.get(), kDriveTone.get(), kDriveLevel.get() });
    }

    modPowerBtn.setBounds(modPanel.getPowerButtonBounds());
    {
        auto c = modPanel.getContentBounds();
        modTypeBox.setBounds(c.removeFromTop(26));
        c.removeFromTop(14);
        layoutKnobRow(c.reduced(0, 12), { kModRate.get(), kModDepth.get(), kModMix.get() });
    }

    delayPowerBtn.setBounds(delayPanel.getPowerButtonBounds());
    {
        auto c = delayPanel.getContentBounds();
        auto top = c.removeFromTop(26);
        delaySyncBtn.setBounds(top.removeFromRight(52));
        top.removeFromRight(4);
        delayTypeBox.setBounds(top);
        c.removeFromTop(14);
        layoutKnobRow(c.reduced(0, 12), { kDelayTime.get(), kDelayFeedback.get(), kDelayMix.get() });
    }

    reverbPowerBtn.setBounds(reverbPanel.getPowerButtonBounds());
    {
        auto c = reverbPanel.getContentBounds();
        reverbTypeBox.setBounds(c.removeFromTop(26));
        c.removeFromTop(14);
        layoutKnobRow(c.reduced(0, 12), { kReverbDecay.get(), kReverbTone.get(), kReverbMix.get() });
    }
}

} // namespace openrig
