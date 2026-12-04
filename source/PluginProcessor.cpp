#include "PluginProcessor.h"
#include "ui/PluginEditor.h"

namespace openrig {

OpenRigAudioProcessor::OpenRigAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , apvts(*this, nullptr, "OpenRigState", params::createParameterLayout())
{
    using namespace params;

    pInputTrim     = apvts.getRawParameterValue(inputTrim);
    pGatePower     = apvts.getRawParameterValue(gatePower);
    pGateThreshold = apvts.getRawParameterValue(gateThreshold);

    pCompPower     = apvts.getRawParameterValue(compPower);
    pCompMode      = apvts.getRawParameterValue(compMode);
    pCompSustain   = apvts.getRawParameterValue(compSustain);
    pCompLevel     = apvts.getRawParameterValue(compLevel);

    pDrivePower    = apvts.getRawParameterValue(drivePower);
    pDriveType     = apvts.getRawParameterValue(driveType);
    pDriveGain     = apvts.getRawParameterValue(driveGain);
    pDriveTone     = apvts.getRawParameterValue(driveTone);
    pDriveLevel    = apvts.getRawParameterValue(driveLevel);

    pAmpPower      = apvts.getRawParameterValue(ampPower);
    pAmpModel      = apvts.getRawParameterValue(ampModel);
    pAmpGain       = apvts.getRawParameterValue(ampGain);
    pAmpBass       = apvts.getRawParameterValue(ampBass);
    pAmpMid        = apvts.getRawParameterValue(ampMid);
    pAmpTreble     = apvts.getRawParameterValue(ampTreble);
    pAmpPresence   = apvts.getRawParameterValue(ampPresence);
    pAmpMaster     = apvts.getRawParameterValue(ampMaster);
    pAmpBright     = apvts.getRawParameterValue(ampBright);

    pCabPower      = apvts.getRawParameterValue(cabPower);
    pCabModel      = apvts.getRawParameterValue(cabModel);
    pCabMicPos     = apvts.getRawParameterValue(cabMicPos);
    pCabLowCut     = apvts.getRawParameterValue(cabLowCut);
    pCabHighCut    = apvts.getRawParameterValue(cabHighCut);
    pCabRoom       = apvts.getRawParameterValue(cabRoom);

    pModPower      = apvts.getRawParameterValue(modPower);
    pModType       = apvts.getRawParameterValue(modType);
    pModRate       = apvts.getRawParameterValue(modRate);
    pModDepth      = apvts.getRawParameterValue(modDepth);
    pModMix        = apvts.getRawParameterValue(modMix);

    pDelayPower    = apvts.getRawParameterValue(delayPower);
    pDelayType     = apvts.getRawParameterValue(delayType);
    pDelayTime     = apvts.getRawParameterValue(delayTime);
    pDelaySync     = apvts.getRawParameterValue(delaySync);
    pDelayFeedback = apvts.getRawParameterValue(delayFeedback);
    pDelayMix      = apvts.getRawParameterValue(delayMix);

    pReverbPower   = apvts.getRawParameterValue(reverbPower);
    pReverbType    = apvts.getRawParameterValue(reverbType);
    pReverbDecay   = apvts.getRawParameterValue(reverbDecay);
    pReverbTone    = apvts.getRawParameterValue(reverbTone);
    pReverbMix     = apvts.getRawParameterValue(reverbMix);

    pOutputLevel   = apvts.getRawParameterValue(outputLevel);
    pLimiterPower  = apvts.getRawParameterValue(limiterPower);

    apvts.addParameterListener(cabModel, this);
    refreshUserPresets();
}

OpenRigAudioProcessor::~OpenRigAudioProcessor()
{
    apvts.removeParameterListener(params::cabModel, this);
    cancelPendingUpdate();
}

void OpenRigAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engine.prepare(sampleRate, samplesPerBlock);
    engine.getCabinetSim().syncModelIfNeeded(static_cast<int>(std::lround(pCabModel->load())));
    setLatencySamples(juce::roundToInt(engine.getLatencyInSamples()));
}

void OpenRigAudioProcessor::releaseResources()
{
    engine.reset();
}

bool OpenRigAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto inSet = layouts.getMainInputChannelSet();
    const auto outSet = layouts.getMainOutputChannelSet();

    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;

    if (inSet != juce::AudioChannelSet::mono() && inSet != juce::AudioChannelSet::stereo())
        return false;

    // Allow Mono->Mono, Mono->Stereo, and Stereo->Stereo
    if (inSet == juce::AudioChannelSet::stereo() && outSet == juce::AudioChannelSet::mono())
        return false;

    return true;
}

