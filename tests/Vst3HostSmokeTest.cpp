#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    if (argc < 2)
    {
        std::cerr << "Usage: OpenRigVst3HostTest <path-to-.vst3>" << std::endl;
        return 2;
    }

    const juce::String vst3Path(argv[1]);
    std::cout << "[VST3 HOST TEST] Scanning: " << vst3Path << std::endl;

    juce::VST3PluginFormat vst3Format;
    juce::OwnedArray<juce::PluginDescription> descriptions;
    vst3Format.findAllTypesForFile(descriptions, vst3Path);

    if (descriptions.isEmpty())
    {
        std::cerr << "FAILED: No VST3 plugin types found in " << vst3Path << std::endl;
        return 1;
    }

    const auto& desc = *descriptions[0];
    std::cout << "  Name:         " << desc.name << "\n"
              << "  Manufacturer: " << desc.manufacturerName << "\n"
              << "  Category:     " << desc.category << "\n"
              << "  Version:      " << desc.version << "\n"
              << "  Format:       " << desc.pluginFormatName << std::endl;

    juce::String errorMsg;
    auto instance = vst3Format.createInstanceFromDescription(desc, 48000.0, 512, errorMsg);
    if (!instance)
    {
        std::cerr << "FAILED: Could not instantiate VST3: " << errorMsg << std::endl;
        return 1;
    }

    const int paramCount = static_cast<int>(instance->getParameters().size());
    std::cout << "  Parameters:   " << paramCount << std::endl;
    std::cout << "  Programs:     " << instance->getNumPrograms() << std::endl;

    if (paramCount < 40)
    {
        std::cerr << "FAILED: Expected >= 40 parameters, got " << paramCount << std::endl;
        return 1;
    }

    // Verify Amp Model (13, includes Prophesy EL34, EV-5149 & Dumbbell), Comp Mode (includes 1776), Drive Type (includes Unicorn & Octave Fuzz), Mod Type (includes Optical Vibe & Micro)
    int ampSteps = 0;
    bool hasProphesy = false;
    bool hasEv5149 = false;
    bool hasDumbbell = false;
    bool has1776 = false;
    bool hasUnicorn = false;
    bool hasOctaveFuzz = false;
    bool hasOpticalVibe = false;
    bool hasMicro = false;
    for (auto* p : instance->getParameters())
    {
        const auto pName = p->getName(64);
        if (pName == "Amp Model")
        {
            ampSteps = p->getNumSteps();
            std::cout << "  Amp Models (" << ampSteps << "): ";
            for (int i = 0; i < ampSteps; ++i)
            {
                const float norm = (ampSteps > 1) ? static_cast<float>(i) / static_cast<float>(ampSteps - 1) : 0.0f;
                const auto txt = p->getText(norm, 64);
                if (txt == "Prophesy EL34") hasProphesy = true;
                if (txt == "EV-5149") hasEv5149 = true;
                if (txt == "Dumbbell") hasDumbbell = true;
                std::cout << txt << (i + 1 < ampSteps ? ", " : "\n");
            }
        }
        else if (pName == "Comp Mode")
        {
            const int n = p->getNumSteps();
            std::cout << "  Comp Modes (" << n << "): ";
            for (int i = 0; i < n; ++i)
            {
                const float norm = (n > 1) ? static_cast<float>(i) / static_cast<float>(n - 1) : 0.0f;
                const auto txt = p->getText(norm, 64);
                if (txt == "1776") has1776 = true;
                std::cout << txt << (i + 1 < n ? ", " : "\n");
            }
        }
        else if (pName == "Drive Type")
        {
            const int n = p->getNumSteps();
            std::cout << "  Drive Types (" << n << "): ";
            for (int i = 0; i < n; ++i)
            {
                const float norm = (n > 1) ? static_cast<float>(i) / static_cast<float>(n - 1) : 0.0f;
                const auto txt = p->getText(norm, 64);
                if (txt == "Unicorn") hasUnicorn = true;
                if (txt == "Octave Fuzz") hasOctaveFuzz = true;
                std::cout << txt << (i + 1 < n ? ", " : "\n");
            }
        }
        else if (pName == "Mod Type")
        {
            const int n = p->getNumSteps();
            std::cout << "  Mod Types (" << n << "): ";
            for (int i = 0; i < n; ++i)
            {
                const float norm = (n > 1) ? static_cast<float>(i) / static_cast<float>(n - 1) : 0.0f;
                const auto txt = p->getText(norm, 64);
                if (txt == "Optical Vibe") hasOpticalVibe = true;
                if (txt == "Micro") hasMicro = true;
                std::cout << txt << (i + 1 < n ? ", " : "\n");
            }
        }
    }
    if (ampSteps != 13 || !hasProphesy || !hasEv5149 || !hasDumbbell || !has1776 || !hasUnicorn || !hasOctaveFuzz || !hasOpticalVibe || !hasMicro)
    {
        std::cerr << "FAILED: Expected 13 Amp Models (incl. Prophesy EL34, EV-5149 & Dumbbell), 1776, Unicorn, Octave Fuzz, Optical Vibe, and Micro" << std::endl;
        return 1;
    }

    instance->prepareToPlay(48000.0, 512);
    std::cout << "  Latency:      " << instance->getLatencySamples() << " samples" << std::endl;

    // Process 10 blocks of a synthetic guitar chord through the real VST3 binary
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    double totalEnergy = 0.0;

    for (int block = 0; block < 10; ++block)
    {
        for (int i = 0; i < 512; ++i)
        {
            const double t = static_cast<double>(block * 512 + i) / 48000.0;
            const float s = 0.25f * static_cast<float>(
                std::sin(2.0 * 3.14159265358979323846 * 146.83 * t)
              + 0.6 * std::sin(2.0 * 3.14159265358979323846 * 220.0 * t)
            );
            audio.setSample(0, i, s);
            audio.setSample(1, i, s);
        }

        instance->processBlock(audio, midi);

        for (int ch = 0; ch < 2; ++ch)
        {
            const float* p = audio.getReadPointer(ch);
            for (int i = 0; i < 512; ++i)
            {
                if (!std::isfinite(p[i]))
                {
                    std::cerr << "FAILED: Non-finite output from VST3 binary!" << std::endl;
                    return 1;
                }
                totalEnergy += static_cast<double>(p[i]) * static_cast<double>(p[i]);
            }
        }
    }

    const double rms = std::sqrt(totalEnergy / (10.0 * 512.0 * 2.0));
    std::cout << "  Processed RMS: " << rms << std::endl;
    if (rms < 0.005 || rms > 2.0)
    {
        std::cerr << "FAILED: Unexpected processed RMS level: " << rms << std::endl;
        return 1;
    }

    // Verify VST3 state round-trip
    std::cout << "  Testing VST3 state round-trip..." << std::endl;
    juce::MemoryBlock state;
    instance->getStateInformation(state);
    if (state.getSize() == 0)
    {
        std::cerr << "FAILED: Empty state returned by VST3" << std::endl;
        return 1;
    }
    instance->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    std::cout << "  State bytes:  " << state.getSize() << std::endl;

