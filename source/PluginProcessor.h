#pragma once

#include "Parameters.h"
#include "Presets.h"
#include "dsp/GuitarRigEngine.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace openrig {

class OpenRigAudioProcessor final
    : public juce::AudioProcessor
    , private juce::AudioProcessorValueTreeState::Listener
    , private juce::AsyncUpdater
{
public:
    OpenRigAudioProcessor();
    ~OpenRigAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "OpenRig Guitar Studio"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    dsp::GuitarRigEngine& getRigEngine() noexcept { return engine; }
    const dsp::GuitarRigEngine& getRigEngine() const noexcept { return engine; }

    bool loadCustomIr(const juce::File& file);
    void clearCustomIr();
    juce::String getCustomIrPath() const { return customIrPath; }

    bool loadNamModel(const juce::File& file);
    void clearNamModel();
    juce::String getCustomNamPath() const { return customNamPath; }

    static juce::File getUserPresetsDirectory();
    void refreshUserPresets();
    const std::vector<juce::File>& getUserPresetFiles() const noexcept { return userPresetFiles; }
    bool loadUserPreset(int userIndex);
    juce::String getActiveUserPresetPath() const { return activeUserPresetPath; }

    bool savePresetToFile(const juce::File& file);
    bool loadPresetFromFile(const juce::File& file);

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void handleAsyncUpdate() override;

    dsp::RigParameters readParametersFromAtomics(double hostBpm) const noexcept;

    juce::AudioProcessorValueTreeState apvts;
    dsp::GuitarRigEngine engine;

    int currentProgramIndex = 0;
    juce::String customIrPath;
    juce::String customNamPath;
    juce::String activeUserPresetPath;
    std::vector<juce::File> userPresetFiles;

    // Cached atomic pointers for lock-free audio thread parameter access
    std::atomic<float>* pInputTrim = nullptr;
    std::atomic<float>* pGatePower = nullptr;
    std::atomic<float>* pGateThreshold = nullptr;

    std::atomic<float>* pCompPower = nullptr;
    std::atomic<float>* pCompMode = nullptr;
    std::atomic<float>* pCompSustain = nullptr;
    std::atomic<float>* pCompLevel = nullptr;

    std::atomic<float>* pDrivePower = nullptr;
    std::atomic<float>* pDriveType = nullptr;
    std::atomic<float>* pDriveGain = nullptr;
    std::atomic<float>* pDriveTone = nullptr;
    std::atomic<float>* pDriveLevel = nullptr;

    std::atomic<float>* pAmpPower = nullptr;
    std::atomic<float>* pAmpModel = nullptr;
    std::atomic<float>* pAmpGain = nullptr;
    std::atomic<float>* pAmpBass = nullptr;
    std::atomic<float>* pAmpMid = nullptr;
    std::atomic<float>* pAmpTreble = nullptr;
    std::atomic<float>* pAmpPresence = nullptr;
    std::atomic<float>* pAmpMaster = nullptr;
    std::atomic<float>* pAmpBright = nullptr;

    std::atomic<float>* pCabPower = nullptr;
    std::atomic<float>* pCabModel = nullptr;
    std::atomic<float>* pCabMicPos = nullptr;
    std::atomic<float>* pCabLowCut = nullptr;
    std::atomic<float>* pCabHighCut = nullptr;
    std::atomic<float>* pCabRoom = nullptr;

    std::atomic<float>* pModPower = nullptr;
    std::atomic<float>* pModType = nullptr;
    std::atomic<float>* pModRate = nullptr;
    std::atomic<float>* pModDepth = nullptr;
    std::atomic<float>* pModMix = nullptr;

    std::atomic<float>* pDelayPower = nullptr;
    std::atomic<float>* pDelayType = nullptr;
    std::atomic<float>* pDelayTime = nullptr;
    std::atomic<float>* pDelaySync = nullptr;
    std::atomic<float>* pDelayFeedback = nullptr;
    std::atomic<float>* pDelayMix = nullptr;

    std::atomic<float>* pReverbPower = nullptr;
    std::atomic<float>* pReverbType = nullptr;
    std::atomic<float>* pReverbDecay = nullptr;
    std::atomic<float>* pReverbTone = nullptr;
    std::atomic<float>* pReverbMix = nullptr;

    std::atomic<float>* pOutputLevel = nullptr;
    std::atomic<float>* pLimiterPower = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenRigAudioProcessor)
};

} // namespace openrig