dsp::RigParameters OpenRigAudioProcessor::readParametersFromAtomics(double hostBpm) const noexcept
{
    dsp::RigParameters r;
    r.inputTrimDb     = pInputTrim->load(std::memory_order_relaxed);
    r.gatePower       = pGatePower->load(std::memory_order_relaxed) >= 0.5f;
    r.gateThresholdDb = pGateThreshold->load(std::memory_order_relaxed);

    r.compPower       = pCompPower->load(std::memory_order_relaxed) >= 0.5f;
    r.compMode        = static_cast<int>(std::lround(pCompMode->load(std::memory_order_relaxed)));
    r.compSustain     = pCompSustain->load(std::memory_order_relaxed);
    r.compLevelDb     = pCompLevel->load(std::memory_order_relaxed);

    r.drivePower      = pDrivePower->load(std::memory_order_relaxed) >= 0.5f;
    r.driveType       = static_cast<int>(std::lround(pDriveType->load(std::memory_order_relaxed)));
    r.driveGain       = pDriveGain->load(std::memory_order_relaxed);
    r.driveTone       = pDriveTone->load(std::memory_order_relaxed);
    r.driveLevelDb    = pDriveLevel->load(std::memory_order_relaxed);

    r.amp.enabled     = pAmpPower->load(std::memory_order_relaxed) >= 0.5f;
    r.amp.model       = static_cast<int>(std::lround(pAmpModel->load(std::memory_order_relaxed)));
    r.amp.gain        = pAmpGain->load(std::memory_order_relaxed);
    r.amp.bass        = pAmpBass->load(std::memory_order_relaxed);
    r.amp.mid         = pAmpMid->load(std::memory_order_relaxed);
    r.amp.treble      = pAmpTreble->load(std::memory_order_relaxed);
    r.amp.presence    = pAmpPresence->load(std::memory_order_relaxed);
    r.amp.master      = pAmpMaster->load(std::memory_order_relaxed);
    r.amp.bright      = pAmpBright->load(std::memory_order_relaxed) >= 0.5f;

    r.cab.enabled     = pCabPower->load(std::memory_order_relaxed) >= 0.5f;
    r.cab.model       = static_cast<int>(std::lround(pCabModel->load(std::memory_order_relaxed)));
    r.cab.micPos      = pCabMicPos->load(std::memory_order_relaxed);
    r.cab.lowCut      = pCabLowCut->load(std::memory_order_relaxed);
    r.cab.highCut     = pCabHighCut->load(std::memory_order_relaxed);
    r.cab.roomPct     = pCabRoom->load(std::memory_order_relaxed);

    r.mod.enabled     = pModPower->load(std::memory_order_relaxed) >= 0.5f;
    r.mod.type        = static_cast<int>(std::lround(pModType->load(std::memory_order_relaxed)));
    r.mod.rateHz      = pModRate->load(std::memory_order_relaxed);
    r.mod.depthPct    = pModDepth->load(std::memory_order_relaxed);
    r.mod.mixPct      = pModMix->load(std::memory_order_relaxed);

    r.delay.enabled     = pDelayPower->load(std::memory_order_relaxed) >= 0.5f;
    r.delay.type        = static_cast<int>(std::lround(pDelayType->load(std::memory_order_relaxed)));
    r.delay.timeMs      = pDelayTime->load(std::memory_order_relaxed);
    r.delay.tempoSync   = pDelaySync->load(std::memory_order_relaxed) >= 0.5f;
    r.delay.hostBpm     = hostBpm;
    r.delay.feedbackPct = pDelayFeedback->load(std::memory_order_relaxed);
    r.delay.mixPct      = pDelayMix->load(std::memory_order_relaxed);

    r.reverb.enabled  = pReverbPower->load(std::memory_order_relaxed) >= 0.5f;
    r.reverb.type     = static_cast<int>(std::lround(pReverbType->load(std::memory_order_relaxed)));
    r.reverb.decayPct = pReverbDecay->load(std::memory_order_relaxed);
    r.reverb.tonePct  = pReverbTone->load(std::memory_order_relaxed);
    r.reverb.mixPct   = pReverbMix->load(std::memory_order_relaxed);

    r.outputLevelDb   = pOutputLevel->load(std::memory_order_relaxed);
    r.limiterPower    = pLimiterPower->load(std::memory_order_relaxed) >= 0.5f;
    return r;
}

void OpenRigAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    midiMessages.clear();

    double bpm = 120.0;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                bpm = *b;
    }

    const auto totalIn = getTotalNumInputChannels();
    const auto totalOut = getTotalNumOutputChannels();
    for (int ch = totalIn; ch < totalOut; ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    const auto rigParams = readParametersFromAtomics(bpm);
    engine.process(buffer, rigParams);
}

juce::AudioProcessorEditor* OpenRigAudioProcessor::createEditor()
{
    return new OpenRigAudioProcessorEditor(*this);
}

int OpenRigAudioProcessor::getNumPrograms()
{
    return static_cast<int>(getFactoryPresets().size());
}

int OpenRigAudioProcessor::getCurrentProgram()
{
    return currentProgramIndex;
}

void OpenRigAudioProcessor::setCurrentProgram(int index)
{
    const auto& presets = getFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return;

    currentProgramIndex = index;
    activeUserPresetPath.clear();
    clearNamModel();
    applyPresetToState(apvts, presets[static_cast<size_t>(index)]);
}

