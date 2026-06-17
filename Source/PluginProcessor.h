#pragma once

#include <JuceHeader.h>
#include <array>
#include <cmath>
#include <vector>

class MagmaFiveAudioProcessor : public juce::AudioProcessor
{
public:
    MagmaFiveAudioProcessor();
    ~MagmaFiveAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    juce::StringArray getFactoryPresetNames() const;
    void applyFactoryPreset (int index);

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    std::array<float, 5> getVoiceActivity() const;

private:
    static constexpr int numVoices = 5;
    static constexpr float pi = juce::MathConstants<float>::pi;
    static constexpr float twoPi = juce::MathConstants<float>::twoPi;

    enum class VoiceMode : int
    {
        roundRobinForward = 0,
        roundRobinBackward,
        roundRobinRandom,
        unisonStaccato,
        unisonLegato,
        mono
    };

    struct RenderParams
    {
        VoiceMode voiceMode = VoiceMode::roundRobinForward;
        int oscModel = 0;
        float waveMorph = 0.35f;
        float voiceCharacter = 0.35f;
        float subLevel = 0.25f;
        int subWave = 3;
        int subOctave = 0;
        float cutoff = 2400.0f;
        float resonance = 0.35f;
        float filterEnv = 0.25f;
        float keyTrack = 0.20f;
        float attack = 0.015f;
        float decay = 0.25f;
        float sustain = 0.72f;
        float release = 0.50f;
        float lfoRate = 0.50f;
        int lfoSync = 0;
        float loopEnv = 0.0f;
        float lfoToPitch = 0.02f;
        float lfoToFilter = 0.15f;
        float lfoWild = 0.25f;
        float stereoMotion = 0.15f;
        float drift = 0.12f;
        float wow = 0.12f;
        float flutter = 0.06f;
        float ember = 0.08f;
        float ash = 0.08f;
        float envScatter = 0.10f;
        float phaseWarp = 0.15f;
        float fold = 0.20f;
        float cmos = 0.0f;
        float drive = 0.25f;
        float outputDrive = 0.10f;
        float spread = 0.65f;
        float unisonDetune = 0.12f;
        float unisonGrace = 0.15f;
        float reverb = 0.18f;
        float pulseMacro = 0.0f;
        float trembleMacro = 0.0f;
        float ruinMacro = 0.0f;
        float skylineMacro = 0.0f;
        float pitchBendRange = 2.0f;
        float modToVibrato = 0.25f;
        float modToFilter = 0.20f;
        float pressureToFilter = 0.20f;
        float pitchBendCents = 0.0f;
        float modWheel = 0.0f;
        float aftertouch = 0.0f;
        float ccBrightness = 0.5f;
        float ccTremble = 0.0f;
        float expression = 1.0f;
        float output = 0.75f;
    };

    struct Voice
    {
        bool active = false;
        int midiNote = -1;
        float velocity = 0.0f;
        double sampleRate = 44100.0;
        double baseFrequency = 440.0;
        double detuneCents = 0.0;
        double phase = 0.0;
        double subPhase = 0.0;
        double lfoPhase = 0.0;
        double loopPhase = 0.0;
        double wowPhase = 0.0;
        double flutterPhase = 0.0;
        float pan = 0.0f;
        float currentPanMod = 0.0f;
        float filterOffset = 0.0f;
        float ampTilt = 1.0f;
        float oscOffset = 0.0f;
        float subTilt = 1.0f;
        float lfoLow = -1.0f;
        float lfoHigh = 1.0f;
        int stopDelaySamples = 0;
        float driftCents = 0.0f;
        float emberCents = 0.0f;
        float emberTargetCents = 0.0f;
        float ashAmp = 1.0f;
        float ashTargetAmp = 1.0f;
        float ashFilter = 0.0f;
        float ashTargetFilter = 0.0f;
        int chaosCountdown = 0;
        juce::ADSR ampEnv;
        juce::ADSR modEnv;
        juce::dsp::StateVariableTPTFilter<float> filter;
        juce::Random random;

        void prepare (double newSampleRate, int samplesPerBlock);
        void start (int note, float vel, const RenderParams& params, double detuneInCents, float panPosition);
        void stop();
        void stopAfterDelay (int delaySamples);
        void setTargetNote (int note, double detuneInCents);
        bool isSounding() const { return active || ampEnv.isActive(); }
        float renderSample (const RenderParams& params);

        static float mainOsc (float phase01, float morph, float phaseWarp, int model);
        static float morphOsc (float phase01, float morph, float phaseWarp);
        static float subOsc (float phase01, int wave);
        static float sine (float p) { return std::sin (twoPi * p); }
        static float triangle (float p) { return 4.0f * std::abs (p - 0.5f) - 1.0f; }
        static float saw (float p) { return 2.0f * p - 1.0f; }
        static float square (float p) { return p < 0.5f ? 1.0f : -1.0f; }
        static float foldSample (float x, float amount);
    };

    std::array<Voice, numVoices> voices;
    std::array<bool, 128> heldNotes{};
    std::array<bool, 128> sustainedNotes{};
    int lastHeldNote = -1;
    int rrIndex = 0;
    bool sustainPedalDown = false;
    int currentProgram = 0;
    float pitchBendNormalized = 0.0f;
    float modWheelValue = 0.0f;
    float aftertouchValue = 0.0f;
    float ccBrightnessValue = 0.5f;
    float ccTrembleValue = 0.0f;
    float expressionValue = 1.0f;
    juce::Random random;
    juce::Reverb reverb;

    RenderParams readParams() const;
    void updateLiveMidiParams (RenderParams& params) const;
    void setParameterPlain (const juce::String& parameterID, float plainValue);
    void handleMidiMessage (const juce::MidiMessage& message, const RenderParams& params);
    void releaseSustainedNotes (const RenderParams& params);
    void noteOn (int midiNote, float velocity, const RenderParams& params);
    void noteOff (int midiNote, const RenderParams& params);
    int chooseRoundRobinVoice (VoiceMode mode);
    int findLastHeldNote() const;
    void setUnisonToNote (int midiNote, float velocity, const RenderParams& params, bool retrigger);
    void updateReverb (float wet);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MagmaFiveAudioProcessor)
};
