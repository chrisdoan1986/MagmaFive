#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::StringArray voiceModeNames()
    {
        return { "Round Robin Forward", "Round Robin Backward", "Round Robin Random", "Unison Staccato", "Unison Legato", "Mono Stack" };
    }

    juce::StringArray subWaveNames()
    {
        return { "Sine", "Triangle", "Saw", "Square" };
    }

    juce::StringArray subOctaveNames()
    {
        return { "-1 Oct", "-2 Oct" };
    }

    juce::StringArray lfoSyncNames()
    {
        return { "Free", "1/16", "1/8", "1/4", "1/2", "1 Bar", "2 Bars" };
    }

    juce::StringArray factoryPresetNames()
    {
        return { "Idle Current", "Black Glass Organ", "Detroit Ash Pad", "Labyrinth Choir",
                 "Monolith Bass", "The 95 Lead", "House Lights Drone", "Ruin Bloom" };
    }

    double syncBeatsForChoice (int choice)
    {
        switch (choice)
        {
            case 1:  return 0.25;
            case 2:  return 0.5;
            case 3:  return 1.0;
            case 4:  return 2.0;
            case 5:  return 4.0;
            case 6:  return 8.0;
            default: return 0.0;
        }
    }

    float cmosShape (float x, float amount)
    {
        const auto a = juce::jlimit (0.0f, 1.0f, amount);
        const auto pre = x * (1.0f + a * 10.0f);
        const auto asym = pre + a * 0.10f;
        const auto crushed = std::tanh (asym * (1.0f + a * 6.0f));
        const auto steps = 2048.0f - a * 1850.0f;
        const auto quantized = std::round (crushed * steps) / steps;
        return juce::jmap (a, pre, quantized);
    }

    template <typename T>
    T clamp (T value, T low, T high)
    {
        return std::max (low, std::min (value, high));
    }

    float centsToRatio (float cents)
    {
        return std::pow (2.0f, cents / 1200.0f);
    }
}

MagmaFiveAudioProcessor::MagmaFiveAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    heldNotes.fill (false);
    sustainedNotes.fill (false);
}

int MagmaFiveAudioProcessor::getNumPrograms()
{
    return factoryPresetNames().size();
}

int MagmaFiveAudioProcessor::getCurrentProgram()
{
    return currentProgram;
}

const juce::String MagmaFiveAudioProcessor::getProgramName (int index)
{
    const auto names = factoryPresetNames();
    if (juce::isPositiveAndBelow (index, names.size()))
        return names[index];

    return {};
}

juce::StringArray MagmaFiveAudioProcessor::getFactoryPresetNames() const
{
    return factoryPresetNames();
}

void MagmaFiveAudioProcessor::setCurrentProgram (int index)
{
    applyFactoryPreset (index);
}

void MagmaFiveAudioProcessor::setParameterPlain (const juce::String& parameterID, float plainValue)
{
    if (auto* parameter = apvts.getParameter (parameterID))
    {
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
        parameter->endChangeGesture();
    }
}

