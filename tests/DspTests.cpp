#include "PluginProcessor.h"
#include "ui/PluginEditor.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {

void expect(bool cond, const char* msg)
{
    if (!cond)
        throw std::runtime_error(std::string("ASSERTION FAILED: ") + msg);
}

void fillGuitarPluck(juce::AudioBuffer<float>& buf, double sr, double freqHz, float amp = 0.25f)
{
    const int n = buf.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        const double t = static_cast<double>(i) / sr;
        const float env = static_cast<float>(std::exp(-t * 2.5));
        const float s = amp * env * (
            0.70f * std::sin(2.0 * openrig::dsp::kPi * freqHz * t)
          + 0.22f * std::sin(2.0 * openrig::dsp::kPi * freqHz * 2.0 * t)
          + 0.08f * std::sin(2.0 * openrig::dsp::kPi * freqHz * 3.0 * t)
        );
        for (int ch = 0; ch < buf.getNumChannels(); ++ch)
            buf.setSample(ch, i, s);
    }
}

void assertFiniteBuffer(const juce::AudioBuffer<float>& buf, const char* ctx)
{
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
    {
        const float* ptr = buf.getReadPointer(ch);
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            if (!std::isfinite(ptr[i]))
                throw std::runtime_error(std::string("Non-finite sample detected in ") + ctx);
        }
    }
}

float bufferRms(const juce::AudioBuffer<float>& buf)
{
    double sum = 0.0;
    int count = 0;
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
    {
        const float* ptr = buf.getReadPointer(ch);
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            sum += static_cast<double>(ptr[i]) * static_cast<double>(ptr[i]);
            ++count;
        }
    }
    return count > 0 ? static_cast<float>(std::sqrt(sum / count)) : 0.0f;
}

void testAllPresetsAndSampleRates()
{
    const int expectedPresets = static_cast<int>(openrig::getFactoryPresets().size());
    std::cout << "[TEST] All " << expectedPresets << " factory presets across 44.1k / 48k / 96k..." << std::endl;
    expect(expectedPresets >= 30, "Expected at least 30 factory presets");

    const double rates[] = { 44100.0, 48000.0, 96000.0 };

    for (double sr : rates)
    {
        openrig::OpenRigAudioProcessor proc;
        proc.prepareToPlay(sr, 512);
        expect(proc.getLatencySamples() >= 0, "Latency should be non-negative");

        const int numPresets = proc.getNumPrograms();
        expect(numPresets == expectedPresets, "Program count mismatch");

        for (int p = 0; p < numPresets; ++p)
        {
            proc.setCurrentProgram(p);
            juce::AudioBuffer<float> buf(2, 512);
            juce::MidiBuffer midi;

            float peakRms = 0.0f;
            for (int b = 0; b < 8; ++b)
            {
                fillGuitarPluck(buf, sr, 196.0, 0.30f);
                proc.processBlock(buf, midi);
                assertFiniteBuffer(buf, "preset processing");
                peakRms = std::max(peakRms, bufferRms(buf));
            }
            expect(peakRms > 0.005f, "Preset produced near-silent output");
            expect(peakRms < 2.0f, "Preset produced runaway output");
        }
    }
}

void testAllAmpsAndCabs()
{
    const int numAmps = openrig::params::ampModels().size();
    const int numCabs = openrig::params::cabModels().size();
    std::cout << "[TEST] All " << numAmps << " amp models and all " << numCabs << " cab models..." << std::endl;
    expect(numAmps == 13, "Expected exactly 13 amp models");
    expect(numCabs == 8, "Expected exactly 8 cab models");
    const double sr = 48000.0;
    openrig::dsp::TubeAmp amp;
    amp.prepare(sr, 512);

    for (int m = 0; m < numAmps; ++m)
    {
        openrig::dsp::TubeAmp::Settings s;
        s.enabled = true;
        s.model = m;
        s.gain = 6.5f;
        s.master = 6.5f;

        std::vector<float> buf(512);
        for (int i = 0; i < 512; ++i)
            buf[static_cast<size_t>(i)] = 0.25f * static_cast<float>(std::sin(2.0 * openrig::dsp::kPi * 220.0 * i / sr));

        amp.processMono(buf.data(), 512, s);
        double energy = 0.0;
        for (float v : buf)
        {
            expect(std::isfinite(v), "Non-finite output from TubeAmp model");
            energy += static_cast<double>(v) * static_cast<double>(v);
        }
        expect(std::sqrt(energy / 512.0) > 0.02, "Amp model produced silent output");
    }

    openrig::dsp::CabinetSim cab;
    cab.prepare(sr, 512);
    for (int c = 0; c < openrig::params::cabModels().size(); ++c)
    {
        cab.syncModelIfNeeded(c);
        openrig::dsp::CabinetSim::Settings cs;
        cs.enabled = true;
        cs.model = c;

        juce::AudioBuffer<float> stereo(2, 512);
        fillGuitarPluck(stereo, sr, 220.0, 0.35f);
        cab.processStereo(stereo, 512, cs);
        assertFiniteBuffer(stereo, "CabinetSim model");
        expect(bufferRms(stereo) > 0.005f, "Cab model produced silent output");
    }
}

