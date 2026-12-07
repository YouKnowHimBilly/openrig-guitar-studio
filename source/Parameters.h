#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace openrig::params {

// Input & Gate
inline constexpr const char* inputTrim     = "input_trim";
inline constexpr const char* gatePower     = "gate_power";
inline constexpr const char* gateThreshold = "gate_threshold";

// Pre-FX 1: Compressor / Boost / Envelope Filter
inline constexpr const char* compPower     = "comp_power";
inline constexpr const char* compMode      = "comp_mode";
inline constexpr const char* compSustain   = "comp_sustain";
inline constexpr const char* compLevel     = "comp_level";

// Pre-FX 2: Drive / Fuzz
inline constexpr const char* drivePower    = "drive_power";
inline constexpr const char* driveType     = "drive_type";
inline constexpr const char* driveGain     = "drive_gain";
inline constexpr const char* driveTone     = "drive_tone";
inline constexpr const char* driveLevel    = "drive_level";

// Amplifier
inline constexpr const char* ampPower      = "amp_power";
inline constexpr const char* ampModel      = "amp_model";
inline constexpr const char* ampGain       = "amp_gain";
inline constexpr const char* ampBass       = "amp_bass";
inline constexpr const char* ampMid        = "amp_mid";
inline constexpr const char* ampTreble     = "amp_treble";
inline constexpr const char* ampPresence   = "amp_presence";
inline constexpr const char* ampMaster     = "amp_master";
inline constexpr const char* ampBright     = "amp_bright";

// Cabinet & Mic
inline constexpr const char* cabPower      = "cab_power";
inline constexpr const char* cabModel      = "cab_model";
inline constexpr const char* cabMicPos     = "cab_mic_pos";
inline constexpr const char* cabLowCut     = "cab_low_cut";
inline constexpr const char* cabHighCut    = "cab_high_cut";
inline constexpr const char* cabRoom       = "cab_room";

// Post-FX 1: Modulation
inline constexpr const char* modPower      = "mod_power";
inline constexpr const char* modType       = "mod_type";
inline constexpr const char* modRate       = "mod_rate";
inline constexpr const char* modDepth      = "mod_depth";
inline constexpr const char* modMix        = "mod_mix";

// Post-FX 2: Delay
inline constexpr const char* delayPower    = "delay_power";
inline constexpr const char* delayType     = "delay_type";
inline constexpr const char* delayTime     = "delay_time";
inline constexpr const char* delaySync     = "delay_sync";
inline constexpr const char* delayFeedback = "delay_feedback";
inline constexpr const char* delayMix      = "delay_mix";

// Post-FX 3: Reverb
inline constexpr const char* reverbPower   = "reverb_power";
inline constexpr const char* reverbType    = "reverb_type";
inline constexpr const char* reverbDecay   = "reverb_decay";
inline constexpr const char* reverbTone    = "reverb_tone";
inline constexpr const char* reverbMix     = "reverb_mix";

// Output
inline constexpr const char* outputLevel   = "output_level";
inline constexpr const char* limiterPower  = "limiter_power";

inline juce::StringArray compModes()
{
    return {
        "Optical Comp",
        "Studio FET",
        "Clean Boost",
        "Auto-Wah Filter",
        "1776"
    };
}

inline juce::StringArray driveTypes()
{
    return {
        "Green OD",
        "Blues Drive",
        "Rodent Dist",
        "Vintage Fuzz",
        "Unicorn",
        "Octave Fuzz"
    };
}

inline juce::StringArray ampModels()
{
    return {
        "Blackface Clean",
        "Showstage Clean",
        "Tweed Deluxe",
        "British Chime",
        "Boutique ODS",
        "Plexi Super Lead",
        "Hot-Rod 80s Lead",
        "Modern High-Gain",
        "Tight Metal 100",
        "Studio Console DI",
        "Prophesy EL34",
        "EV-5149",
        "Dumbbell"
    };
}

inline juce::StringArray cabModels()
{
    return {
        "1x12 Open Vintage",
        "1x12 Boutique EVM",
        "2x12 British Blue",
        "2x12 Stage Twin",
        "4x10 Tweed Combo",
        "4x12 Classic Green",
        "4x12 Modern V30",
        "Studio Direct"
    };
}

inline juce::StringArray modTypes()
{
    return {
        "Stereo Chorus",
        "Vintage Tremolo",
        "Analog Phaser",
        "Rotary Speaker",
        "Optical Vibe",
        "Micro"
    };
}

inline juce::StringArray delayTypes()
{
    return {
        "Tape Echo",
        "Analog BBD",
        "Stereo Ping-Pong"
    };
}