void MagmaFiveAudioProcessor::applyFactoryPreset (int index)
{
    currentProgram = juce::jlimit (0, getNumPrograms() - 1, index);

    auto set = [this] (const juce::String& parameterID, float value)
    {
        setParameterPlain (parameterID, value);
    };

    // All presets are original Murmer patches. Choice parameters use zero-based indices.
    switch (currentProgram)
    {
        case 0: // Idle Current: articulate rotating plucks with unstable edges.
            set ("voiceMode", 0); set ("waveMorph", 0.42f); set ("subLevel", 0.22f); set ("subWave", 3); set ("subOctave", 0);
            set ("cutoff", 2200.0f); set ("resonance", 0.38f); set ("filterEnv", 0.42f); set ("keyTrack", 0.38f);
            set ("attack", 0.010f); set ("decay", 0.42f); set ("sustain", 0.45f); set ("release", 0.90f);
            set ("lfoRate", 0.70f); set ("lfoSync", 2); set ("loopEnv", 0.18f); set ("lfoToPitch", 0.02f); set ("lfoToFilter", 0.22f);
            set ("drift", 0.18f); set ("wow", 0.14f); set ("flutter", 0.08f); set ("ember", 0.14f); set ("ash", 0.12f); set ("envScatter", 0.18f);
            set ("phaseWarp", 0.20f); set ("fold", 0.22f); set ("cmos", 0.10f); set ("drive", 0.26f); set ("outputDrive", 0.10f);
            set ("spread", 0.78f); set ("unisonDetune", 0.10f); set ("pulse", 0.20f); set ("tremble", 0.10f); set ("ruin", 0.08f); set ("skyline", 0.20f);
            set ("bendRange", 2.0f); set ("modVibrato", 0.24f); set ("modFilter", 0.30f); set ("pressureFilter", 0.26f); set ("reverb", 0.24f); set ("output", 0.72f);
            break;

        case 1: // Black Glass Organ: stacked, glassy, slightly cracked.
            set ("voiceMode", 4); set ("waveMorph", 0.22f); set ("subLevel", 0.16f); set ("subWave", 0); set ("subOctave", 0);
            set ("cutoff", 3100.0f); set ("resonance", 0.28f); set ("filterEnv", 0.10f); set ("keyTrack", 0.50f);
            set ("attack", 0.030f); set ("decay", 1.80f); set ("sustain", 0.92f); set ("release", 1.70f);
            set ("lfoRate", 0.35f); set ("lfoSync", 0); set ("loopEnv", 0.10f); set ("lfoToPitch", 0.01f); set ("lfoToFilter", 0.10f);
            set ("drift", 0.12f); set ("wow", 0.16f); set ("flutter", 0.04f); set ("ember", 0.05f); set ("ash", 0.10f); set ("envScatter", 0.08f);
            set ("phaseWarp", 0.12f); set ("fold", 0.10f); set ("cmos", 0.05f); set ("drive", 0.18f); set ("outputDrive", 0.06f);
            set ("spread", 0.92f); set ("unisonDetune", 0.28f); set ("pulse", 0.14f); set ("tremble", 0.08f); set ("ruin", 0.06f); set ("skyline", 0.42f);
            set ("bendRange", 2.0f); set ("modVibrato", 0.18f); set ("modFilter", 0.18f); set ("pressureFilter", 0.28f); set ("reverb", 0.38f); set ("output", 0.68f);
            break;

        case 2: // Detroit Ash Pad: wide, dirty, slow-moving bed.
            set ("voiceMode", 0); set ("waveMorph", 0.36f); set ("subLevel", 0.30f); set ("subWave", 1); set ("subOctave", 1);
            set ("cutoff", 1150.0f); set ("resonance", 0.46f); set ("filterEnv", 0.18f); set ("keyTrack", 0.28f);
            set ("attack", 0.80f); set ("decay", 2.20f); set ("sustain", 0.78f); set ("release", 4.80f);
            set ("lfoRate", 0.18f); set ("lfoSync", 4); set ("loopEnv", 0.38f); set ("lfoToPitch", 0.03f); set ("lfoToFilter", 0.34f);
            set ("drift", 0.30f); set ("wow", 0.24f); set ("flutter", 0.08f); set ("ember", 0.16f); set ("ash", 0.28f); set ("envScatter", 0.34f);
            set ("phaseWarp", 0.25f); set ("fold", 0.28f); set ("cmos", 0.18f); set ("drive", 0.32f); set ("outputDrive", 0.12f);
            set ("spread", 0.96f); set ("unisonDetune", 0.20f); set ("pulse", 0.34f); set ("tremble", 0.30f); set ("ruin", 0.18f); set ("skyline", 0.55f);
            set ("bendRange", 5.0f); set ("modVibrato", 0.20f); set ("modFilter", 0.44f); set ("pressureFilter", 0.38f); set ("reverb", 0.46f); set ("output", 0.66f);
            break;

        case 3: // Labyrinth Choir: breathy unison swarm.
            set ("voiceMode", 4); set ("waveMorph", 0.16f); set ("subLevel", 0.08f); set ("subWave", 0); set ("subOctave", 0);
            set ("cutoff", 2600.0f); set ("resonance", 0.32f); set ("filterEnv", 0.06f); set ("keyTrack", 0.42f);
            set ("attack", 0.32f); set ("decay", 3.00f); set ("sustain", 0.86f); set ("release", 3.40f);
            set ("lfoRate", 0.23f); set ("lfoSync", 0); set ("loopEnv", 0.24f); set ("lfoToPitch", 0.04f); set ("lfoToFilter", 0.18f);
            set ("drift", 0.22f); set ("wow", 0.20f); set ("flutter", 0.05f); set ("ember", 0.09f); set ("ash", 0.18f); set ("envScatter", 0.22f);
            set ("phaseWarp", 0.08f); set ("fold", 0.08f); set ("cmos", 0.02f); set ("drive", 0.14f); set ("outputDrive", 0.05f);
            set ("spread", 1.00f); set ("unisonDetune", 0.36f); set ("pulse", 0.18f); set ("tremble", 0.18f); set ("ruin", 0.02f); set ("skyline", 0.68f);
            set ("bendRange", 2.0f); set ("modVibrato", 0.30f); set ("modFilter", 0.22f); set ("pressureFilter", 0.34f); set ("reverb", 0.58f); set ("output", 0.64f);
            break;

        case 4: // Monolith Bass: mono stack, thick sub, controllable bite.
            set ("voiceMode", 5); set ("waveMorph", 0.64f); set ("subLevel", 0.52f); set ("subWave", 3); set ("subOctave", 0);
            set ("cutoff", 620.0f); set ("resonance", 0.30f); set ("filterEnv", 0.54f); set ("keyTrack", 0.18f);
            set ("attack", 0.006f); set ("decay", 0.36f); set ("sustain", 0.64f); set ("release", 0.30f);
            set ("lfoRate", 0.90f); set ("lfoSync", 3); set ("loopEnv", 0.08f); set ("lfoToPitch", 0.00f); set ("lfoToFilter", 0.10f);
            set ("drift", 0.08f); set ("wow", 0.10f); set ("flutter", 0.03f); set ("ember", 0.05f); set ("ash", 0.08f); set ("envScatter", 0.08f);
            set ("phaseWarp", 0.30f); set ("fold", 0.26f); set ("cmos", 0.14f); set ("drive", 0.44f); set ("outputDrive", 0.18f);
            set ("spread", 0.28f); set ("unisonDetune", 0.08f); set ("pulse", 0.08f); set ("tremble", 0.04f); set ("ruin", 0.22f); set ("skyline", 0.04f);
            set ("bendRange", 12.0f); set ("modVibrato", 0.10f); set ("modFilter", 0.46f); set ("pressureFilter", 0.18f); set ("reverb", 0.08f); set ("output", 0.76f);
            break;

        case 5: // The 95 Lead: unstable guitar-adjacent lead voice.
            set ("voiceMode", 3); set ("waveMorph", 0.72f); set ("subLevel", 0.18f); set ("subWave", 2); set ("subOctave", 0);
            set ("cutoff", 3600.0f); set ("resonance", 0.52f); set ("filterEnv", 0.32f); set ("keyTrack", 0.46f);
            set ("attack", 0.012f); set ("decay", 0.72f); set ("sustain", 0.58f); set ("release", 1.10f);
            set ("lfoRate", 5.10f); set ("lfoSync", 0); set ("loopEnv", 0.05f); set ("lfoToPitch", 0.02f); set ("lfoToFilter", 0.14f);
            set ("drift", 0.14f); set ("wow", 0.12f); set ("flutter", 0.07f); set ("ember", 0.10f); set ("ash", 0.11f); set ("envScatter", 0.12f);
            set ("phaseWarp", 0.38f); set ("fold", 0.36f); set ("cmos", 0.12f); set ("drive", 0.38f); set ("outputDrive", 0.16f);
            set ("spread", 0.74f); set ("unisonDetune", 0.16f); set ("pulse", 0.10f); set ("tremble", 0.12f); set ("ruin", 0.24f); set ("skyline", 0.22f);
            set ("bendRange", 7.0f); set ("modVibrato", 0.46f); set ("modFilter", 0.18f); set ("pressureFilter", 0.30f); set ("reverb", 0.24f); set ("output", 0.70f);
            break;

        case 6: // House Lights Drone: long-hold texture for ambient beds.
            set ("voiceMode", 2); set ("waveMorph", 0.30f); set ("subLevel", 0.34f); set ("subWave", 1); set ("subOctave", 1);
            set ("cutoff", 900.0f); set ("resonance", 0.48f); set ("filterEnv", -0.10f); set ("keyTrack", 0.16f);
            set ("attack", 1.60f); set ("decay", 4.40f); set ("sustain", 0.88f); set ("release", 8.00f);
            set ("lfoRate", 0.12f); set ("lfoSync", 5); set ("loopEnv", 0.52f); set ("lfoToPitch", 0.05f); set ("lfoToFilter", 0.38f);
            set ("drift", 0.38f); set ("wow", 0.34f); set ("flutter", 0.12f); set ("ember", 0.24f); set ("ash", 0.32f); set ("envScatter", 0.46f);
            set ("phaseWarp", 0.22f); set ("fold", 0.18f); set ("cmos", 0.18f); set ("drive", 0.24f); set ("outputDrive", 0.08f);
            set ("spread", 1.00f); set ("unisonDetune", 0.30f); set ("pulse", 0.44f); set ("tremble", 0.42f); set ("ruin", 0.10f); set ("skyline", 0.72f);
            set ("bendRange", 2.0f); set ("modVibrato", 0.22f); set ("modFilter", 0.50f); set ("pressureFilter", 0.42f); set ("reverb", 0.66f); set ("output", 0.62f);
            break;

        default: // Ruin Bloom: cracked pad / aggressive texture.
            set ("voiceMode", 0); set ("waveMorph", 0.80f); set ("subLevel", 0.28f); set ("subWave", 3); set ("subOctave", 0);
            set ("cutoff", 1450.0f); set ("resonance", 0.62f); set ("filterEnv", 0.28f); set ("keyTrack", 0.32f);
            set ("attack", 0.18f); set ("decay", 1.40f); set ("sustain", 0.64f); set ("release", 2.60f);
            set ("lfoRate", 0.45f); set ("lfoSync", 3); set ("loopEnv", 0.34f); set ("lfoToPitch", 0.06f); set ("lfoToFilter", 0.32f);
            set ("drift", 0.28f); set ("wow", 0.26f); set ("flutter", 0.12f); set ("ember", 0.28f); set ("ash", 0.28f); set ("envScatter", 0.36f);
            set ("phaseWarp", 0.44f); set ("fold", 0.54f); set ("cmos", 0.40f); set ("drive", 0.44f); set ("outputDrive", 0.24f);
            set ("spread", 0.88f); set ("unisonDetune", 0.24f); set ("pulse", 0.28f); set ("tremble", 0.34f); set ("ruin", 0.62f); set ("skyline", 0.38f);
            set ("bendRange", 5.0f); set ("modVibrato", 0.24f); set ("modFilter", 0.42f); set ("pressureFilter", 0.46f); set ("reverb", 0.40f); set ("output", 0.60f);
            break;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout MagmaFiveAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto addFloat = [&params] (const juce::String& id, const juce::String& name,
                              float min, float max, float def,
                              float skew = 1.0f, const juce::String& suffix = {})
    {
        juce::NormalisableRange<float> range { min, max };
        range.setSkewForCentre (skew == 1.0f ? (min + max) * 0.5f : skew);
        params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def, suffix));
    };

    params.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "voiceMode", 1 }, "Voice Mode", voiceModeNames(), 0));

    addFloat ("waveMorph",     "Wave Morph",      0.0f,    1.0f,  0.35f);
    addFloat ("subLevel",      "Sub Level",       0.0f,    1.0f,  0.25f);
    params.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "subWave", 1 }, "Sub Waveform", subWaveNames(), 3));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "subOctave", 1 }, "Sub Octave", subOctaveNames(), 0));
    addFloat ("cutoff",        "Filter Cutoff",   40.0f, 18000.0f, 2400.0f, 900.0f, " Hz");
    addFloat ("resonance",     "Resonance",       0.05f,   0.95f, 0.35f);
    addFloat ("filterEnv",     "Filter Env",     -1.0f,    1.0f,  0.25f);
    addFloat ("keyTrack",      "Key Tracking",    0.0f,    1.0f,  0.20f);

    addFloat ("attack",        "Attack",          0.001f,  5.0f,  0.015f, 0.25f, " s");
    addFloat ("decay",         "Decay",           0.005f,  6.0f,  0.25f,  0.40f, " s");
    addFloat ("sustain",       "Sustain",         0.0f,    1.0f,  0.72f);
    addFloat ("release",       "Release",         0.005f, 10.0f,  0.50f,  0.70f, " s");

    addFloat ("lfoRate",       "LFO Rate",        0.02f,  20.0f,  0.50f,  1.0f, " Hz");
    params.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "lfoSync", 1 }, "LFO Sync", lfoSyncNames(), 0));
    addFloat ("loopEnv",       "Looping Env",     0.0f,    1.0f,  0.00f);
    addFloat ("lfoToPitch",    "LFO to Pitch",    0.0f,    1.0f,  0.02f);
    addFloat ("lfoToFilter",   "LFO to Filter",   0.0f,    1.0f,  0.15f);

    addFloat ("drift",         "Drift",           0.0f,    1.0f,  0.12f);
    addFloat ("wow",           "Wow",             0.0f,    1.0f,  0.12f);
    addFloat ("flutter",       "Flutter",         0.0f,    1.0f,  0.06f);
    addFloat ("ember",         "Pitch Embers",    0.0f,    1.0f,  0.08f);
    addFloat ("ash",           "Amp/Air Ash",     0.0f,    1.0f,  0.08f);
    addFloat ("envScatter",    "Env Scatter",     0.0f,    1.0f,  0.10f);

    addFloat ("phaseWarp",     "Phase Distort",   0.0f,    1.0f,  0.15f);
    addFloat ("fold",          "Wavefolder",      0.0f,    1.0f,  0.20f);
    addFloat ("cmos",          "Stereo CMOS",     0.0f,    1.0f,  0.00f);
    addFloat ("drive",         "Voice Drive",     0.0f,    1.0f,  0.25f);
    addFloat ("outputDrive",   "Signal Overdrive",0.0f,    1.0f,  0.10f);
    addFloat ("spread",        "Stereo Spread",   0.0f,    1.0f,  0.65f);
    addFloat ("unisonDetune",  "Unison Detune",   0.0f,    1.0f,  0.12f);

    addFloat ("pulse",         "Pulse",           0.0f,    1.0f,  0.0f);
    addFloat ("tremble",       "Tremble",         0.0f,    1.0f,  0.0f);
    addFloat ("ruin",          "Ruin",            0.0f,    1.0f,  0.0f);
    addFloat ("skyline",       "Skyline",         0.0f,    1.0f,  0.0f);

    addFloat ("bendRange",     "Pitch Bend Range",0.0f,   24.0f,  2.0f,  7.0f,  " st");
    addFloat ("modVibrato",    "Mod Wheel Vibrato",0.0f,   1.0f,  0.25f);
    addFloat ("modFilter",     "Mod Wheel Filter",0.0f,    1.0f,  0.20f);
    addFloat ("pressureFilter", "Aftertouch Filter",0.0f,   1.0f,  0.20f);

    addFloat ("reverb",        "Plate Reverb",    0.0f,    1.0f,  0.18f);
    addFloat ("output",        "Output",          0.0f,    1.0f,  0.75f);

    return { params.begin(), params.end() };
}

void MagmaFiveAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    for (auto& voice : voices)
        voice.prepare (sampleRate, samplesPerBlock);

    reverb.setSampleRate (sampleRate);
    updateReverb (*apvts.getRawParameterValue ("reverb"));
}

void MagmaFiveAudioProcessor::releaseResources()
{
}

bool MagmaFiveAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

MagmaFiveAudioProcessor::RenderParams MagmaFiveAudioProcessor::readParams() const
{
    RenderParams p;
    p.voiceMode     = static_cast<VoiceMode> ((int) *apvts.getRawParameterValue ("voiceMode"));
    p.waveMorph     = *apvts.getRawParameterValue ("waveMorph");
    p.subLevel      = *apvts.getRawParameterValue ("subLevel");
    p.subWave       = static_cast<int> (*apvts.getRawParameterValue ("subWave"));
    p.subOctave     = static_cast<int> (*apvts.getRawParameterValue ("subOctave"));
    p.cutoff        = *apvts.getRawParameterValue ("cutoff");
    p.resonance     = *apvts.getRawParameterValue ("resonance");
    p.filterEnv     = *apvts.getRawParameterValue ("filterEnv");
    p.keyTrack      = *apvts.getRawParameterValue ("keyTrack");
    p.attack        = *apvts.getRawParameterValue ("attack");
    p.decay         = *apvts.getRawParameterValue ("decay");
    p.sustain       = *apvts.getRawParameterValue ("sustain");
    p.release       = *apvts.getRawParameterValue ("release");
    p.lfoRate       = *apvts.getRawParameterValue ("lfoRate");
    p.lfoSync       = static_cast<int> (*apvts.getRawParameterValue ("lfoSync"));
    p.loopEnv       = *apvts.getRawParameterValue ("loopEnv");
    p.lfoToPitch    = *apvts.getRawParameterValue ("lfoToPitch");
    p.lfoToFilter   = *apvts.getRawParameterValue ("lfoToFilter");
    p.drift         = *apvts.getRawParameterValue ("drift");
    p.wow           = *apvts.getRawParameterValue ("wow");
    p.flutter       = *apvts.getRawParameterValue ("flutter");
    p.ember         = *apvts.getRawParameterValue ("ember");
    p.ash           = *apvts.getRawParameterValue ("ash");
    p.envScatter    = *apvts.getRawParameterValue ("envScatter");
    p.phaseWarp     = *apvts.getRawParameterValue ("phaseWarp");
    p.fold          = *apvts.getRawParameterValue ("fold");
    p.cmos          = *apvts.getRawParameterValue ("cmos");
    p.drive         = *apvts.getRawParameterValue ("drive");
    p.outputDrive   = *apvts.getRawParameterValue ("outputDrive");
    p.spread        = *apvts.getRawParameterValue ("spread");
    p.unisonDetune  = *apvts.getRawParameterValue ("unisonDetune");
    p.pulseMacro    = *apvts.getRawParameterValue ("pulse");
    p.trembleMacro  = *apvts.getRawParameterValue ("tremble");
    p.ruinMacro     = *apvts.getRawParameterValue ("ruin");
    p.skylineMacro  = *apvts.getRawParameterValue ("skyline");
    p.pitchBendRange = *apvts.getRawParameterValue ("bendRange");
    p.modToVibrato  = *apvts.getRawParameterValue ("modVibrato");
    p.modToFilter   = *apvts.getRawParameterValue ("modFilter");
    p.pressureToFilter = *apvts.getRawParameterValue ("pressureFilter");
    updateLiveMidiParams (p);
    p.reverb        = *apvts.getRawParameterValue ("reverb");
    p.output        = *apvts.getRawParameterValue ("output");

    // Murmer macro layer. These are performance-friendly offsets on top of the detailed controls.
    p.loopEnv      = juce::jlimit (0.0f, 1.0f, p.loopEnv + p.pulseMacro * 0.45f);
    p.lfoToFilter  = juce::jlimit (0.0f, 1.0f, p.lfoToFilter + p.pulseMacro * 0.30f);
    p.lfoToPitch   = juce::jlimit (0.0f, 1.0f, p.lfoToPitch + p.pulseMacro * 0.06f);

    const auto livingTremble = juce::jlimit (0.0f, 1.0f, p.trembleMacro + p.ccTremble * 0.65f);
    p.drift        = juce::jlimit (0.0f, 1.0f, p.drift + livingTremble * 0.34f);
    p.wow          = juce::jlimit (0.0f, 1.0f, p.wow + livingTremble * 0.26f);
    p.flutter      = juce::jlimit (0.0f, 1.0f, p.flutter + livingTremble * 0.18f);
    p.ember        = juce::jlimit (0.0f, 1.0f, p.ember + livingTremble * 0.22f);

    p.fold         = juce::jlimit (0.0f, 1.0f, p.fold + p.ruinMacro * 0.32f);
    p.cmos         = juce::jlimit (0.0f, 1.0f, p.cmos + p.ruinMacro * 0.38f);
    p.drive        = juce::jlimit (0.0f, 1.0f, p.drive + p.ruinMacro * 0.26f);
    p.outputDrive  = juce::jlimit (0.0f, 1.0f, p.outputDrive + p.ruinMacro * 0.20f);

    p.spread       = juce::jlimit (0.0f, 1.0f, p.spread + p.skylineMacro * 0.25f);
    p.reverb       = juce::jlimit (0.0f, 1.0f, p.reverb + p.skylineMacro * 0.34f);

    p.cutoff       = juce::jlimit (40.0f, 18000.0f, p.cutoff * std::pow (2.0f, (p.ccBrightness - 0.5f) * 2.0f));
    p.output       = juce::jlimit (0.0f, 1.0f, p.output * p.expression);
    return p;
}