void testAutoWahAndRotary()
{
    std::cout << "[TEST] Auto-Wah envelope filter and Rotary Speaker modulation..." << std::endl;
    const double sr = 48000.0;

    openrig::dsp::CompressorPedal pedal;
    pedal.prepare(sr);
    double wahEnergy = 0.0;
    for (int i = 0; i < 2048; ++i)
    {
        const float x = 0.35f * static_cast<float>(std::sin(2.0 * openrig::dsp::kPi * 330.0 * i / sr));
        const float y = pedal.processSample(x, true, 3, 70.0f, 0.0f);
        expect(std::isfinite(y), "Auto-Wah produced non-finite sample");
        wahEnergy += static_cast<double>(y) * static_cast<double>(y);
    }
    expect(std::sqrt(wahEnergy / 2048.0) > 0.02, "Auto-Wah produced near-silent output");

    openrig::dsp::ModulationRack mod;
    mod.prepare(sr, 512);
    openrig::dsp::ModulationRack::Settings ms;
    ms.enabled = true;
    ms.type = 3; // Rotary Speaker
    ms.rateHz = 4.5f;
    ms.depthPct = 75.0f;
    ms.mixPct = 80.0f;

    juce::AudioBuffer<float> stereo(2, 512);
    fillGuitarPluck(stereo, sr, 330.0, 0.35f);
    mod.processStereo(stereo, 512, ms);
    assertFiniteBuffer(stereo, "Rotary Speaker");
    expect(bufferRms(stereo) > 0.02f, "Rotary speaker produced near-silent output");

    // Verify stereo width (L != R due to dual-mic rotary horn/drum phase offset)
    double diffEnergy = 0.0;
    for (int i = 0; i < 512; ++i)
    {
        const float d = stereo.getSample(0, i) - stereo.getSample(1, i);
        diffEnergy += static_cast<double>(d) * static_cast<double>(d);
    }
    expect(std::sqrt(diffEnergy / 512.0) > 0.005, "Rotary speaker did not create stereo spread");
}

void testUnicornAnd1776()
{
    std::cout << "[TEST] 1776 FET compressor and Unicorn (Centaur-style) overdrive..." << std::endl;
    const double sr = 48000.0;

    // 1776 FET compressor (mode 4): verify strong transient triggers > 3 dB gain reduction & finite output
    openrig::dsp::CompressorPedal fet1776;
    fet1776.prepare(sr);
    double fetEnergy = 0.0;
    float maxGr = 0.0f;
    for (int i = 0; i < 2048; ++i)
    {
        const float x = 0.45f * static_cast<float>(std::sin(2.0 * openrig::dsp::kPi * 220.0 * i / sr));
        const float y = fet1776.processSample(x, true, 4, 65.0f, 0.0f);
        expect(std::isfinite(y), "1776 FET produced non-finite sample");
        fetEnergy += static_cast<double>(y) * static_cast<double>(y);
        maxGr = std::max(maxGr, fet1776.getGainReductionDb());
    }
    expect(maxGr > 3.0f, "1776 FET did not apply expected gain reduction on loud input");
    expect(std::sqrt(fetEnergy / 2048.0) > 0.05, "1776 FET produced near-silent output");

    // Unicorn Centaur-style drive (type 4): verify clean boost at low gain & harmonic saturation at high gain
    openrig::dsp::DrivePedal unicorn;
    unicorn.prepare(sr);
    unicorn.updateParameters(4, 60.0f);

    std::vector<float> out(1024);
    for (int i = 0; i < 1024; ++i)
    {
        const float x = 0.25f * static_cast<float>(std::sin(2.0 * openrig::dsp::kPi * 220.0 * i / sr));
        out[static_cast<size_t>(i)] = unicorn.processSample(x, true, 4, 75.0f, 0.0f);
        expect(std::isfinite(out[static_cast<size_t>(i)]), "Unicorn produced non-finite sample");
    }

    double re3 = 0.0, im3 = 0.0;
    for (int i = 256; i < 1024; ++i)
    {
        const double ph = 2.0 * openrig::dsp::kPi * 660.0 * i / sr;
        re3 += out[static_cast<size_t>(i)] * std::cos(ph);
        im3 += out[static_cast<size_t>(i)] * std::sin(ph);
    }
    const double h3Mag = std::hypot(re3, im3) / 768.0;
    expect(h3Mag > 0.01, "Unicorn overdrive did not generate expected germanium harmonics");
}

