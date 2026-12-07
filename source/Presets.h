#pragma once

#include "Parameters.h"
#include <unordered_map>
#include <vector>

namespace openrig {

struct FactoryPreset {
    juce::String name;
    juce::String category;
    juce::String tags;
    std::unordered_map<const char*, float> values;
};

inline juce::StringArray getPresetCategories()
{
    return { "All", "User", "Clean", "Crunch", "Blues", "Rock", "High Gain", "Lead", "Ambient", "Funk & Mod", "Studio DI" };
}

inline const std::vector<FactoryPreset>& getFactoryPresets()
{
    using namespace params;

    // Amp model map:
    // 0: Blackface Clean   1: Showstage Clean  2: Tweed Deluxe    3: British Chime  4: Boutique ODS
    // 5: Plexi Super Lead  6: Hot-Rod 80s Lead 7: Modern High-Gain 8: Tight Metal 100 9: Studio Console DI
    // 10: Prophesy EL34   11: EV-5149         12: Dumbbell

    static const std::vector<FactoryPreset> presets = {
        // --- CLEAN ---
        {
            "Studio Blackface Clean", "Clean", "blackface american clean spring comp strat tele",
            {
                { inputTrim, 0.0f }, { gatePower, 1.0f }, { gateThreshold, -64.0f },
                { compPower, 1.0f }, { compMode, 0.0f }, { compSustain, 34.0f }, { compLevel, 1.5f },
                { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 0.0f }, { ampGain, 3.2f }, { ampBass, 5.4f },
                { ampMid, 4.6f }, { ampTreble, 6.2f }, { ampPresence, 5.5f }, { ampMaster, 6.2f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 0.0f }, { cabMicPos, 22.0f }, { cabLowCut, 65.0f }, { cabHighCut, 10500.0f }, { cabRoom, 16.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 44.0f }, { reverbTone, 62.0f }, { reverbMix, 14.0f },
                { outputLevel, 0.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "Showstage Ultra Clean", "Clean", "showstage twin high headroom sparkling clean plate",
            {
                { inputTrim, 0.0f }, { gatePower, 1.0f }, { gateThreshold, -66.0f },
                { compPower, 1.0f }, { compMode, 0.0f }, { compSustain, 28.0f }, { compLevel, 1.0f },
                { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 1.0f }, { ampGain, 2.8f }, { ampBass, 5.8f },
                { ampMid, 4.8f }, { ampTreble, 6.6f }, { ampPresence, 6.2f }, { ampMaster, 6.8f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 3.0f }, { cabMicPos, 18.0f }, { cabLowCut, 55.0f }, { cabHighCut, 11800.0f }, { cabRoom, 18.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 46.0f }, { reverbTone, 64.0f }, { reverbMix, 12.0f },
                { outputLevel, 0.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "Clean Tape Echo Studio", "Clean", "clean saturated tape echo warm analog delay spring",
            {
                { inputTrim, 0.0f }, { gatePower, 1.0f }, { gateThreshold, -64.0f },
                { compPower, 1.0f }, { compMode, 1.0f }, { compSustain, 38.0f }, { compLevel, 1.5f },
                { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 0.0f }, { ampGain, 3.6f }, { ampBass, 5.2f },
                { ampMid, 5.0f }, { ampTreble, 6.0f }, { ampPresence, 5.6f }, { ampMaster, 6.4f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 0.0f }, { cabMicPos, 26.0f }, { cabLowCut, 70.0f }, { cabHighCut, 10000.0f }, { cabRoom, 16.0f },
                { modPower, 0.0f },
                { delayPower, 1.0f }, { delayType, 0.0f }, { delayTime, 390.0f }, { delayFeedback, 44.0f }, { delayMix, 32.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 48.0f }, { reverbTone, 58.0f }, { reverbMix, 10.0f },
                { outputLevel, 0.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "Warm Jazz Box", "Clean", "jazz hollowbody warm dark combo neck pickup hall",
            {
                { inputTrim, 0.0f }, { gatePower, 1.0f }, { gateThreshold, -68.0f },
                { compPower, 1.0f }, { compMode, 0.0f }, { compSustain, 26.0f }, { compLevel, 1.0f },
                { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 1.0f }, { ampGain, 2.6f }, { ampBass, 6.4f },
                { ampMid, 6.6f }, { ampTreble, 3.6f }, { ampPresence, 3.4f }, { ampMaster, 6.8f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 0.0f }, { cabMicPos, 58.0f }, { cabLowCut, 55.0f }, { cabHighCut, 6600.0f }, { cabRoom, 22.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 2.0f }, { reverbDecay, 40.0f }, { reverbTone, 42.0f }, { reverbMix, 9.0f },
                { outputLevel, 0.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Boutique Clean Chime", "Clean", "boutique ods clean fat jazz fusion studio fet",
            {
                { inputTrim, 0.0f }, { gatePower, 1.0f }, { gateThreshold, -64.0f },
                { compPower, 1.0f }, { compMode, 1.0f }, { compSustain, 32.0f }, { compLevel, 1.5f },
                { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 4.0f }, { ampGain, 2.8f }, { ampBass, 5.6f },
                { ampMid, 6.0f }, { ampTreble, 6.2f }, { ampPresence, 5.8f }, { ampMaster, 6.4f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 1.0f }, { cabMicPos, 24.0f }, { cabLowCut, 65.0f }, { cabHighCut, 10200.0f }, { cabRoom, 18.0f },
                { modPower, 1.0f }, { modType, 0.0f }, { modRate, 0.65f }, { modDepth, 28.0f }, { modMix, 24.0f },
                { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 46.0f }, { reverbTone, 60.0f }, { reverbMix, 12.0f },
                { outputLevel, 0.0f }, { limiterPower, 1.0f }
            }
        },

        // --- CRUNCH ---
        {
            "Edge of Breakup", "Crunch", "breakup dynamic blues drive single coil blackface",
            {
                { inputTrim, 1.0f }, { gatePower, 1.0f }, { gateThreshold, -60.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 1.0f }, { driveGain, 28.0f }, { driveTone, 58.0f }, { driveLevel, 1.5f },
                { ampPower, 1.0f }, { ampModel, 0.0f }, { ampGain, 5.4f }, { ampBass, 5.0f },
                { ampMid, 5.6f }, { ampTreble, 6.0f }, { ampPresence, 5.4f }, { ampMaster, 6.6f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 0.0f }, { cabMicPos, 30.0f }, { cabLowCut, 75.0f }, { cabHighCut, 7600.0f }, { cabRoom, 18.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 38.0f }, { reverbTone, 55.0f }, { reverbMix, 9.0f },
                { outputLevel, 0.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "Tweed 55 Woody Grit", "Crunch", "tweed deluxe sag woody crunch roots americana",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -58.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 32.0f }, { driveTone, 54.0f }, { driveLevel, 2.0f },
                { ampPower, 1.0f }, { ampModel, 2.0f }, { ampGain, 6.5f }, { ampBass, 4.8f },
                { ampMid, 6.8f }, { ampTreble, 5.8f }, { ampPresence, 5.2f }, { ampMaster, 7.4f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 4.0f }, { cabMicPos, 35.0f }, { cabLowCut, 80.0f }, { cabHighCut, 7600.0f }, { cabRoom, 20.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 36.0f }, { reverbTone, 50.0f }, { reverbMix, 8.0f },
                { outputLevel, -0.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "British Chime Top-Boost", "Crunch", "british chime ac30 jangle indie shimmer chorus tape",
            {
                { inputTrim, 0.0f }, { gatePower, 1.0f }, { gateThreshold, -60.0f },
                { compPower, 1.0f }, { compMode, 1.0f }, { compSustain, 38.0f }, { compLevel, 1.5f },
                { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 3.0f }, { ampGain, 5.0f }, { ampBass, 4.6f },
                { ampMid, 6.0f }, { ampTreble, 6.8f }, { ampPresence, 6.4f }, { ampMaster, 6.6f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 2.0f }, { cabMicPos, 20.0f }, { cabLowCut, 75.0f }, { cabHighCut, 7600.0f }, { cabRoom, 18.0f },
                { modPower, 1.0f }, { modType, 0.0f }, { modRate, 0.85f }, { modDepth, 30.0f }, { modMix, 26.0f },
                { delayPower, 1.0f }, { delayType, 0.0f }, { delayTime, 380.0f }, { delayFeedback, 34.0f }, { delayMix, 22.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 48.0f }, { reverbTone, 64.0f }, { reverbMix, 10.0f },
                { outputLevel, 0.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "Crunchy Verby Rhythm", "Crunch", "crunchy verby rhythm spring reverb indie rock chime",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -58.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 1.0f }, { driveGain, 44.0f }, { driveTone, 60.0f }, { driveLevel, 1.5f },
                { ampPower, 1.0f }, { ampModel, 3.0f }, { ampGain, 5.8f }, { ampBass, 5.0f },
                { ampMid, 6.2f }, { ampTreble, 6.4f }, { ampPresence, 5.8f }, { ampMaster, 6.8f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 2.0f }, { cabMicPos, 26.0f }, { cabLowCut, 80.0f }, { cabHighCut, 7600.0f }, { cabRoom, 24.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 62.0f }, { reverbTone, 60.0f }, { reverbMix, 24.0f },
                { outputLevel, -0.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Nashville Twang Slap", "Crunch", "country twang telecaster slapback tape echo comp",
            {
                { inputTrim, 0.0f }, { gatePower, 1.0f }, { gateThreshold, -62.0f },
                { compPower, 1.0f }, { compMode, 1.0f }, { compSustain, 62.0f }, { compLevel, 3.0f },
                { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 1.0f }, { ampGain, 4.2f }, { ampBass, 4.6f },
                { ampMid, 5.4f }, { ampTreble, 7.2f }, { ampPresence, 6.8f }, { ampMaster, 6.5f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 4.0f }, { cabMicPos, 16.0f }, { cabLowCut, 80.0f }, { cabHighCut, 7600.0f }, { cabRoom, 14.0f },
                { modPower, 0.0f },
                { delayPower, 1.0f }, { delayType, 0.0f }, { delayTime, 118.0f }, { delayFeedback, 16.0f }, { delayMix, 28.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 32.0f }, { reverbTone, 64.0f }, { reverbMix, 6.0f },
                { outputLevel, 0.0f }, { limiterPower, 1.0f }
            }
        },

        // --- BLUES ---
        {
            "Not John", "Blues", "john mayer belief continuum dumble dumbbell steel string singer klon unicorn strat blues evm12l",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -60.0f },
                { compPower, 0.0f }, { compMode, 2.0f }, { compSustain, 22.0f }, { compLevel, 1.5f },
                { drivePower, 1.0f }, { driveType, 4.0f }, { driveGain, 46.0f }, { driveTone, 56.0f }, { driveLevel, 3.0f },
                { ampPower, 1.0f }, { ampModel, 12.0f }, { ampGain, 4.6f }, { ampBass, 5.4f },
                { ampMid, 6.8f }, { ampTreble, 6.2f }, { ampPresence, 5.8f }, { ampMaster, 7.2f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 1.0f }, { cabMicPos, 24.0f }, { cabLowCut, 68.0f }, { cabHighCut, 7600.0f }, { cabRoom, 14.0f },
                { modPower, 0.0f },
                { delayPower, 1.0f }, { delayType, 1.0f }, { delayTime, 215.0f }, { delayFeedback, 16.0f }, { delayMix, 11.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 30.0f }, { reverbTone, 54.0f }, { reverbMix, 7.0f },
                { outputLevel, -0.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Unicorn Gold Overdrive", "Blues", "unicorn klon centaur transparent overdrive boost gold blues",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -60.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 4.0f }, { driveGain, 42.0f }, { driveTone, 58.0f }, { driveLevel, 3.0f },
                { ampPower, 1.0f }, { ampModel, 0.0f }, { ampGain, 5.2f }, { ampBass, 5.2f },
                { ampMid, 5.8f }, { ampTreble, 6.0f }, { ampPresence, 5.6f }, { ampMaster, 6.8f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 0.0f }, { cabMicPos, 24.0f }, { cabLowCut, 70.0f }, { cabHighCut, 7600.0f }, { cabRoom, 18.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 42.0f }, { reverbTone, 58.0f }, { reverbMix, 10.0f },
                { outputLevel, -0.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Boutique ODS Singing", "Blues", "boutique ods overdrive special dumble smooth sustain",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -56.0f },
                { compPower, 1.0f }, { compMode, 2.0f }, { compSustain, 30.0f }, { compLevel, 1.5f },
                { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 4.0f }, { ampGain, 6.6f }, { ampBass, 5.2f },
                { ampMid, 7.0f }, { ampTreble, 5.8f }, { ampPresence, 5.6f }, { ampMaster, 6.8f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 1.0f }, { cabMicPos, 28.0f }, { cabLowCut, 75.0f }, { cabHighCut, 7600.0f }, { cabRoom, 18.0f },
                { modPower, 0.0f },
                { delayPower, 1.0f }, { delayType, 1.0f }, { delayTime, 340.0f }, { delayFeedback, 28.0f }, { delayMix, 18.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 46.0f }, { reverbTone, 54.0f }, { reverbMix, 10.0f },
                { outputLevel, -0.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Low-Plate FET Blues", "Blues", "blues fet boost boutique smooth cranked breakup",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -58.0f },
                { compPower, 1.0f }, { compMode, 2.0f }, { compSustain, 52.0f }, { compLevel, 2.5f },
                { drivePower, 1.0f }, { driveType, 1.0f }, { driveGain, 34.0f }, { driveTone, 52.0f }, { driveLevel, 1.0f },
                { ampPower, 1.0f }, { ampModel, 4.0f }, { ampGain, 5.6f }, { ampBass, 5.6f },
                { ampMid, 6.6f }, { ampTreble, 5.4f }, { ampPresence, 5.0f }, { ampMaster, 7.2f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 1.0f }, { cabMicPos, 32.0f }, { cabLowCut, 72.0f }, { cabHighCut, 7600.0f }, { cabRoom, 20.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 40.0f }, { reverbTone, 52.0f }, { reverbMix, 8.0f },
                { outputLevel, -0.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Texas Tweed Solo", "Blues", "texas blues green od strat neck tweed 4x10",
            {
                { inputTrim, 1.0f }, { gatePower, 1.0f }, { gateThreshold, -56.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 52.0f }, { driveTone, 58.0f }, { driveLevel, 3.0f },
                { ampPower, 1.0f }, { ampModel, 2.0f }, { ampGain, 6.8f }, { ampBass, 5.4f },
                { ampMid, 7.2f }, { ampTreble, 6.0f }, { ampPresence, 5.6f }, { ampMaster, 7.6f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 4.0f }, { cabMicPos, 28.0f }, { cabLowCut, 80.0f }, { cabHighCut, 7600.0f }, { cabRoom, 20.0f },
                { modPower, 0.0f },
                { delayPower, 1.0f }, { delayType, 0.0f }, { delayTime, 150.0f }, { delayFeedback, 20.0f }, { delayMix, 16.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 44.0f }, { reverbTone, 54.0f }, { reverbMix, 10.0f },
                { outputLevel, -1.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "Warm Vibrato Blues", "Blues", "blackface tremolo spring vintage warm blues",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -60.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 1.0f }, { driveGain, 30.0f }, { driveTone, 50.0f }, { driveLevel, 1.5f },
                { ampPower, 1.0f }, { ampModel, 0.0f }, { ampGain, 5.2f }, { ampBass, 5.8f },
                { ampMid, 5.6f }, { ampTreble, 5.6f }, { ampPresence, 5.0f }, { ampMaster, 7.0f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 0.0f }, { cabMicPos, 38.0f }, { cabLowCut, 70.0f }, { cabHighCut, 7600.0f }, { cabRoom, 18.0f },
                { modPower, 1.0f }, { modType, 1.0f }, { modRate, 3.6f }, { modDepth, 48.0f }, { modMix, 55.0f },
                { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 52.0f }, { reverbTone, 50.0f }, { reverbMix, 18.0f },
                { outputLevel, 0.0f }, { limiterPower, 1.0f }
            }
        },

        // --- ROCK ---
        {
            "My Pal Ed", "Rock", "eddie van halen evh vh1 5150 ev-5149 brown sound echoplex micropitch micro eventide h3000 runnin with the devil unchained panama eruption",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -52.0f },
                { compPower, 1.0f }, { compMode, 2.0f }, { compSustain, 28.0f }, { compLevel, 2.0f },
                { drivePower, 0.0f }, { driveType, 4.0f }, { driveGain, 26.0f }, { driveTone, 60.0f }, { driveLevel, 2.0f },
                { ampPower, 1.0f }, { ampModel, 11.0f }, { ampGain, 6.2f }, { ampBass, 5.2f },
                { ampMid, 7.4f }, { ampTreble, 6.8f }, { ampPresence, 7.0f }, { ampMaster, 8.2f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 5.0f }, { cabMicPos, 16.0f }, { cabLowCut, 85.0f }, { cabHighCut, 7600.0f }, { cabRoom, 18.0f },
                { modPower, 1.0f }, { modType, 5.0f }, { modRate, 1.8f }, { modDepth, 18.0f }, { modMix, 16.0f },
                { delayPower, 1.0f }, { delayType, 0.0f }, { delayTime, 305.0f }, { delayFeedback, 14.0f }, { delayMix, 21.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 56.0f }, { reverbTone, 58.0f }, { reverbMix, 16.0f },
                { outputLevel, -0.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "1776 Studio FET Punch", "Rock", "1776 1176 fet compressor punchy studio crunch british chime",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -58.0f },
                { compPower, 1.0f }, { compMode, 4.0f }, { compSustain, 58.0f }, { compLevel, 2.5f },
                { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 3.0f }, { ampGain, 5.6f }, { ampBass, 5.0f },
                { ampMid, 6.4f }, { ampTreble, 6.4f }, { ampPresence, 6.0f }, { ampMaster, 7.0f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 2.0f }, { cabMicPos, 22.0f }, { cabLowCut, 78.0f }, { cabHighCut, 7600.0f }, { cabRoom, 18.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 36.0f }, { reverbTone, 58.0f }, { reverbMix, 6.0f },
                { outputLevel, -0.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Classic 68 Plexi Rock", "Rock", "plexi marshall 68 super lead 4x12 greenback classic rock",
            {
                { inputTrim, 1.0f }, { gatePower, 1.0f }, { gateThreshold, -54.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 32.0f }, { driveTone, 60.0f }, { driveLevel, 3.0f },
                { ampPower, 1.0f }, { ampModel, 5.0f }, { ampGain, 7.2f }, { ampBass, 5.4f },
                { ampMid, 6.8f }, { ampTreble, 6.4f }, { ampPresence, 6.2f }, { ampMaster, 7.5f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 5.0f }, { cabMicPos, 25.0f }, { cabLowCut, 85.0f }, { cabHighCut, 7600.0f }, { cabRoom, 22.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 35.0f }, { reverbTone, 55.0f }, { reverbMix, 4.0f },
                { outputLevel, -1.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "70s Studio Rock Rhythm", "Rock", "70s rock humbucker punchy rhythm plexi greenback",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -55.0f },
                { compPower, 0.0f }, { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 5.0f }, { ampGain, 6.6f }, { ampBass, 5.6f },
                { ampMid, 7.2f }, { ampTreble, 6.2f }, { ampPresence, 6.0f }, { ampMaster, 7.8f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 5.0f }, { cabMicPos, 28.0f }, { cabLowCut, 80.0f }, { cabHighCut, 7600.0f }, { cabRoom, 24.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 30.0f }, { reverbTone, 54.0f }, { reverbMix, 2.0f },
                { outputLevel, -0.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "80s Hot-Rod Crunch", "Rock", "80s hot-rod jcm800 hard rock sunset strip tight crunch",
            {
                { inputTrim, 1.0f }, { gatePower, 1.0f }, { gateThreshold, -50.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 24.0f }, { driveTone, 64.0f }, { driveLevel, 3.0f },
                { ampPower, 1.0f }, { ampModel, 6.0f }, { ampGain, 7.4f }, { ampBass, 5.4f },
                { ampMid, 6.8f }, { ampTreble, 6.6f }, { ampPresence, 6.4f }, { ampMaster, 7.0f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 5.0f }, { cabMicPos, 20.0f }, { cabLowCut, 90.0f }, { cabHighCut, 7600.0f }, { cabRoom, 18.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 36.0f }, { reverbTone, 58.0f }, { reverbMix, 5.0f },
                { outputLevel, -1.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "Arena Power Chords", "Rock", "80s arena rock thick rhythm chorus hot-rod v30",
            {
                { inputTrim, 1.0f }, { gatePower, 1.0f }, { gateThreshold, -50.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 2.0f }, { driveGain, 36.0f }, { driveTone, 62.0f }, { driveLevel, 2.0f },
                { ampPower, 1.0f }, { ampModel, 6.0f }, { ampGain, 7.6f }, { ampBass, 5.8f },
                { ampMid, 6.2f }, { ampTreble, 6.8f }, { ampPresence, 6.6f }, { ampMaster, 7.2f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 6.0f }, { cabMicPos, 20.0f }, { cabLowCut, 88.0f }, { cabHighCut, 7600.0f }, { cabRoom, 18.0f },
                { modPower, 1.0f }, { modType, 0.0f }, { modRate, 0.7f }, { modDepth, 26.0f }, { modMix, 20.0f },
                { delayPower, 1.0f }, { delayType, 2.0f }, { delayTime, 360.0f }, { delayFeedback, 24.0f }, { delayMix, 15.0f },
                { reverbPower, 1.0f }, { reverbType, 2.0f }, { reverbDecay, 44.0f }, { reverbTone, 58.0f }, { reverbMix, 6.0f },
                { outputLevel, -1.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "Punk Rodent Garage", "Rock", "punk distortion rat rodent raw british chime 4x12",
            {
                { inputTrim, 1.0f }, { gatePower, 1.0f }, { gateThreshold, -48.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 2.0f }, { driveGain, 64.0f }, { driveTone, 66.0f }, { driveLevel, 2.0f },
                { ampPower, 1.0f }, { ampModel, 3.0f }, { ampGain, 6.2f }, { ampBass, 5.4f },
                { ampMid, 6.6f }, { ampTreble, 6.6f }, { ampPresence, 6.4f }, { ampMaster, 7.2f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 5.0f }, { cabMicPos, 22.0f }, { cabLowCut, 90.0f }, { cabHighCut, 7600.0f }, { cabRoom, 16.0f },
                { modPower, 0.0f }, { delayPower, 0.0f }, { reverbPower, 0.0f },
                { outputLevel, -1.0f }, { limiterPower, 1.0f }
            }
        },

        // --- HIGH GAIN ---
        {
            "Its True They Sad", "High Gain", "metallica black album sad but true hetfield downpick modern high gain v30 heavy",
            {
                { inputTrim, 0.0f }, { gatePower, 1.0f }, { gateThreshold, -60.5f },
                { compPower, 0.0f }, { compMode, 1.0f }, { compSustain, 40.0f }, { compLevel, 0.0f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 12.0f }, { driveTone, 56.0f }, { driveLevel, 3.5f },
                { ampPower, 1.0f }, { ampModel, 7.0f }, { ampGain, 7.8f }, { ampBass, 7.95f },
                { ampMid, 4.2f }, { ampTreble, 6.2f }, { ampPresence, 3.0f }, { ampMaster, 7.2f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 6.0f }, { cabMicPos, 28.0f }, { cabLowCut, 60.0f }, { cabHighCut, 8400.0f }, { cabRoom, 10.0f },
                { modPower, 0.0f }, { delayPower, 0.0f }, { reverbPower, 0.0f }, { reverbType, 1.0f }, { reverbDecay, 38.0f }, { reverbTone, 55.0f }, { reverbMix, 0.0f },
                { outputLevel, -0.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Rust in Thrash (EL34)", "High Gain", "dave mustaine megadeth rust in peace prophesy rocktron el34 marshall 4x12 thrash metal",
            {
                { inputTrim, 1.5f }, { gatePower, 1.0f }, { gateThreshold, -42.0f },
                { compPower, 0.0f }, { compMode, 4.0f }, { compSustain, 38.0f }, { compLevel, 1.5f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 14.0f }, { driveTone, 72.0f }, { driveLevel, 3.5f },
                { ampPower, 1.0f }, { ampModel, 10.0f }, { ampGain, 7.4f }, { ampBass, 5.0f },
                { ampMid, 7.4f }, { ampTreble, 6.4f }, { ampPresence, 7.2f }, { ampMaster, 7.6f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 6.0f }, { cabMicPos, 14.0f }, { cabLowCut, 115.0f }, { cabHighCut, 7600.0f }, { cabRoom, 10.0f },
                { modPower, 0.0f }, { delayPower, 0.0f }, { reverbPower, 0.0f },
                { outputLevel, -1.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "90s Scooped Thrash", "High Gain", "90s thrash metal high gain scooped rhythm v30",
            {
                { inputTrim, 1.5f }, { gatePower, 1.0f }, { gateThreshold, -42.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 16.0f }, { driveTone, 68.0f }, { driveLevel, 4.5f },
                { ampPower, 1.0f }, { ampModel, 7.0f }, { ampGain, 8.0f }, { ampBass, 6.0f },
                { ampMid, 3.8f }, { ampTreble, 7.0f }, { ampPresence, 7.2f }, { ampMaster, 6.2f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 6.0f }, { cabMicPos, 14.0f }, { cabLowCut, 95.0f }, { cabHighCut, 7600.0f }, { cabRoom, 8.0f },
                { modPower, 0.0f }, { delayPower, 0.0f }, { reverbPower, 0.0f },
                { outputLevel, -1.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Modern Tight Palm-Mute", "High Gain", "modern metal tight gate palm mute chug high gain",
            {
                { inputTrim, 1.5f }, { gatePower, 1.0f }, { gateThreshold, -38.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 12.0f }, { driveTone, 72.0f }, { driveLevel, 5.0f },
                { ampPower, 1.0f }, { ampModel, 8.0f }, { ampGain, 7.6f }, { ampBass, 5.4f },
                { ampMid, 5.6f }, { ampTreble, 6.8f }, { ampPresence, 7.0f }, { ampMaster, 6.0f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 6.0f }, { cabMicPos, 16.0f }, { cabLowCut, 105.0f }, { cabHighCut, 7600.0f }, { cabRoom, 6.0f },
                { modPower, 0.0f }, { delayPower, 0.0f }, { reverbPower, 0.0f },
                { outputLevel, -1.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Extreme Djent Precision", "High Gain", "djent prog 7-string 8-string ultra tight gate",
            {
                { inputTrim, 2.0f }, { gatePower, 1.0f }, { gateThreshold, -34.0f },
                { compPower, 1.0f }, { compMode, 1.0f }, { compSustain, 35.0f }, { compLevel, 2.0f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 8.0f }, { driveTone, 76.0f }, { driveLevel, 5.5f },
                { ampPower, 1.0f }, { ampModel, 8.0f }, { ampGain, 7.2f }, { ampBass, 4.8f },
                { ampMid, 6.4f }, { ampTreble, 7.2f }, { ampPresence, 7.4f }, { ampMaster, 5.8f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 6.0f }, { cabMicPos, 12.0f }, { cabLowCut, 120.0f }, { cabHighCut, 7600.0f }, { cabRoom, 4.0f },
                { modPower, 0.0f }, { delayPower, 0.0f }, { reverbPower, 0.0f },
                { outputLevel, -1.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Drop-Tuned Wall", "High Gain", "heavy drop tuning massive low end modern recto",
            {
                { inputTrim, 1.0f }, { gatePower, 1.0f }, { gateThreshold, -40.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 20.0f }, { driveTone, 64.0f }, { driveLevel, 4.0f },
                { ampPower, 1.0f }, { ampModel, 7.0f }, { ampGain, 8.4f }, { ampBass, 6.4f },
                { ampMid, 4.8f }, { ampTreble, 6.6f }, { ampPresence, 6.8f }, { ampMaster, 6.4f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 6.0f }, { cabMicPos, 20.0f }, { cabLowCut, 88.0f }, { cabHighCut, 7600.0f }, { cabRoom, 10.0f },
                { modPower, 0.0f }, { delayPower, 0.0f }, { reverbPower, 0.0f },
                { outputLevel, -1.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Sludge Fuzz Stoner", "High Gain", "fuzz stoner doom wooly wall phaser plexi",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -48.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 3.0f }, { driveGain, 80.0f }, { driveTone, 50.0f }, { driveLevel, 1.5f },
                { ampPower, 1.0f }, { ampModel, 5.0f }, { ampGain, 6.0f }, { ampBass, 6.6f },
                { ampMid, 6.2f }, { ampTreble, 5.2f }, { ampPresence, 4.8f }, { ampMaster, 7.2f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 5.0f }, { cabMicPos, 34.0f }, { cabLowCut, 65.0f }, { cabHighCut, 7400.0f }, { cabRoom, 20.0f },
                { modPower, 1.0f }, { modType, 2.0f }, { modRate, 0.42f }, { modDepth, 52.0f }, { modMix, 34.0f },
                { delayPower, 1.0f }, { delayType, 1.0f }, { delayTime, 320.0f }, { delayFeedback, 32.0f }, { delayMix, 20.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 44.0f }, { reverbTone, 48.0f }, { reverbMix, 8.0f },
                { outputLevel, -1.5f }, { limiterPower, 1.0f }
            }
        },

        // --- LEAD ---
        {
            "Gypsy Haze (Plexi Vibe)", "Lead", "jimi hendrix band of gypsys electric ladyland purple haze machine gun voodoo child octavia fuzz face univibe optical vibe plexi 4x12 psychedelic",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -56.0f },
                { compPower, 0.0f }, { compMode, 3.0f }, { compSustain, 66.0f }, { compLevel, 1.5f },
                { drivePower, 1.0f }, { driveType, 5.0f }, { driveGain, 68.0f }, { driveTone, 62.0f }, { driveLevel, 2.0f },
                { ampPower, 1.0f }, { ampModel, 5.0f }, { ampGain, 6.8f }, { ampBass, 4.2f },
                { ampMid, 7.4f }, { ampTreble, 6.2f }, { ampPresence, 6.6f }, { ampMaster, 8.2f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 5.0f }, { cabMicPos, 26.0f }, { cabLowCut, 75.0f }, { cabHighCut, 7600.0f }, { cabRoom, 24.0f },
                { modPower, 1.0f }, { modType, 4.0f }, { modRate, 2.1f }, { modDepth, 68.0f }, { modMix, 64.0f },
                { delayPower, 1.0f }, { delayType, 0.0f }, { delayTime, 310.0f }, { delayFeedback, 26.0f }, { delayMix, 18.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 48.0f }, { reverbTone, 56.0f }, { reverbMix, 10.0f },
                { outputLevel, -1.2f }, { limiterPower, 1.0f }
            }
        },
        {
            "80s Liquid Shred Lead", "Lead", "80s hot-rod shred lead chorus ping-pong delay solo",
            {
                { inputTrim, 1.2f }, { gatePower, 1.0f }, { gateThreshold, -46.0f },
                { compPower, 1.0f }, { compMode, 1.0f }, { compSustain, 38.0f }, { compLevel, 2.0f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 36.0f }, { driveTone, 64.0f }, { driveLevel, 3.0f },
                { ampPower, 1.0f }, { ampModel, 6.0f }, { ampGain, 8.2f }, { ampBass, 5.0f },
                { ampMid, 7.2f }, { ampTreble, 6.6f }, { ampPresence, 6.4f }, { ampMaster, 7.0f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 6.0f }, { cabMicPos, 22.0f }, { cabLowCut, 92.0f }, { cabHighCut, 7600.0f }, { cabRoom, 14.0f },
                { modPower, 1.0f }, { modType, 0.0f }, { modRate, 0.6f }, { modDepth, 30.0f }, { modMix, 24.0f },
                { delayPower, 1.0f }, { delayType, 2.0f }, { delayTime, 420.0f }, { delayFeedback, 42.0f }, { delayMix, 30.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 56.0f }, { reverbTone, 60.0f }, { reverbMix, 12.0f },
                { outputLevel, -1.2f }, { limiterPower, 1.0f }
            }
        },
        {
            "Huge 90s High-Gain Solo", "Lead", "huge 90s high-gain solo shred metal lead ping-pong",
            {
                { inputTrim, 1.5f }, { gatePower, 1.0f }, { gateThreshold, -44.0f },
                { compPower, 1.0f }, { compMode, 1.0f }, { compSustain, 40.0f }, { compLevel, 2.0f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 32.0f }, { driveTone, 64.0f }, { driveLevel, 3.5f },
                { ampPower, 1.0f }, { ampModel, 7.0f }, { ampGain, 8.2f }, { ampBass, 5.2f },
                { ampMid, 6.8f }, { ampTreble, 6.4f }, { ampPresence, 6.2f }, { ampMaster, 6.8f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 6.0f }, { cabMicPos, 24.0f }, { cabLowCut, 90.0f }, { cabHighCut, 7600.0f }, { cabRoom, 14.0f },
                { modPower, 0.0f },
                { delayPower, 1.0f }, { delayType, 2.0f }, { delayTime, 430.0f }, { delayFeedback, 44.0f }, { delayMix, 30.0f },
                { reverbPower, 1.0f }, { reverbType, 2.0f }, { reverbDecay, 60.0f }, { reverbTone, 56.0f }, { reverbMix, 14.0f },
                { outputLevel, -1.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Boutique Fusion Lead", "Lead", "boutique ods fusion smooth singing solo delay plate",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -54.0f },
                { compPower, 1.0f }, { compMode, 0.0f }, { compSustain, 42.0f }, { compLevel, 2.0f },
                { drivePower, 1.0f }, { driveType, 1.0f }, { driveGain, 38.0f }, { driveTone, 54.0f }, { driveLevel, 2.0f },
                { ampPower, 1.0f }, { ampModel, 4.0f }, { ampGain, 7.6f }, { ampBass, 5.0f },
                { ampMid, 7.6f }, { ampTreble, 5.6f }, { ampPresence, 5.4f }, { ampMaster, 7.0f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 1.0f }, { cabMicPos, 30.0f }, { cabLowCut, 80.0f }, { cabHighCut, 7600.0f }, { cabRoom, 18.0f },
                { modPower, 0.0f },
                { delayPower, 1.0f }, { delayType, 2.0f }, { delayTime, 400.0f }, { delayFeedback, 40.0f }, { delayMix, 26.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 54.0f }, { reverbTone, 54.0f }, { reverbMix, 14.0f },
                { outputLevel, -1.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "Singing Plexi Lead", "Lead", "classic rock solo plexi 70s lead delay plate",
            {
                { inputTrim, 1.0f }, { gatePower, 1.0f }, { gateThreshold, -50.0f },
                { compPower, 1.0f }, { compMode, 1.0f }, { compSustain, 40.0f }, { compLevel, 2.0f },
                { drivePower, 1.0f }, { driveType, 0.0f }, { driveGain, 45.0f }, { driveTone, 58.0f }, { driveLevel, 2.5f },
                { ampPower, 1.0f }, { ampModel, 5.0f }, { ampGain, 7.8f }, { ampBass, 5.0f },
                { ampMid, 7.2f }, { ampTreble, 6.0f }, { ampPresence, 5.8f }, { ampMaster, 7.4f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 5.0f }, { cabMicPos, 28.0f }, { cabLowCut, 90.0f }, { cabHighCut, 7600.0f }, { cabRoom, 16.0f },
                { modPower, 0.0f },
                { delayPower, 1.0f }, { delayType, 0.0f }, { delayTime, 410.0f }, { delayFeedback, 42.0f }, { delayMix, 28.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 56.0f }, { reverbTone, 56.0f }, { reverbMix, 14.0f },
                { outputLevel, -1.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "Woman Tone Sustain", "Lead", "woman tone warm creamy fuzz neck humbucker vintage",
            {
                { inputTrim, 0.5f }, { gatePower, 1.0f }, { gateThreshold, -52.0f },
                { compPower, 0.0f },
                { drivePower, 1.0f }, { driveType, 3.0f }, { driveGain, 54.0f }, { driveTone, 36.0f }, { driveLevel, 1.5f },
                { ampPower, 1.0f }, { ampModel, 5.0f }, { ampGain, 7.0f }, { ampBass, 5.6f },
                { ampMid, 7.4f }, { ampTreble, 3.8f }, { ampPresence, 4.0f }, { ampMaster, 7.6f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 5.0f }, { cabMicPos, 48.0f }, { cabLowCut, 75.0f }, { cabHighCut, 6500.0f }, { cabRoom, 20.0f },
                { modPower, 0.0f },
                { delayPower, 1.0f }, { delayType, 1.0f }, { delayTime, 330.0f }, { delayFeedback, 30.0f }, { delayMix, 20.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 48.0f }, { reverbTone, 46.0f }, { reverbMix, 12.0f },
                { outputLevel, -1.0f }, { limiterPower, 1.0f }
            }
        },

        // --- AMBIENT ---
        {
            "Ambient Shoegaze Cloud", "Ambient", "ambient shoegaze dreamy cloud chorus ping-pong hall",
            {
                { inputTrim, 0.0f }, { gatePower, 1.0f }, { gateThreshold, -64.0f },
                { compPower, 1.0f }, { compMode, 0.0f }, { compSustain, 52.0f }, { compLevel, 2.0f },
                { drivePower, 1.0f }, { driveType, 1.0f }, { driveGain, 42.0f }, { driveTone, 60.0f }, { driveLevel, 1.0f },
                { ampPower, 1.0f }, { ampModel, 3.0f }, { ampGain, 4.4f }, { ampBass, 4.8f },
                { ampMid, 5.6f }, { ampTreble, 6.5f }, { ampPresence, 6.0f }, { ampMaster, 6.0f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 2.0f }, { cabMicPos, 30.0f }, { cabLowCut, 80.0f }, { cabHighCut, 10200.0f }, { cabRoom, 24.0f },
                { modPower, 1.0f }, { modType, 0.0f }, { modRate, 0.55f }, { modDepth, 62.0f }, { modMix, 50.0f },
                { delayPower, 1.0f }, { delayType, 2.0f }, { delayTime, 520.0f }, { delayFeedback, 58.0f }, { delayMix, 40.0f },
                { reverbPower, 1.0f }, { reverbType, 2.0f }, { reverbDecay, 86.0f }, { reverbTone, 66.0f }, { reverbMix, 42.0f },
                { outputLevel, -0.5f }, { limiterPower, 1.0f }
            }
        },
        {
            "Cosmic Ping-Pong Clean", "Ambient", "space ambient clean wide stereo ping pong hall",
            {
                { inputTrim, 0.0f }, { gatePower, 1.0f }, { gateThreshold, -66.0f },
                { compPower, 1.0f }, { compMode, 0.0f }, { compSustain, 46.0f }, { compLevel, 2.0f },
                { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 1.0f }, { ampGain, 2.8f }, { ampBass, 5.2f },
                { ampMid, 5.0f }, { ampTreble, 6.6f }, { ampPresence, 6.4f }, { ampMaster, 6.4f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 3.0f }, { cabMicPos, 20.0f }, { cabLowCut, 70.0f }, { cabHighCut, 11500.0f }, { cabRoom, 20.0f },
                { modPower, 1.0f }, { modType, 0.0f }, { modRate, 0.45f }, { modDepth, 50.0f }, { modMix, 42.0f },
                { delayPower, 1.0f }, { delayType, 2.0f }, { delayTime, 480.0f }, { delayFeedback, 62.0f }, { delayMix, 44.0f },
                { reverbPower, 1.0f }, { reverbType, 2.0f }, { reverbDecay, 90.0f }, { reverbTone, 72.0f }, { reverbMix, 38.0f },
                { outputLevel, -0.5f }, { limiterPower, 1.0f }
            }
        },

        // --- FUNK & MOD ---
        {
            "Funky Auto-Wah Groove", "Funk & Mod", "funky auto-wah envelope filter funk strat clean",
            {
                { inputTrim, 1.5f }, { gatePower, 1.0f }, { gateThreshold, -62.0f },
                { compPower, 1.0f }, { compMode, 3.0f }, { compSustain, 68.0f }, { compLevel, 2.5f },
                { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 1.0f }, { ampGain, 3.2f }, { ampBass, 4.8f },
                { ampMid, 6.2f }, { ampTreble, 6.8f }, { ampPresence, 6.4f }, { ampMaster, 6.5f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 4.0f }, { cabMicPos, 18.0f }, { cabLowCut, 85.0f }, { cabHighCut, 11800.0f }, { cabRoom, 10.0f },
                { modPower, 0.0f }, { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 26.0f }, { reverbTone, 64.0f }, { reverbMix, 2.0f },
                { outputLevel, 0.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "Surf Drip Tremolo", "Funk & Mod", "surf spring drip tremolo blackface reverb vintage",
            {
                { inputTrim, 0.0f }, { gatePower, 1.0f }, { gateThreshold, -62.0f },
                { compPower, 0.0f }, { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 0.0f }, { ampGain, 3.8f }, { ampBass, 5.8f },
                { ampMid, 4.2f }, { ampTreble, 7.2f }, { ampPresence, 6.6f }, { ampMaster, 6.8f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 3.0f }, { cabMicPos, 18.0f }, { cabLowCut, 60.0f }, { cabHighCut, 11500.0f }, { cabRoom, 14.0f },
                { modPower, 1.0f }, { modType, 1.0f }, { modRate, 4.6f }, { modDepth, 68.0f }, { modMix, 82.0f },
                { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 0.0f }, { reverbDecay, 72.0f }, { reverbTone, 70.0f }, { reverbMix, 34.0f },
                { outputLevel, 0.0f }, { limiterPower, 1.0f }
            }
        },
        {
            "Rotary Swirling Clean", "Funk & Mod", "rotary leslie speaker swirl psychedelic clean chime",
            {
                { inputTrim, 0.0f }, { gatePower, 1.0f }, { gateThreshold, -62.0f },
                { compPower, 1.0f }, { compMode, 0.0f }, { compSustain, 38.0f }, { compLevel, 1.5f },
                { drivePower, 1.0f }, { driveType, 1.0f }, { driveGain, 24.0f }, { driveTone, 56.0f }, { driveLevel, 1.0f },
                { ampPower, 1.0f }, { ampModel, 3.0f }, { ampGain, 4.2f }, { ampBass, 5.2f },
                { ampMid, 5.8f }, { ampTreble, 6.2f }, { ampPresence, 5.8f }, { ampMaster, 6.5f }, { ampBright, 0.0f },
                { cabPower, 1.0f }, { cabModel, 2.0f }, { cabMicPos, 24.0f }, { cabLowCut, 70.0f }, { cabHighCut, 10200.0f }, { cabRoom, 18.0f },
                { modPower, 1.0f }, { modType, 3.0f }, { modRate, 4.2f }, { modDepth, 72.0f }, { modMix, 78.0f },
                { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 44.0f }, { reverbTone, 58.0f }, { reverbMix, 12.0f },
                { outputLevel, 0.0f }, { limiterPower, 1.0f }
            }
        },

        // --- STUDIO DI ---
        {
            "Direct Studio Funk DI", "Studio DI", "direct di console funk studio fet comp clean sparkly",
            {
                { inputTrim, 1.0f }, { gatePower, 1.0f }, { gateThreshold, -64.0f },
                { compPower, 1.0f }, { compMode, 1.0f }, { compSustain, 70.0f }, { compLevel, 3.0f },
                { drivePower, 0.0f },
                { ampPower, 1.0f }, { ampModel, 9.0f }, { ampGain, 3.0f }, { ampBass, 4.6f },
                { ampMid, 5.8f }, { ampTreble, 6.6f }, { ampPresence, 6.4f }, { ampMaster, 6.5f }, { ampBright, 1.0f },
                { cabPower, 1.0f }, { cabModel, 7.0f }, { cabMicPos, 10.0f }, { cabLowCut, 75.0f }, { cabHighCut, 15000.0f }, { cabRoom, 8.0f },
                { modPower, 1.0f }, { modType, 0.0f }, { modRate, 0.8f }, { modDepth, 24.0f }, { modMix, 20.0f },
                { delayPower, 0.0f },
                { reverbPower, 1.0f }, { reverbType, 1.0f }, { reverbDecay, 28.0f }, { reverbTone, 68.0f }, { reverbMix, 4.0f },
                { outputLevel, 0.0f }, { limiterPower, 1.0f }
            }
        }
    };

    return presets;
}

inline void applyPresetToState(juce::AudioProcessorValueTreeState& apvts, const FactoryPreset& preset)
{
    for (auto* param : apvts.processor.getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
        {
            const auto id = ranged->getParameterID();
            bool found = false;
            for (const auto& [key, val] : preset.values)
            {
                if (id == key)
                {
                    ranged->setValueNotifyingHost(ranged->convertTo0to1(val));
                    found = true;
                    break;
                }
            }
            if (!found)
                ranged->setValueNotifyingHost(ranged->getDefaultValue());
        }
    }
}

} // namespace openrig