void MagmaFiveAudioProcessor::updateLiveMidiParams (RenderParams& params) const
{
    params.pitchBendCents = pitchBendNormalized * params.pitchBendRange * 100.0f;
    params.modWheel = modWheelValue;
    params.aftertouch = aftertouchValue;
    params.ccBrightness = ccBrightnessValue;
    params.ccTremble = ccTrembleValue;
    params.expression = expressionValue;
}

void MagmaFiveAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    buffer.clear();

    auto params = readParams();

    if (params.lfoSync > 0)
    {
        double hostBpm = 120.0;

        if (auto* playHead = getPlayHead())
            if (auto position = playHead->getPosition())
                if (auto bpm = position->getBpm())
                    hostBpm = *bpm;

        const auto beats = syncBeatsForChoice (params.lfoSync);
        if (beats > 0.0)
            params.lfoRate = (float) ((hostBpm / 60.0) / beats);
    }

    updateReverb (params.reverb);

    std::vector<std::pair<int, juce::MidiMessage>> midiEvents;
    midiEvents.reserve ((size_t) midiMessages.getNumEvents());

    juce::MidiMessage msg;
    int samplePosition = 0;
    juce::MidiBuffer::Iterator it (midiMessages);
    while (it.getNextEvent (msg, samplePosition))
        midiEvents.emplace_back (samplePosition, msg);

    size_t eventIndex = 0;
    const int numSamples = buffer.getNumSamples();
    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        while (eventIndex < midiEvents.size() && midiEvents[eventIndex].first == sample)
        {
            handleMidiMessage (midiEvents[eventIndex].second, params);
            updateLiveMidiParams (params);
            ++eventIndex;
        }

        float l = 0.0f;
        float r = 0.0f;

        for (auto& voice : voices)
        {
            if (! voice.isSounding())
                continue;

            const auto mono = voice.renderSample (params);
            const auto pan = clamp (voice.pan * params.spread, -1.0f, 1.0f);
            const auto leftGain  = std::sqrt (0.5f * (1.0f - pan));
            const auto rightGain = std::sqrt (0.5f * (1.0f + pan));
            l += mono * leftGain;
            r += mono * rightGain;
        }

        if (params.cmos > 0.0001f)
        {
            const auto preL = l;
            const auto preR = r;
            l = cmosShape (preL + preR * params.cmos * 0.12f, params.cmos);
            r = cmosShape (preR - preL * params.cmos * 0.12f, params.cmos);
        }

        const auto driveGain = 1.0f + params.outputDrive * 14.0f;
        l = std::tanh (l * driveGain) / std::tanh (driveGain);
        r = std::tanh (r * driveGain) / std::tanh (driveGain);

        left[sample] = l * params.output;
        if (right != nullptr)
            right[sample] = r * params.output;
    }

    if (right != nullptr)
        reverb.processStereo (left, right, numSamples);
    else
        reverb.processMono (left, numSamples);
}

