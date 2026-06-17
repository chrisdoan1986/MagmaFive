#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class MagmaFiveAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit MagmaFiveAudioProcessorEditor (MagmaFiveAudioProcessor&);
    ~MagmaFiveAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    MagmaFiveAudioProcessor& audioProcessor;
    juce::GenericAudioProcessorEditor genericEditor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MagmaFiveAudioProcessorEditor)
};