void testOctaveFuzzAndOpticalVibe()
{
    std::cout << "[TEST] Octave Fuzz (Octavia) 2nd-harmonic octave-up and Optical Vibe (Uni-Vibe)..." << std::endl;
    const double sr = 48000.0;

    // Octave Fuzz (type 5): verify strong 2nd harmonic (440 Hz octave-up from 220 Hz input)
    openrig::dsp::DrivePedal oct;
    oct.prepare(sr);
    oct.updateParameters(5, 65.0f);

    std::vector<float> out(1024);
    for (int i = 0; i < 1024; ++i)
    {
        const float x = 0.25f * static_cast<float>(std::sin(2.0 * openrig::dsp::kPi * 220.0 * i / sr));
        out[static_cast<size_t>(i)] = oct.processSample(x, true, 5, 70.0f, 0.0f);
        expect(std::isfinite(out[static_cast<size_t>(i)]), "Octave Fuzz produced non-finite sample");
    }

    double re2 = 0.0, im2 = 0.0;
    for (int i = 256; i < 1024; ++i)
    {
        const double ph = 2.0 * openrig::dsp::kPi * 440.0 * i / sr;
        re2 += out[static_cast<size_t>(i)] * std::cos(ph);
        im2 += out[static_cast<size_t>(i)] * std::sin(ph);
    }
    const double h2Mag = std::hypot(re2, im2) / 768.0;
    expect(h2Mag > 0.03, "Octave Fuzz did not generate expected octave-up 2nd harmonic");

    // Optical Vibe (type 4): verify stereo photocell swirl & finite output
    openrig::dsp::ModulationRack mod;
    mod.prepare(sr, 512);
    openrig::dsp::ModulationRack::Settings ms;
    ms.enabled = true;
    ms.type = 4; // Optical Vibe
    ms.rateHz = 2.2f;
    ms.depthPct = 72.0f;
    ms.mixPct = 65.0f;

    juce::AudioBuffer<float> stereo(2, 512);
    fillGuitarPluck(stereo, sr, 330.0, 0.35f);
    mod.processStereo(stereo, 512, ms);
    assertFiniteBuffer(stereo, "Optical Vibe");
    expect(bufferRms(stereo) > 0.02f, "Optical Vibe produced near-silent output");

    double diffEnergy = 0.0;
    for (int i = 0; i < 512; ++i)
    {
        const float d = stereo.getSample(0, i) - stereo.getSample(1, i);
        diffEnergy += static_cast<double>(d) * static_cast<double>(d);
    }
    expect(std::sqrt(diffEnergy / 512.0) > 0.002, "Optical Vibe did not produce stereo swirl");
}