void MagmaFiveAudioProcessor::handleMidiMessage (const juce::MidiMessage& message, const RenderParams& params)
{
    if (message.isNoteOn())
    {
        noteOn (message.getNoteNumber(), message.getFloatVelocity(), params);
        return;
    }

    if (message.isNoteOff())
    {
        const int note = message.getNoteNumber();
        if (note >= 0 && note < 128)
        {
            heldNotes[(size_t) note] = false;

            if (sustainPedalDown)
            {
                sustainedNotes[(size_t) note] = true;
                return;
            }
        }

        noteOff (note, params);
        return;
    }

    if (message.isPitchWheel())
    {
        // 14-bit MIDI pitch wheel: 0..16383, centered at 8192.
        pitchBendNormalized = juce::jlimit (-1.0f, 1.0f, ((float) message.getPitchWheelValue() - 8192.0f) / 8192.0f);
        return;
    }

    if (message.isController())
    {
        const auto cc = message.getControllerNumber();
        const auto value = (float) message.getControllerValue() / 127.0f;

        if (cc == 1)
        {
            // Mod wheel: vibrato and filter performance amount.
            modWheelValue = value;
            return;
        }

        if (cc == 2)
        {
            // Breath controller: extra tremble/instability for expressive controllers.
            ccTrembleValue = value;
            return;
        }

        if (cc == 11)
        {
            // Expression pedal.
            expressionValue = value;
            return;
        }

        if (cc == 74)
        {
            // MIDI brightness/cutoff. Default is 0.5, so untouched controllers do not skew the patch.
            ccBrightnessValue = value;
            return;
        }

        if (cc == 64)
        {
            // Sustain pedal.
            const bool newSustainState = message.getControllerValue() >= 64;
            if (sustainPedalDown && ! newSustainState)
            {
                sustainPedalDown = false;
                releaseSustainedNotes (params);
            }
            else
            {
                sustainPedalDown = newSustainState;
            }
            return;
        }

        if (cc == 120 || cc == 123)
        {
            heldNotes.fill (false);
            sustainedNotes.fill (false);
            lastHeldNote = -1;
            sustainPedalDown = false;
            for (auto& voice : voices)
                voice.stop();
            return;
        }
    }

    if (message.isChannelPressure())
    {
        aftertouchValue = (float) message.getChannelPressureValue() / 127.0f;
        return;
    }

    if (message.isAftertouch())
    {
        aftertouchValue = (float) message.getAfterTouchValue() / 127.0f;
        return;
    }

    if (message.isAllNotesOff() || message.isAllSoundOff())
    {
        heldNotes.fill (false);
        sustainedNotes.fill (false);
        lastHeldNote = -1;
        sustainPedalDown = false;
        for (auto& voice : voices)
            voice.stop();
    }
}

