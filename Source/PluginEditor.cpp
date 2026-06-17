#include "PluginProcessor.h"
#include "PluginEditor.h"

MagmaFiveAudioProcessorEditor::MagmaFiveAudioProcessorEditor (MagmaFiveAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), genericEditor (p)
{
    addAndMakeVisible (genericEditor);
    setResizable (true, true);
    setResizeLimits (520, 420, 1200, 900);
    setSize (760, 620);
}

void MagmaFiveAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour::fromRGB (20, 16, 14));
}

void MagmaFiveAudioProcessorEditor::resized()
{
    genericEditor.setBounds (getLocalBounds().reduced (8));
}