void testEv5149AndMicroPitch()
{
    std::cout << "[TEST] EV-5149 (5150 cold-clipper amp) and Micro (Eventide MicroPitch stereo detuner)..." << std::endl;
    const double sr = 48000.0;

    // EV-5149 (model 11): verify rich asymmetric 2nd + 3rd harmonics without runaway or fizz
    openrig::dsp::TubeAmp amp;
    amp.prepare(sr, 1024);
    openrig::dsp::TubeAmp::Settings s;
    s.enabled = true;
    s.model = 11; // EV-5149
    s.gain = 6.5f;
    s.mid = 6.8f;
    s.master = 7.2f;
    s.bright = true;

    std::vector<float> buf(1024);
    for (int i = 0; i < 1024; ++i)
        buf[static_cast<size_t>(i)] = 0.25f * static_cast<float>(std::sin(2.0 * openrig::dsp::kPi * 220.0 * i / sr));
    amp.processMono(buf.data(), 1024, s);

    double re2 = 0.0, im2 = 0.0, re3 = 0.0, im3 = 0.0;
    for (int i = 256; i < 1024; ++i)
    {
        expect(std::isfinite(buf[static_cast<size_t>(i)]), "EV-5149 produced non-finite sample");
        const double ph2 = 2.0 * openrig::dsp::kPi * 440.0 * i / sr;
        const double ph3 = 2.0 * openrig::dsp::kPi * 660.0 * i / sr;
        re2 += buf[static_cast<size_t>(i)] * std::cos(ph2);
        im2 += buf[static_cast<size_t>(i)] * std::sin(ph2);
        re3 += buf[static_cast<size_t>(i)] * std::cos(ph3);
        im3 += buf[static_cast<size_t>(i)] * std::sin(ph3);
    }
    const double h2Mag = std::hypot(re2, im2) / 768.0;
    const double h3Mag = std::hypot(re3, im3) / 768.0;
    expect(h2Mag > 0.008 && h3Mag > 0.015, "EV-5149 cold-clipper did not generate expected even+odd harmonic blend");

    // Micro (Eventide MicroPitch, type 5): verify wide stereo detune difference L != R & clean output
    openrig::dsp::ModulationRack mod;
    mod.prepare(sr, 512);
    openrig::dsp::ModulationRack::Settings ms;
    ms.enabled = true;
    ms.type = 5; // Micro
    ms.rateHz = 2.2f;
    ms.depthPct = 42.0f;
    ms.mixPct = 48.0f;

    juce::AudioBuffer<float> stereo(2, 512);
    double diffEnergy = 0.0;
    for (int b = 0; b < 4; ++b)
    {
        fillGuitarPluck(stereo, sr, 220.0, 0.35f);
        mod.processStereo(stereo, 512, ms);
        assertFiniteBuffer(stereo, "Micro pitch detuner");
        for (int i = 0; i < 512; ++i)
        {
            const float d = stereo.getSample(0, i) - stereo.getSample(1, i);
            diffEnergy += static_cast<double>(d) * static_cast<double>(d);
        }
    }
    expect(bufferRms(stereo) > 0.02f, "Micro produced near-silent output");
    expect(std::sqrt(diffEnergy / (4.0 * 512.0)) > 0.01, "Micro did not create wide stereo L/R detune spread");

    // Dumbbell (model 12): verify responsive clean/edge-of-breakup output & Not John / Its True They Sad presets
    openrig::dsp::TubeAmp dumbbell;
    dumbbell.prepare(sr, 512);
    openrig::dsp::TubeAmp::Settings ds;
    ds.enabled = true;
    ds.model = 12; // Dumbbell
    ds.gain = 4.6f;
    ds.mid = 6.8f;
    ds.master = 7.2f;
    ds.bright = true;
    std::vector<float> dbuf(512);
    for (int i = 0; i < 512; ++i)
        dbuf[static_cast<size_t>(i)] = 0.25f * static_cast<float>(std::sin(2.0 * openrig::dsp::kPi * 220.0 * i / sr));
    dumbbell.processMono(dbuf.data(), 512, ds);
    double dEnergy = 0.0;
    for (float v : dbuf)
    {
        expect(std::isfinite(v), "Dumbbell produced non-finite sample");
        dEnergy += static_cast<double>(v) * static_cast<double>(v);
    }
    expect(std::sqrt(dEnergy / 512.0) > 0.05, "Dumbbell produced near-silent output");

    const auto& presets = openrig::getFactoryPresets();
    bool hasNotJohn = false, hasItsTrue = false, hasRemoved = false;
    for (const auto& pr : presets)
    {
        if (pr.name == "Not John") hasNotJohn = true;
        if (pr.name == "Its True They Sad" && pr.category == "High Gain") hasItsTrue = true;
        if (pr.name == "Unicorn + 1776 Studio Lead") hasRemoved = true;
    }
    expect(hasNotJohn && hasItsTrue && !hasRemoved, "Factory preset list mismatch for Not John / Its True They Sad / removed preset");
}

