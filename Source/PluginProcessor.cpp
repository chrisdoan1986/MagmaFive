#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::StringArray voiceModeNames()
    {
        return { "Round Robin Forward", "Round Robin Backward", "Round Robin Random", "Unison Staccato", "Unison Legato", "Mono Stack" };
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
    addFloat ("cutoff",        "Filter Cutoff",   40.0f, 18000.0f, 2400.0f, 900.0f, " Hz");
    addFloat ("resonance",     "Resonance",       0.05f,   0.95f, 0.35f);
    addFloat ("filterEnv",     "Filter Env",     -1.0f,    1.0f,  0.25f);
    addFloat ("keyTrack",      "Key Tracking",    0.0f,    1.0f,  0.20f);

    addFloat ("attack",        "Attack",          0.001f,  5.0f,  0.015f, 0.25f, " s");
    addFloat ("decay",         "Decay",           0.005f,  6.0f,  0.25f,  0.40f, " s");
    addFloat ("sustain",       "Sustain",         0.0f,    1.0f,  0.72f);
    addFloat ("release",       "Release",         0.005f, 10.0f,  0.50f,  0.70f, " s");

    addFloat ("lfoRate",       "LFO Rate",        0.02f,  20.0f,  0.50f,  1.0f, " Hz");
    addFloat ("lfoToPitch",    "LFO to Pitch",    0.0f,    1.0f,  0.02f);
    addFloat ("lfoToFilter",   "LFO to Filter",   0.0f,    1.0f,  0.15f);

    addFloat ("drift",         "Drift",           0.0f,    1.0f,  0.12f);
    addFloat ("wow",           "Wow",             0.0f,    1.0f,  0.12f);
    addFloat ("flutter",       "Flutter",         0.0f,    1.0f,  0.06f);
    addFloat ("ember",         "Pitch Embers",    0.0f,    1.0f,  0.08f);
    addFloat ("ash",           "Amp/Air Ash",     0.0f,    1.0f,  0.08f);
    addFloat ("envScatter",    "Env Scatter",     0.0f,    1.0f,  0.10f);

    addFloat ("phaseWarp",     "Phase Warp",      0.0f,    1.0f,  0.15f);
    addFloat ("fold",          "Wavefold",        0.0f,    1.0f,  0.20f);
    addFloat ("drive",         "Drive",           0.0f,    1.0f,  0.25f);
    addFloat ("spread",        "Stereo Spread",   0.0f,    1.0f,  0.65f);
    addFloat ("unisonDetune",  "Unison Detune",   0.0f,    1.0f,  0.12f);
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
    p.cutoff        = *apvts.getRawParameterValue ("cutoff");
    p.resonance     = *apvts.getRawParameterValue ("resonance");
    p.filterEnv     = *apvts.getRawParameterValue ("filterEnv");
    p.keyTrack      = *apvts.getRawParameterValue ("keyTrack");
    p.attack        = *apvts.getRawParameterValue ("attack");
    p.decay         = *apvts.getRawParameterValue ("decay");
    p.sustain       = *apvts.getRawParameterValue ("sustain");
    p.release       = *apvts.getRawParameterValue ("release");
    p.lfoRate       = *apvts.getRawParameterValue ("lfoRate");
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
    p.drive         = *apvts.getRawParameterValue ("drive");
    p.spread        = *apvts.getRawParameterValue ("spread");
    p.unisonDetune  = *apvts.getRawParameterValue ("unisonDetune");
    p.reverb        = *apvts.getRawParameterValue ("reverb");
    p.output        = *apvts.getRawParameterValue ("output");
    return p;
}

void MagmaFiveAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    buffer.clear();

    const auto params = readParams();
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

        const auto driveGain = 1.0f + params.drive * 12.0f;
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
        noteOn (message.getNoteNumber(), message.getFloatVelocity(), params);
    else if (message.isNoteOff())
        noteOff (message.getNoteNumber(), params);
    else if (message.isAllNotesOff() || message.isAllSoundOff())
    {
        heldNotes.fill (false);
        lastHeldNote = -1;
        for (auto& voice : voices)
            voice.stop();
    }
}

void MagmaFiveAudioProcessor::noteOn (int midiNote, float velocity, const RenderParams& params)
{
    const bool hadHeldNotes = std::any_of (heldNotes.begin(), heldNotes.end(), [] (bool held) { return held; });
    heldNotes[(size_t) midiNote] = true;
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
    const auto mod = modEnv.getNextSample();

    lfoPhase += params.lfoRate / sampleRate;
    if (lfoPhase >= 1.0)
        lfoPhase -= 1.0;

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
    const auto lfoPitch = lfo * params.lfoToPitch * 120.0f;
    const auto pitchCents = (float) detuneCents + driftCents + emberCents + wow + flutter + lfoPitch;
    auto freq = baseFrequency * centsToRatio (pitchCents);
    freq = clamp (freq, 8.0f, 20000.0f);

    phase += freq / sampleRate;
    subPhase += (freq * 0.5) / sampleRate;
    phase -= std::floor (phase);
    subPhase -= std::floor (subPhase);

    auto osc = morphOsc ((float) phase, params.waveMorph, params.phaseWarp);
    const auto sub = square ((float) subPhase) * params.subLevel;
    auto s = (osc * (1.0f - params.subLevel * 0.25f) + sub) * velocity;

    s = foldSample (s, params.fold);

    const auto noteRatio = (float) baseFrequency / 261.625565f;
    const auto tracked = std::pow (noteRatio, params.keyTrack);
    auto cutoff = params.cutoff * tracked;
    cutoff *= 1.0f + mod * params.filterEnv * 3.0f;
    cutoff *= 1.0f + lfo * params.lfoToFilter * 1.2f;
    cutoff *= 1.0f + ashFilter * 1.5f;
    cutoff = clamp (cutoff, 30.0f, (float) sampleRate * 0.45f);

    filter.setCutoffFrequency (cutoff);
    filter.setResonance (params.resonance);
    s = filter.processSample (0, s);

    const auto voiceDrive = 1.0f + params.drive * 3.0f;
    s = std::tanh (s * voiceDrive);

    return s * amp * ashAmp * 0.42f;
}

float MagmaFiveAudioProcessor::Voice::morphOsc (float phase01, float morph, float phaseWarp)
{
    float p = phase01 + phaseWarp * 0.18f * std::sin (twoPi * phase01);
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