const juce::String OpenRigAudioProcessor::getProgramName(int index)
{
    const auto& presets = getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return {};
}

void OpenRigAudioProcessor::changeProgramName(int, const juce::String&) {}

void OpenRigAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("programIndex", currentProgramIndex, nullptr);
    state.setProperty("customIrPath", customIrPath, nullptr);
    state.setProperty("customNamPath", customNamPath, nullptr);
    state.setProperty("activeUserPresetPath", activeUserPresetPath, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void OpenRigAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml(*xml);
            currentProgramIndex = static_cast<int>(tree.getProperty("programIndex", 0));
            const juce::String irPath = tree.getProperty("customIrPath", "").toString();
            const juce::String namPath = tree.getProperty("customNamPath", "").toString();
            activeUserPresetPath = tree.getProperty("activeUserPresetPath", "").toString();
            apvts.replaceState(tree);

            if (irPath.isNotEmpty() && juce::File(irPath).existsAsFile())
                loadCustomIr(juce::File(irPath));
            else
            {
                customIrPath.clear();
                engine.getCabinetSim().clearCustomIr(static_cast<int>(std::lround(pCabModel->load())));
            }

            if (namPath.isNotEmpty() && juce::File(namPath).existsAsFile())
                loadNamModel(juce::File(namPath));
            else
                clearNamModel();
        }
    }
}

bool OpenRigAudioProcessor::loadCustomIr(const juce::File& file)
{
    if (engine.getCabinetSim().loadCustomIrFile(file))
    {
        customIrPath = file.getFullPathName();
        return true;
    }
    return false;
}

void OpenRigAudioProcessor::clearCustomIr()
{
    customIrPath.clear();
    engine.getCabinetSim().clearCustomIr(static_cast<int>(std::lround(pCabModel->load())));
}

bool OpenRigAudioProcessor::loadNamModel(const juce::File& file)
{
    if (engine.getNamAmp().loadNamFile(file))
    {
        customNamPath = file.getFullPathName();
        return true;
    }
    return false;
}

void OpenRigAudioProcessor::clearNamModel()
{
    customNamPath.clear();
    engine.getNamAmp().clearNam();
}

juce::File OpenRigAudioProcessor::getUserPresetsDirectory()
{
    auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                   .getChildFile("OpenRig Presets");
    if (!dir.exists())
        dir.createDirectory();
    return dir;
}

void OpenRigAudioProcessor::refreshUserPresets()
{
    userPresetFiles.clear();
    const auto dir = getUserPresetsDirectory();
    if (!dir.isDirectory())
        return;

    juce::Array<juce::File> found;
    dir.findChildFiles(found, juce::File::findFiles, false, "*.openrig;*.xml");
    found.sort();

    userPresetFiles.reserve(static_cast<size_t>(found.size()));
    for (const auto& f : found)
        userPresetFiles.push_back(f);
}

bool OpenRigAudioProcessor::loadUserPreset(int userIndex)
{
    if (userIndex < 0 || userIndex >= static_cast<int>(userPresetFiles.size()))
        return false;
    return loadPresetFromFile(userPresetFiles[static_cast<size_t>(userIndex)]);
}

bool OpenRigAudioProcessor::savePresetToFile(const juce::File& file)
{
    file.getParentDirectory().createDirectory();
    auto state = apvts.copyState();
    state.setProperty("customIrPath", customIrPath, nullptr);
    state.setProperty("customNamPath", customNamPath, nullptr);
    if (auto xml = state.createXml())
    {
        if (xml->writeTo(file))
        {
            activeUserPresetPath = file.getFullPathName();
            refreshUserPresets();
            return true;
        }
    }
    return false;
}

bool OpenRigAudioProcessor::loadPresetFromFile(const juce::File& file)
{
    if (auto xml = juce::XmlDocument::parse(file))
    {
        if (xml->hasTagName(apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml(*xml);
            const juce::String irPath = tree.getProperty("customIrPath", "").toString();
            const juce::String namPath = tree.getProperty("customNamPath", "").toString();
            apvts.replaceState(tree);
            activeUserPresetPath = file.getFullPathName();
            if (irPath.isNotEmpty() && juce::File(irPath).existsAsFile())
                loadCustomIr(juce::File(irPath));
            else
                clearCustomIr();

            if (namPath.isNotEmpty() && juce::File(namPath).existsAsFile())
                loadNamModel(juce::File(namPath));
            else
                clearNamModel();
            return true;
        }
    }
    return false;
}

void OpenRigAudioProcessor::parameterChanged(const juce::String& parameterID, float)
{
    if (parameterID == params::cabModel)
        triggerAsyncUpdate();
}

void OpenRigAudioProcessor::handleAsyncUpdate()
{
    engine.getCabinetSim().syncModelIfNeeded(static_cast<int>(std::lround(pCabModel->load())));
}

} // namespace openrig

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new openrig::OpenRigAudioProcessor();
}