void testNeuralAmpModeler()
{
    std::cout << "[TEST] Neural Amp Modeler (.nam) loading, processing (48k & 44.1k resampled), and state restore..." << std::endl;
#ifdef OPENRIG_EXAMPLE_NAM_DIR
    const juce::File namDir(OPENRIG_EXAMPLE_NAM_DIR);
    const char* files[] = { "wavenet.nam", "lstm.nam", "A2.nam" };

    for (const char* fname : files)
    {
        const juce::File f = namDir.getChildFile(fname);
        expect(f.existsAsFile(), "Example .nam capture file missing");

        for (double sr : { 48000.0, 44100.0 })
        {
            openrig::OpenRigAudioProcessor proc;
            proc.prepareToPlay(sr, 512);
            expect(proc.loadNamModel(f), "Failed to load .nam capture");
            expect(proc.getRigEngine().getNamAmp().isLoaded(), "NAM amp did not report loaded");

            juce::AudioBuffer<float> buf(2, 512);
            juce::MidiBuffer midi;
            float peakRms = 0.0f;
            for (int b = 0; b < 6; ++b)
            {
                fillGuitarPluck(buf, sr, 196.0, 0.30f);
                proc.processBlock(buf, midi);
                assertFiniteBuffer(buf, "NAM processing");
                peakRms = std::max(peakRms, bufferRms(buf));
            }
            expect(peakRms > 0.001f && peakRms < 2.5f, "NAM capture produced unexpected output RMS");
        }
    }

    // Verify state save/restore preserves loaded .nam file
    const juce::File wavenetFile = namDir.getChildFile("wavenet.nam");
    openrig::OpenRigAudioProcessor procA;
    procA.prepareToPlay(48000.0, 256);
    expect(procA.loadNamModel(wavenetFile), "Failed to load wavenet.nam for state test");
    juce::MemoryBlock state;
    procA.getStateInformation(state);

    openrig::OpenRigAudioProcessor procB;
    procB.prepareToPlay(48000.0, 256);
    procB.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    expect(procB.getRigEngine().getNamAmp().isLoaded(), "Restored processor did not reload .nam capture");
    expect(procB.getCustomNamPath() == wavenetFile.getFullPathName(), "Restored customNamPath mismatch");
#endif
}

void testUserPresetsFolderAndPrefix()
{
    std::cout << "[TEST] User presets save to Documents/OpenRig Presets, [User] prefix, and reload..." << std::endl;
    const auto userDir = openrig::OpenRigAudioProcessor::getUserPresetsDirectory();
    expect(userDir.isDirectory(), "User presets directory Documents/OpenRig Presets was not created");
    expect(userDir.getFileName() == "OpenRig Presets", "Unexpected user presets folder name");

    const auto testFile = userDir.getChildFile("__OpenRigUnitTestPreset.openrig");
    struct Cleanup {
        juce::File f;
        ~Cleanup() { f.deleteFile(); }
    } cleanup { testFile };

    openrig::OpenRigAudioProcessor proc;
    proc.prepareToPlay(48000.0, 256);
    proc.setCurrentProgram(10);
    // Tweak amp gain uniquely so we can verify reload
    if (auto* p = proc.getAPVTS().getParameter(openrig::params::ampGain))
        p->setValueNotifyingHost(p->convertTo0to1(8.75f));

    expect(proc.savePresetToFile(testFile), "Failed to save user preset file");
    expect(testFile.existsAsFile(), "Saved user preset file does not exist on disk");

    // Verify discovery + reload
    openrig::OpenRigAudioProcessor proc2;
    proc2.prepareToPlay(48000.0, 256);
    proc2.refreshUserPresets();
    int foundIdx = -1;
    const auto& files = proc2.getUserPresetFiles();
    for (int i = 0; i < static_cast<int>(files.size()); ++i)
    {
        if (files[static_cast<size_t>(i)] == testFile)
            foundIdx = i;
    }
    expect(foundIdx >= 0, "Saved user preset was not discovered in Documents/OpenRig Presets");
    expect(proc2.loadUserPreset(foundIdx), "Failed to load discovered user preset");
    const float restoredGain = proc2.getAPVTS().getRawParameterValue(openrig::params::ampGain)->load();
    expect(std::abs(restoredGain - 8.75f) < 0.1f, "User preset did not restore custom ampGain value");

    // Verify editor dropdown exposes the saved user preset with the [User] prefix
    std::unique_ptr<juce::AudioProcessorEditor> edPtr(proc2.createEditor());
    expect(edPtr != nullptr, "Failed to create editor for user preset dropdown check");
    bool sawUserPrefix = false;
    for (int i = 0; i < edPtr->getNumChildComponents(); ++i)
    {
        if (auto* cb = dynamic_cast<juce::ComboBox*>(edPtr->getChildComponent(i)))
        {
            for (int item = 0; item < cb->getNumItems(); ++item)
            {
                const auto txt = cb->getItemText(item);
                if (txt.startsWith("[User]") && txt.contains("__OpenRigUnitTestPreset"))
                    sawUserPrefix = true;
            }
        }
    }
    expect(sawUserPrefix, "Editor preset dropdown did not list saved preset with [User] prefix");
}