void MagmaFiveAudioProcessor::releaseSustainedNotes (const RenderParams& params)
{
    for (int note = 0; note < 128; ++note)
    {
        if (sustainedNotes[(size_t) note] && ! heldNotes[(size_t) note])
            noteOff (note, params);

        sustainedNotes[(size_t) note] = false;
    }
}

void MagmaFiveAudioProcessor::noteOn (int midiNote, float velocity, const RenderParams& params)
{
    const bool hadHeldNotes = std::any_of (heldNotes.begin(), heldNotes.end(), [] (bool held) { return held; });
    heldNotes[(size_t) midiNote] = true;
    sustainedNotes[(size_t) midiNote] = false;
    lastHeldNote = midiNote;

    if (params.voiceMode == VoiceMode::roundRobinForward || params.voiceMode == VoiceMode::roundRobinBackward || params.voiceMode == VoiceMode::roundRobinRandom)
    {
        const int voiceIndex = chooseRoundRobinVoice (params.voiceMode);
        const float pan = numVoices > 1 ? juce::jmap ((float) voiceIndex, 0.0f, (float) numVoices - 1.0f, -1.0f, 1.0f) : 0.0f;
        voices[(size_t) voiceIndex].start (midiNote, velocity, params, 0.0, pan);
        return;
    }

    if (params.voiceMode == VoiceMode::unisonStaccato)
        setUnisonToNote (midiNote, velocity, params, true);
    else if (params.voiceMode == VoiceMode::unisonLegato)
        setUnisonToNote (midiNote, velocity, params, ! hadHeldNotes);
    else
        setUnisonToNote (midiNote, velocity, params, true);
}

