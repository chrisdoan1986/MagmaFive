#pragma once

#include <JuceHeader.h>
#include <memory>
#include <vector>
#include "PluginProcessor.h"

class MagmaFiveAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit MagmaFiveAudioProcessorEditor (MagmaFiveAudioProcessor&);
    ~MagmaFiveAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    class MurmerLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        MurmerLookAndFeel();

        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                               float sliderPosProportional, float rotaryStartAngle,
                               float rotaryEndAngle, juce::Slider&) override;

        void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                           int buttonX, int buttonY, int buttonW, int buttonH,
                           juce::ComboBox&) override;

        juce::Font getComboBoxFont (juce::ComboBox&) override;
    };

    class ParameterDial : public juce::Component
    {
    public:
        ParameterDial (APVTS&, const juce::String& parameterID, const juce::String& displayName);
        void resized() override;

    private:
        juce::Label name;
        juce::Slider slider;
        std::unique_ptr<APVTS::SliderAttachment> attachment;
    };

    class ParameterCombo : public juce::Component
    {
    public:
        ParameterCombo (APVTS&, const juce::String& parameterID, const juce::String& displayName,
                        const juce::StringArray& choices);
        void resized() override;

    private:
        juce::Label name;
        juce::ComboBox combo;
        std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
    };

    struct PanelBounds
    {
        juce::String title;
        juce::Rectangle<int> bounds;
    };

    MagmaFiveAudioProcessor& audioProcessor;
    MurmerLookAndFeel murmerLook;

    juce::OwnedArray<ParameterDial> dials;
    juce::OwnedArray<ParameterCombo> combos;

    juce::Label presetLabel;
    juce::ComboBox presetBox;

    std::vector<juce::Component*> voiceControls;
    std::vector<juce::Component*> filterControls;
    std::vector<juce::Component*> envControls;
    std::vector<juce::Component*> driftControls;
    std::vector<juce::Component*> driveControls;
    std::vector<juce::Component*> midiControls;

    juce::Rectangle<int> headerBounds;
    PanelBounds voicePanel { "VOICE CORE", {} };
    PanelBounds filterPanel { "FILTER", {} };
    PanelBounds envPanel { "ENVELOPE / MOTION", {} };
    PanelBounds driftPanel { "LIVING DRIFT", {} };
    PanelBounds drivePanel { "DRIVE / SPACE", {} };
    PanelBounds midiPanel { "MIDI CONTROL", {} };

    ParameterDial& addDial (const juce::String& parameterID, const juce::String& displayName,
                            std::vector<juce::Component*>& group);
    ParameterCombo& addCombo (const juce::String& parameterID, const juce::String& displayName,
                              const juce::StringArray& choices,
                              std::vector<juce::Component*>& group);

    void drawPanel (juce::Graphics&, const PanelBounds&);
    void drawVoiceMeters (juce::Graphics&);
    void placeGrid (const std::vector<juce::Component*>& controls, juce::Rectangle<int> area, int columns);
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MagmaFiveAudioProcessorEditor)
};