void testNoiseGate()
{
    std::cout << "[TEST] Noise gate attenuation and open behavior..." << std::endl;
    openrig::dsp::NoiseGate gate;
    gate.prepare(48000.0);

    const float quietAmp = std::pow(10.0f, -70.0f / 20.0f);
    float lastOut = 0.0f;
    for (int i = 0; i < 12000; ++i)
        lastOut = gate.processSample(quietAmp * std::sin(0.05f * i), true, -40.0f);

    expect(gate.getCurrentGain() < 0.05f, "Gate failed to close on quiet noise floor");
    expect(std::abs(lastOut) < quietAmp * 0.1f, "Gate failed to attenuate quiet noise");

    const float loudAmp = std::pow(10.0f, -12.0f / 20.0f);
    for (int i = 0; i < 600; ++i)
        gate.processSample(loudAmp * std::sin(0.08f * i), true, -40.0f);

    expect(gate.getCurrentGain() > 0.85f, "Gate failed to open on strong signal");
}

void testChromaticTuner()
{
    std::cout << "[TEST] Chromatic tuner YIN pitch detection (A2 110Hz & E4 329.63Hz)..." << std::endl;
    openrig::dsp::ChromaticTuner tuner;
    const double sr = 48000.0;
    tuner.prepare(sr);

    auto testPitch = [&](double freq, int expectedMidi) {
        for (int i = 0; i < openrig::dsp::ChromaticTuner::kWindowSize; ++i)
        {
            const double t = static_cast<double>(i) / sr;
            const float s = 0.35f * static_cast<float>(std::sin(2.0 * openrig::dsp::kPi * freq * t));
            tuner.pushSample(s);
        }
        const auto r = tuner.analyze();
        expect(r.valid, "Tuner failed to lock onto pure tone");
        expect(r.midiNote == expectedMidi, "Tuner detected wrong MIDI note");
        expect(std::abs(r.cents) < 4.0f, "Tuner cents error exceeded 4 cents");
    };

    testPitch(110.0, 45);      // A2
    testPitch(329.6276, 64);   // E4
}

void testTubeAmpHarmonics()
{
    std::cout << "[TEST] Tube amp 4x oversampled saturation generates harmonics..." << std::endl;
    openrig::dsp::TubeAmp amp;
    const double sr = 48000.0;
    amp.prepare(sr, 1024);

    openrig::dsp::TubeAmp::Settings s;
    s.enabled = true;
    s.model = 7; // Tight Metal 100
    s.gain = 8.5f;
    s.master = 7.0f;

    std::vector<float> buf(1024);
    for (int i = 0; i < 1024; ++i)
        buf[static_cast<size_t>(i)] = 0.25f * static_cast<float>(std::sin(2.0 * openrig::dsp::kPi * 220.0 * i / sr));

    amp.processMono(buf.data(), 1024, s);

    double re = 0.0, im = 0.0;
    for (int i = 256; i < 1024; ++i)
    {
        const double ph = 2.0 * openrig::dsp::kPi * 660.0 * i / sr;
        re += buf[static_cast<size_t>(i)] * std::cos(ph);
        im += buf[static_cast<size_t>(i)] * std::sin(ph);
    }
    const double h3Mag = std::hypot(re, im) / 768.0;
    expect(h3Mag > 0.02, "High-gain tube amp did not generate expected odd harmonics");
}