void MagmaFiveAudioProcessor::noteOff (int midiNote, const RenderParams& params)
{
    heldNotes[(size_t) midiNote] = false;

    if (params.voiceMode == VoiceMode::roundRobinForward || params.voiceMode == VoiceMode::roundRobinBackward || params.voiceMode == VoiceMode::roundRobinRandom)
    {
        for (auto& voice : voices)
            if (voice.midiNote == midiNote)
                voice.stop();
        return;
    }

    const int nextNote = findLastHeldNote();
    if (nextNote < 0)
    {
        lastHeldNote = -1;
        for (auto& voice : voices)
            voice.stop();
    }
    else
    {
        lastHeldNote = nextNote;
        setUnisonToNote (nextNote, 1.0f, params, false);
    }
}

int MagmaFiveAudioProcessor::chooseRoundRobinVoice (VoiceMode mode)
{
    if (mode == VoiceMode::roundRobinRandom)
        return random.nextInt (numVoices);

    const int chosen = rrIndex;

    if (mode == VoiceMode::roundRobinForward)
        rrIndex = (rrIndex + 1) % numVoices;
    else
        rrIndex = (rrIndex + numVoices - 1) % numVoices;

    return chosen;
}

int MagmaFiveAudioProcessor::findLastHeldNote() const
{
    if (lastHeldNote >= 0 && heldNotes[(size_t) lastHeldNote])
        return lastHeldNote;

    for (int note = 127; note >= 0; --note)
        if (heldNotes[(size_t) note])
            return note;

    return -1;
}

void MagmaFiveAudioProcessor::setUnisonToNote (int midiNote, float velocity, const RenderParams& params, bool retrigger)
{
    for (int i = 0; i < numVoices; ++i)
    {
        const auto centred = (float) i - ((float) numVoices - 1.0f) * 0.5f;
        const auto detuneCents = centred * params.unisonDetune * 18.0f;
        const auto pan = numVoices > 1 ? juce::jmap ((float) i, 0.0f, (float) numVoices - 1.0f, -1.0f, 1.0f) : 0.0f;

        if (retrigger || ! voices[(size_t) i].isSounding())
            voices[(size_t) i].start (midiNote, velocity, params, detuneCents, pan);
        else
            voices[(size_t) i].setTargetNote (midiNote, detuneCents);
    }
}

void MagmaFiveAudioProcessor::updateReverb (float wet)
{
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.52f + wet * 0.38f;
    rp.damping = 0.42f;
    rp.wetLevel = wet * 0.45f;
    rp.dryLevel = 1.0f - wet * 0.20f;
    rp.width = 0.90f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
}

std::array<float, 5> MagmaFiveAudioProcessor::getVoiceActivity() const
{
    std::array<float, 5> activity{};

    for (size_t i = 0; i < activity.size(); ++i)
        activity[i] = voices[i].isSounding() ? 1.0f : 0.0f;

    return activity;
}

void MagmaFiveAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void MagmaFiveAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* MagmaFiveAudioProcessor::createEditor()
{
    return new MagmaFiveAudioProcessorEditor (*this);
}

void MagmaFiveAudioProcessor::Voice::prepare (double newSampleRate, int samplesPerBlock)
{
    sampleRate = newSampleRate;
    ampEnv.setSampleRate (sampleRate);
    modEnv.setSampleRate (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32> (samplesPerBlock), 1 };
    filter.prepare (spec);
    filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    filter.reset();
}

void MagmaFiveAudioProcessor::Voice::start (int note, float vel, const RenderParams& params, double detuneInCents, float panPosition)
{
    active = true;
    midiNote = note;
    velocity = vel;
    baseFrequency = juce::MidiMessage::getMidiNoteInHertz (note);
    detuneCents = detuneInCents;
    pan = panPosition;

    filterOffset = (random.nextFloat() * 2.0f - 1.0f) * 0.22f;
    ampTilt = 0.92f + random.nextFloat() * 0.16f;
    loopPhase = random.nextDouble();

    driftCents = (random.nextFloat() * 2.0f - 1.0f) * params.drift * 18.0f;
    emberCents = 0.0f;
    emberTargetCents = 0.0f;
    ashAmp = 1.0f;
    ashTargetAmp = 1.0f;
    ashFilter = 0.0f;
    ashTargetFilter = 0.0f;
    chaosCountdown = 500 + random.nextInt (8000);

    const auto scatter = params.envScatter;
    auto jitter = [this, scatter] (float x)
    {
        return juce::jlimit (0.001f, 20.0f, x * (1.0f + (random.nextFloat() * 2.0f - 1.0f) * scatter * 0.85f));
    };

    juce::ADSR::Parameters amp;
    amp.attack = jitter (params.attack);
    amp.decay = jitter (params.decay);
    amp.sustain = params.sustain;
    amp.release = jitter (params.release);
    ampEnv.setParameters (amp);
    ampEnv.noteOn();

    juce::ADSR::Parameters mod;
    mod.attack = jitter (params.attack * 0.75f + 0.002f);
    mod.decay = jitter (params.decay * 1.15f + 0.01f);
    mod.sustain = 0.0f;
    mod.release = jitter (params.release * 0.5f + 0.01f);
    modEnv.setParameters (mod);
    modEnv.noteOn();
}

void MagmaFiveAudioProcessor::Voice::stop()
{
    ampEnv.noteOff();
    modEnv.noteOff();
    active = false;
}

void MagmaFiveAudioProcessor::Voice::setTargetNote (int note, double detuneInCents)
{
    midiNote = note;
    baseFrequency = juce::MidiMessage::getMidiNoteInHertz (note);
    detuneCents = detuneInCents;
}