inline juce::StringArray reverbTypes()
{
    return {
        "Spring Tank",
        "Studio Plate",
        "Ambient Hall"
    };
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto dbAttrs = juce::AudioParameterFloatAttributes().withLabel("dB");
    auto pctAttrs = juce::AudioParameterFloatAttributes().withLabel("%");
    auto hzAttrs = juce::AudioParameterFloatAttributes().withLabel("Hz");
    auto msAttrs = juce::AudioParameterFloatAttributes().withLabel("ms");

    // Input & Gate
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ inputTrim, 1 }, "Input Trim",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f, dbAttrs));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ gatePower, 1 }, "Noise Gate Power", true));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ gateThreshold, 1 }, "Gate Threshold",
        juce::NormalisableRange<float>(-80.0f, -10.0f, 0.5f), -58.0f, dbAttrs));

    // Pre-FX 1: Compressor / Boost / Auto-Wah
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ compPower, 1 }, "Comp Power", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ compMode, 1 }, "Comp Mode", compModes(), 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ compSustain, 1 }, "Comp Sustain",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 45.0f, pctAttrs));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ compLevel, 1 }, "Comp Level",
        juce::NormalisableRange<float>(-12.0f, 18.0f, 0.1f), 2.0f, dbAttrs));

    // Pre-FX 2: Drive / Fuzz
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ drivePower, 1 }, "Drive Power", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ driveType, 1 }, "Drive Type", driveTypes(), 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ driveGain, 1 }, "Drive Gain",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 45.0f, pctAttrs));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ driveTone, 1 }, "Drive Tone",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 55.0f, pctAttrs));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ driveLevel, 1 }, "Drive Level",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f, dbAttrs));

    // Amplifier
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ ampPower, 1 }, "Amp Power", true));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ ampModel, 1 }, "Amp Model", ampModels(), 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ampGain, 1 }, "Amp Gain",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.05f), 4.2f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ampBass, 1 }, "Amp Bass",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.05f), 5.2f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ampMid, 1 }, "Amp Mid",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.05f), 5.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ampTreble, 1 }, "Amp Treble",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.05f), 5.8f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ampPresence, 1 }, "Amp Presence",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.05f), 5.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ampMaster, 1 }, "Amp Master",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.05f), 6.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ ampBright, 1 }, "Amp Bright", false));

    // Cabinet & Mic
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ cabPower, 1 }, "Cab Power", true));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ cabModel, 1 }, "Cab Model", cabModels(), 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ cabMicPos, 1 }, "Cab Mic Off-Axis",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 25.0f, pctAttrs));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ cabLowCut, 1 }, "Cab Low Cut",
        juce::NormalisableRange<float>(20.0f, 250.0f, 1.0f, 0.5f), 65.0f, hzAttrs));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ cabHighCut, 1 }, "Cab High Cut",
        juce::NormalisableRange<float>(3000.0f, 18000.0f, 10.0f, 0.5f), 7800.0f, hzAttrs));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ cabRoom, 1 }, "Cab Room",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 14.0f, pctAttrs));

    // Post-FX 1: Modulation
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ modPower, 1 }, "Mod Power", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ modType, 1 }, "Mod Type", modTypes(), 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ modRate, 1 }, "Mod Rate",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.05f, 0.45f), 1.4f, hzAttrs));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ modDepth, 1 }, "Mod Depth",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 45.0f, pctAttrs));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ modMix, 1 }, "Mod Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 38.0f, pctAttrs));

    // Post-FX 2: Delay
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ delayPower, 1 }, "Delay Power", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ delayType, 1 }, "Delay Type", delayTypes(), 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ delayTime, 1 }, "Delay Time",
        juce::NormalisableRange<float>(40.0f, 1200.0f, 1.0f, 0.5f), 360.0f, msAttrs));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ delaySync, 1 }, "Delay Tempo Sync", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ delayFeedback, 1 }, "Delay Feedback",
        juce::NormalisableRange<float>(0.0f, 90.0f, 0.5f), 36.0f, pctAttrs));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ delayMix, 1 }, "Delay Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 26.0f, pctAttrs));

    // Post-FX 3: Reverb
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ reverbPower, 1 }, "Reverb Power", true));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ reverbType, 1 }, "Reverb Type", reverbTypes(), 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ reverbDecay, 1 }, "Reverb Decay",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 42.0f, pctAttrs));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ reverbTone, 1 }, "Reverb Tone",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 58.0f, pctAttrs));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ reverbMix, 1 }, "Reverb Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 12.0f, pctAttrs));

    // Output
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ outputLevel, 1 }, "Output Level",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f, dbAttrs));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ limiterPower, 1 }, "Output Limiter", true));

    return { p.begin(), p.end() };
}

} // namespace openrig::params