void testStateRoundTrip()
{
    std::cout << "[TEST] Plugin state serialization round-trip..." << std::endl;
    openrig::OpenRigAudioProcessor procA;
    procA.prepareToPlay(48000.0, 256);
    procA.setCurrentProgram(18); // 90s Scooped Thrash

    juce::MemoryBlock stateBlock;
    procA.getStateInformation(stateBlock);
    expect(stateBlock.getSize() > 32, "Serialized state is unexpectedly empty");

    openrig::OpenRigAudioProcessor procB;
    procB.prepareToPlay(48000.0, 256);
    procB.setStateInformation(stateBlock.getData(), static_cast<int>(stateBlock.getSize()));

    expect(procB.getCurrentProgram() == 18, "Restored program index mismatch");
    const float ampModelA = procA.getAPVTS().getRawParameterValue(openrig::params::ampModel)->load();
    const float ampModelB = procB.getAPVTS().getRawParameterValue(openrig::params::ampModel)->load();
    expect(std::abs(ampModelA - ampModelB) < 0.01f, "Restored amp_model parameter mismatch");

    const float ampGainA = procA.getAPVTS().getRawParameterValue(openrig::params::ampGain)->load();
    const float ampGainB = procB.getAPVTS().getRawParameterValue(openrig::params::ampGain)->load();
    expect(std::abs(ampGainA - ampGainB) < 0.01f, "Restored amp_gain parameter mismatch");
}

void testBusLayouts()
{
    std::cout << "[TEST] Bus layout support (Mono->Mono, Mono->Stereo, Stereo->Stereo)..." << std::endl;
    openrig::OpenRigAudioProcessor proc;

    auto check = [&](juce::AudioChannelSet in, juce::AudioChannelSet out, bool expected) {
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add(in);
        layout.outputBuses.add(out);
        expect(proc.isBusesLayoutSupported(layout) == expected, "Unexpected bus layout support result");
    };

    check(juce::AudioChannelSet::mono(),   juce::AudioChannelSet::mono(),   true);
    check(juce::AudioChannelSet::mono(),   juce::AudioChannelSet::stereo(), true);
    check(juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo(), true);
    check(juce::AudioChannelSet::stereo(), juce::AudioChannelSet::mono(),   false);
}