float MagmaFiveAudioProcessor::Voice::renderSample (const RenderParams& params)
{
    if (! ampEnv.isActive())
    {
        active = false;
        return 0.0f;
    }

    const auto amp = ampEnv.getNextSample();
    const auto oneShotMod = modEnv.getNextSample();

    const auto noteRatioForTiming = (float) baseFrequency / 261.625565f;
    const auto lfoKeyFactor = std::pow (noteRatioForTiming, params.keyTrack * 0.35f);

    lfoPhase += (params.lfoRate * lfoKeyFactor) / sampleRate;
    if (lfoPhase >= 1.0)
        lfoPhase -= std::floor (lfoPhase);

    loopPhase += (params.lfoRate * lfoKeyFactor) / sampleRate;
    if (loopPhase >= 1.0)
        loopPhase -= std::floor (loopPhase);

    const auto loopTriangle = 1.0f - std::abs (2.0f * (float) loopPhase - 1.0f);
    const auto mod = std::max (oneShotMod, loopTriangle * params.loopEnv);

    wowPhase += (0.08 + params.wow * 0.35) / sampleRate;
    if (wowPhase >= 1.0)
        wowPhase -= 1.0;

    flutterPhase += (5.0 + params.flutter * 18.0) / sampleRate;
    if (flutterPhase >= 1.0)
        flutterPhase -= 1.0;

    if (--chaosCountdown <= 0)
    {
        emberTargetCents = (random.nextFloat() * 2.0f - 1.0f) * params.ember * 42.0f;
        ashTargetAmp = 1.0f - random.nextFloat() * params.ash * 0.55f;
        ashTargetFilter = (random.nextFloat() * 2.0f - 1.0f) * params.ash;
        chaosCountdown = 800 + random.nextInt (static_cast<int> (sampleRate * (0.15 + random.nextFloat() * 1.8)));
    }

    emberCents += (emberTargetCents - emberCents) * 0.0008f;
    ashAmp += (ashTargetAmp - ashAmp) * 0.0015f;
    ashFilter += (ashTargetFilter - ashFilter) * 0.001f;

    const auto lfo = std::sin (twoPi * (float) lfoPhase);
    const auto wow = std::sin (twoPi * (float) wowPhase) * params.wow * 22.0f;
    const auto flutter = std::sin (twoPi * (float) flutterPhase) * params.flutter * 8.0f;
    const auto lfoPitch = lfo * (params.lfoToPitch + params.modWheel * params.modToVibrato) * 120.0f;
    const auto pitchCents = (float) detuneCents + driftCents + emberCents + wow + flutter + lfoPitch + params.pitchBendCents;
    auto freq = baseFrequency * centsToRatio (pitchCents);
    freq = clamp (freq, 8.0, 20000.0);

    phase += freq / sampleRate;
    const auto subMultiplier = params.subOctave == 0 ? 0.5 : 0.25;
    subPhase += (freq * subMultiplier) / sampleRate;
    phase -= std::floor (phase);
    subPhase -= std::floor (subPhase);

    auto osc = morphOsc ((float) phase, params.waveMorph, params.phaseWarp);
    const auto sub = subOsc ((float) subPhase, params.subWave) * params.subLevel;
    auto s = (osc * (1.0f - params.subLevel * 0.25f) + sub) * velocity;

    s = foldSample (s, params.fold);

    const auto noteRatio = (float) baseFrequency / 261.625565f;
    const auto tracked = std::pow (noteRatio, params.keyTrack);
    auto cutoff = params.cutoff * tracked;
    cutoff *= 1.0f + mod * params.filterEnv * 3.0f;
    cutoff *= 1.0f + lfo * (params.lfoToFilter + params.modWheel * params.modToFilter) * 1.2f;
    cutoff *= 1.0f + params.aftertouch * params.pressureToFilter * 2.5f;
    cutoff *= 1.0f + ashFilter * 1.5f;
    cutoff *= std::pow (2.0f, filterOffset);
    cutoff = clamp (cutoff, 30.0f, (float) sampleRate * 0.45f);

    filter.setCutoffFrequency (cutoff);
    filter.setResonance (params.resonance);
    s = filter.processSample (0, s);

    const auto voiceDrive = 1.0f + params.drive * 3.0f;
    s = std::tanh (s * voiceDrive);

    return s * amp * ashAmp * ampTilt * 0.42f;
}

float MagmaFiveAudioProcessor::Voice::morphOsc (float phase01, float morph, float phaseWarp)
{
    float p = phase01 + (0.08f + phaseWarp * 0.26f) * phaseWarp * std::sin (twoPi * phase01);
    p -= std::floor (p);

    const float a = sine (p);
    const float b = triangle (p);
    const float c = saw (p);
    const float d = square (p);

    const float scaled = juce::jlimit (0.0f, 1.0f, morph) * 3.0f;
    const int idx = (int) std::floor (scaled);
    const float frac = scaled - (float) idx;

    if (idx <= 0) return juce::jmap (frac, a, b);
    if (idx == 1) return juce::jmap (frac, b, c);
    return juce::jmap (frac, c, d);
}

float MagmaFiveAudioProcessor::Voice::subOsc (float phase01, int wave)
{
    switch (wave)
    {
        case 0:  return sine (phase01);
        case 1:  return triangle (phase01);
        case 2:  return saw (phase01);
        default: return square (phase01);
    }
}

float MagmaFiveAudioProcessor::Voice::foldSample (float x, float amount)
{
    auto y = x * (1.0f + amount * 7.0f);

    for (int i = 0; i < 4; ++i)
    {
        if (y > 1.0f)
            y = 2.0f - y;
        else if (y < -1.0f)
            y = -2.0f - y;
        else
            break;
    }

    return juce::jlimit (-1.0f, 1.0f, y);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MagmaFiveAudioProcessor();
}