#ifdef OPENRIG_EXAMPLE_NAM_FILE
    // Verify the actual compiled .vst3 binary loads and processes a real .nam WaveNet capture!
    {
        const juce::File namFile(OPENRIG_EXAMPLE_NAM_FILE);
        if (namFile.existsAsFile())
        {
            std::cout << "  Testing live .nam capture load inside VST3: " << namFile.getFileName() << std::endl;
            auto vst3Xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), static_cast<int>(state.getSize()));
            if (vst3Xml != nullptr)
            {
                auto* compElem = vst3Xml->getChildByName("IComponent");
                if (compElem == nullptr)
                {
                    std::cerr << "FAILED: Unexpected VST3 state XML structure" << std::endl;
                    return 1;
                }

                juce::MemoryBlock innerBlock;
                innerBlock.fromBase64Encoding(compElem->getAllSubText());
                auto innerXml = juce::AudioProcessor::getXmlFromBinary(innerBlock.getData(), static_cast<int>(innerBlock.getSize()));
                if (innerXml == nullptr)
                {
                    std::cerr << "FAILED: Could not decode inner OpenRigState XML from VST3 IComponent" << std::endl;
                    return 1;
                }

                innerXml->setAttribute("customNamPath", namFile.getFullPathName());
                juce::MemoryBlock updatedInner;
                juce::AudioProcessor::copyXmlToBinary(*innerXml, updatedInner);
                compElem->deleteAllChildElements();
                compElem->addTextElement(updatedInner.toBase64Encoding());

                juce::MemoryBlock namVst3State;
                juce::AudioProcessor::copyXmlToBinary(*vst3Xml, namVst3State);
                instance->setStateInformation(namVst3State.getData(), static_cast<int>(namVst3State.getSize()));

                // Confirm VST3 kept customNamPath (proves nam::get_dsp succeeded inside the .vst3!)
                juce::MemoryBlock verifyState;
                instance->getStateInformation(verifyState);
                auto verifyVst3Xml = juce::AudioProcessor::getXmlFromBinary(verifyState.getData(), static_cast<int>(verifyState.getSize()));
                auto* verifyComp = verifyVst3Xml ? verifyVst3Xml->getChildByName("IComponent") : nullptr;
                juce::MemoryBlock verifyInnerBlock;
                if (verifyComp != nullptr)
                    verifyInnerBlock.fromBase64Encoding(verifyComp->getAllSubText());
                auto verifyInnerXml = juce::AudioProcessor::getXmlFromBinary(verifyInnerBlock.getData(), static_cast<int>(verifyInnerBlock.getSize()));
                const juce::String loadedPath = verifyInnerXml ? verifyInnerXml->getStringAttribute("customNamPath") : "";
                if (loadedPath != namFile.getFullPathName())
                {
                    std::cerr << "FAILED: VST3 binary failed to load .nam capture! (loadedPath='" << loadedPath << "')" << std::endl;
                    return 1;
                }

                // Process stereo audio through the live .nam capture inside the .vst3!
                double namEnergy = 0.0;
                for (int b = 0; b < 6; ++b)
                {
                    for (int i = 0; i < 512; ++i)
                    {
                        const float s = 0.25f * static_cast<float>(std::sin(2.0 * 3.14159265358979323846 * 196.0 * (b * 512 + i) / 48000.0));
                        audio.setSample(0, i, s);
                        audio.setSample(1, i, s);
                    }
                    instance->processBlock(audio, midi);
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        const float* ptr = audio.getReadPointer(ch);
                        for (int i = 0; i < 512; ++i)
                        {
                            if (!std::isfinite(ptr[i]))
                            {
                                std::cerr << "FAILED: Non-finite output from .nam capture inside VST3!" << std::endl;
                                return 1;
                            }
                            namEnergy += static_cast<double>(ptr[i]) * static_cast<double>(ptr[i]);
                        }
                    }
                }
                const double namRms = std::sqrt(namEnergy / (6.0 * 512.0 * 2.0));
                std::cout << "  NAM VST3 RMS: " << namRms << std::endl;
                if (namRms < 0.001 || namRms > 2.5)
                {
                    std::cerr << "FAILED: Unexpected NAM VST3 RMS: " << namRms << std::endl;
                    return 1;
                }
            }
        }
    }
#endif

    // Verify editor creates and destroys cleanly
    std::cout << "  Testing VST3 editor creation..." << std::endl;
    if (auto editor = std::unique_ptr<juce::AudioProcessorEditor>(instance->createEditorAndMakeActive()))
    {
        std::cout << "  Editor size:  " << editor->getWidth() << "x" << editor->getHeight() << std::endl;
        if (editor->getWidth() < 800 || editor->getHeight() < 500)
        {
            std::cerr << "FAILED: Unexpected editor dimensions" << std::endl;
            return 1;
        }
    }
    else
    {
        std::cerr << "FAILED: VST3 createEditorAndMakeActive() returned nullptr" << std::endl;
        return 1;
    }

    instance->releaseResources();
    std::cout << "\nVST3 HOST SMOKE TEST PASSED!" << std::endl;
    return 0;
}