void testSignalChainDoubleClickToggle()
{
    std::cout << "[TEST] Signal chain double-click toggles each group..." << std::endl;
    openrig::OpenRigAudioProcessor proc;
    proc.prepareToPlay(48000.0, 256);

    std::unique_ptr<juce::AudioProcessorEditor> edPtr(proc.createEditor());
    auto* editor = dynamic_cast<openrig::OpenRigAudioProcessorEditor*>(edPtr.get());
    expect(editor != nullptr, "Failed to create OpenRigAudioProcessorEditor");

    auto& apvts = proc.getAPVTS();
    auto isOn = [&](const char* id) {
        return apvts.getRawParameterValue(id)->load() >= 0.5f;
    };

    // Signal chain bar is at y = 70 .. 108, spanning x = 12 .. (width - 12)
    const int width = editor->getWidth();
    const int innerX = 12;
    const int innerW = width - 24;
    const int arrowW = 14;
    const int nodeW = (innerW - arrowW * 6) / 7;
    const float clickY = 70.0f + 19.0f;

    auto dblClickNode = [&](int idx) {
        const float clickX = static_cast<float>(innerX + idx * (nodeW + arrowW) + nodeW / 2);
        juce::MouseEvent ev(
            juce::Desktop::getInstance().getMainMouseSource(),
            juce::Point<float>(clickX, clickY),
            juce::ModifierKeys(),
            0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            editor, editor, juce::Time::getCurrentTime(),
            juce::Point<float>(clickX, clickY), juce::Time::getCurrentTime(), 2, false);
        editor->mouseDoubleClick(ev);
    };

    // Single-parameter groups: GATE (0), PRE 1 (1), PRE 2 (2), AMP (3), CAB (4), LIMITER (6)
    const std::pair<int, const char*> singleNodes[] = {
        { 0, openrig::params::gatePower },
        { 1, openrig::params::compPower },
        { 2, openrig::params::drivePower },
        { 3, openrig::params::ampPower },
        { 4, openrig::params::cabPower },
        { 6, openrig::params::limiterPower },
    };

    for (auto [idx, paramId] : singleNodes)
    {
        const bool initial = isOn(paramId);
        dblClickNode(idx);
        expect(isOn(paramId) == !initial, "Double-click did not toggle signal chain group");
        dblClickNode(idx);
        expect(isOn(paramId) == initial, "Second double-click did not restore signal chain group");
    }

    // POST FX group (5): Mod=false, Delay=false, Reverb=true initially -> disable all -> restore exact mask
    expect(!isOn(openrig::params::modPower), "Expected mod initially off");
    expect(!isOn(openrig::params::delayPower), "Expected delay initially off");
    expect(isOn(openrig::params::reverbPower), "Expected reverb initially on");

    dblClickNode(5);
    expect(!isOn(openrig::params::modPower) && !isOn(openrig::params::delayPower) && !isOn(openrig::params::reverbPower),
           "Double-clicking POST FX did not disable all post-FX modules");

    dblClickNode(5);
    expect(!isOn(openrig::params::modPower) && !isOn(openrig::params::delayPower) && isOn(openrig::params::reverbPower),
           "Second double-click on POST FX did not restore prior active post-FX modules");

    // Hover over OpenRig logo area shows About popup; moving down into the popup keeps it open for clicking the URL
    expect(!editor->isAboutPopupVisible(), "About popup should be hidden initially");
    const auto logoCenter = editor->getLogoHoverBounds().getCentre().toFloat();
    juce::MouseEvent enterLogo(
        juce::Desktop::getInstance().getMainMouseSource(),
        logoCenter, juce::ModifierKeys(),
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        editor, editor, juce::Time::getCurrentTime(),
        logoCenter, juce::Time::getCurrentTime(), 0, false);
    editor->mouseMove(enterLogo);
    expect(editor->isAboutPopupVisible(), "About popup should appear when hovering over OpenRig logo");

    // Verify moving mouse down into About popup keeps it open and link button is clickable inside it
    const auto popupCenter = editor->getAboutPopupBounds().getCentre().toFloat();
    juce::MouseEvent moveInsidePopup(
        juce::Desktop::getInstance().getMainMouseSource(),
        popupCenter, juce::ModifierKeys(),
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        editor, editor, juce::Time::getCurrentTime(),
        popupCenter, juce::Time::getCurrentTime(), 0, false);
    editor->mouseMove(moveInsidePopup);
    expect(editor->isAboutPopupVisible(), "About popup should stay open while moving mouse into it to click the URL");
    expect(editor->getAboutPopup().getLinkButton().getURL().toString(false)
           == "https://github.com/YouKnowHimBilly/openrig-guitar-studio",
           "About popup hyperlink URL mismatch");
    expect(editor->getAboutPopup().getLinkButton().getWidth() > 250,
           "About popup hyperlink button has invalid bounds");

    const juce::Point<float> outsidePos(500.0f, 35.0f);
    juce::MouseEvent leaveLogo(
        juce::Desktop::getInstance().getMainMouseSource(),
        outsidePos, juce::ModifierKeys(),
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        editor, editor, juce::Time::getCurrentTime(),
        outsidePos, juce::Time::getCurrentTime(), 0, false);
    editor->mouseMove(leaveLogo);
    expect(!editor->isAboutPopupVisible(), "About popup should hide when mouse leaves logo area");
}

} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    try
    {
        testBusLayouts();
        testNoiseGate();
        testChromaticTuner();
        testTubeAmpHarmonics();
        testAllAmpsAndCabs();
        testAutoWahAndRotary();
        testUnicornAnd1776();
        testOctaveFuzzAndOpticalVibe();
        testEv5149AndMicroPitch();
        testNeuralAmpModeler();
        testUserPresetsFolderAndPrefix();
        testStateRoundTrip();
        testSignalChainDoubleClickToggle();
        testAllPresetsAndSampleRates();
        std::cout << "\nALL OPENRIG DSP & PROCESSOR TESTS PASSED!" << std::endl;
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "\nTEST FAILURE: " << e.what() << std::endl;
        return 1;
    }
}
