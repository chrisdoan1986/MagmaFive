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

    juce::Colour obsidian()       { return juce::Colour::fromRGB (13, 11, 13); }
    juce::Colour panelDark()      { return juce::Colour::fromRGB (25, 21, 23); }
    juce::Colour panelEdge()      { return juce::Colour::fromRGB (82, 58, 50); }
    juce::Colour ember()          { return juce::Colour::fromRGB (255, 108, 48); }
    juce::Colour hotGold()        { return juce::Colour::fromRGB (255, 187, 86); }
    juce::Colour ashText()        { return juce::Colour::fromRGB (219, 203, 188); }
    juce::Colour mutedAsh()       { return juce::Colour::fromRGB (129, 114, 105); }

    void drawMurmerNoise (juce::Graphics& g, juce::Rectangle<int> bounds)
    {
        juce::Random r (88421);
        g.setColour (juce::Colours::white.withAlpha (0.025f));
        for (int i = 0; i < 640; ++i)
        {
            const auto x = bounds.getX() + r.nextInt (juce::jmax (1, bounds.getWidth()));
            const auto y = bounds.getY() + r.nextInt (juce::jmax (1, bounds.getHeight()));
            g.fillRect (x, y, 1, 1);
        }
    }
}

MagmaFiveAudioProcessorEditor::MurmerLookAndFeel::MurmerLookAndFeel()
{
    setColour (juce::Slider::thumbColourId, ember());
    setColour (juce::Slider::rotarySliderFillColourId, ember());
    setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour::fromRGB (62, 48, 45));
    setColour (juce::Slider::textBoxTextColourId, ashText());
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour::fromRGB (18, 15, 17));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour::fromRGB (18, 15, 17));
    setColour (juce::ComboBox::outlineColourId, panelEdge());
    setColour (juce::ComboBox::textColourId, ashText());
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour::fromRGB (18, 15, 17));
    setColour (juce::PopupMenu::textColourId, ashText());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ember().withAlpha (0.55f));
}

void MagmaFiveAudioProcessorEditor::MurmerLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                                                         float sliderPos, float rotaryStartAngle,
                                                                         float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (7.0f);
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setGradientFill (juce::ColourGradient (juce::Colour::fromRGB (35, 30, 31), centre.x - radius, centre.y - radius,
                                             juce::Colour::fromRGB (8, 7, 9), centre.x + radius, centre.y + radius, false));
    g.fillEllipse (bounds);

    g.setColour (juce::Colours::black.withAlpha (0.60f));
    g.drawEllipse (bounds, 2.0f);

    juce::Path backgroundArc;
    backgroundArc.addCentredArc (centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0.0f,
                                 rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour::fromRGB (62, 48, 45));
    g.strokePath (backgroundArc, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valueArc;
    valueArc.addCentredArc (centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0.0f,
                            rotaryStartAngle, angle, true);
    g.setColour (ember().withAlpha (0.24f));
    g.strokePath (valueArc, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (ember());
    g.strokePath (valueArc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    const auto pointerLength = radius * 0.68f;
    const auto pointerThickness = 3.0f;
    pointer.addRoundedRectangle (-pointerThickness * 0.5f, -radius + 8.0f, pointerThickness, pointerLength, 1.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (hotGold());
    g.fillPath (pointer);

    g.setColour (juce::Colours::white.withAlpha (slider.isMouseOverOrDragging() ? 0.16f : 0.07f));
    g.fillEllipse (bounds.reduced (radius * 0.32f));
}

void MagmaFiveAudioProcessorEditor::MurmerLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                                                     int, int, int, int, juce::ComboBox& box)
{
    auto area = juce::Rectangle<int> (0, 0, width, height).toFloat().reduced (1.0f);
    g.setColour (juce::Colour::fromRGB (18, 15, 17));
    g.fillRoundedRectangle (area, 8.0f);
    g.setColour ((isButtonDown ? ember() : panelEdge()).withAlpha (0.85f));
    g.drawRoundedRectangle (area, 8.0f, 1.2f);

    juce::Path arrow;
    const auto cx = (float) width - 18.0f;
    const auto cy = (float) height * 0.5f;
    arrow.addTriangle (cx - 5.0f, cy - 2.0f, cx + 5.0f, cy - 2.0f, cx, cy + 4.0f);
    g.setColour (ember());
    g.fillPath (arrow);

    box.setColour (juce::ComboBox::textColourId, ashText());
}

juce::Font MagmaFiveAudioProcessorEditor::MurmerLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (13.0f, juce::Font::plain);
}

MagmaFiveAudioProcessorEditor::ParameterDial::ParameterDial (APVTS& tree, const juce::String& parameterID, const juce::String& displayName)
{
    name.setText (displayName, juce::dontSendNotification);
    name.setJustificationType (juce::Justification::centred);
    name.setColour (juce::Label::textColourId, ashText());
    name.setFont (juce::Font (12.0f, juce::Font::bold));
    addAndMakeVisible (name);

    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    slider.setDoubleClickReturnValue (true, 0.0);
    slider.setColour (juce::Slider::textBoxTextColourId, ashText());
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (slider);

    attachment = std::make_unique<APVTS::SliderAttachment> (tree, parameterID, slider);
}

void MagmaFiveAudioProcessorEditor::ParameterDial::resized()
{
    auto area = getLocalBounds();
    name.setBounds (area.removeFromTop (18));
    slider.setBounds (area.reduced (1, 0));
}

MagmaFiveAudioProcessorEditor::ParameterCombo::ParameterCombo (APVTS& tree, const juce::String& parameterID, const juce::String& displayName,
                                                               const juce::StringArray& choices)
{
    name.setText (displayName, juce::dontSendNotification);
    name.setJustificationType (juce::Justification::centredLeft);
    name.setColour (juce::Label::textColourId, ashText());
    name.setFont (juce::Font (12.0f, juce::Font::bold));
    addAndMakeVisible (name);

    combo.addItemList (choices, 1);
    combo.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (combo);

    attachment = std::make_unique<APVTS::ComboBoxAttachment> (tree, parameterID, combo);
}

void MagmaFiveAudioProcessorEditor::ParameterCombo::resized()
{
    auto area = getLocalBounds().reduced (2, 0);
    name.setBounds (area.removeFromTop (18));
    combo.setBounds (area.removeFromTop (30));
}

MagmaFiveAudioProcessorEditor::MagmaFiveAudioProcessorEditor (MagmaFiveAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&murmerLook);

    presetLabel.setText ("FACTORY PRESET", juce::dontSendNotification);
    presetLabel.setJustificationType (juce::Justification::centredLeft);
    presetLabel.setColour (juce::Label::textColourId, mutedAsh());
    presetLabel.setFont (juce::Font (11.0f, juce::Font::bold));
    addAndMakeVisible (presetLabel);

    presetBox.addItemList (audioProcessor.getFactoryPresetNames(), 1);
    presetBox.setSelectedItemIndex (audioProcessor.getCurrentProgram(), juce::dontSendNotification);
    presetBox.setJustificationType (juce::Justification::centredLeft);
    presetBox.onChange = [this]
    {
        const auto index = presetBox.getSelectedItemIndex();
        if (index >= 0)
            audioProcessor.setCurrentProgram (index);
    };
    addAndMakeVisible (presetBox);

    addCombo ("voiceMode", "VOICE MODE", voiceModeNames(), voiceControls);
    addDial ("waveMorph", "WAVE MORPH", voiceControls);
    addDial ("subLevel", "SUB LEVEL", voiceControls);
    addCombo ("subWave", "SUB WAVE", subWaveNames(), voiceControls);
    addCombo ("subOctave", "SUB OCT", subOctaveNames(), voiceControls);
    addDial ("unisonDetune", "UNISON", voiceControls);

    addDial ("cutoff", "CUTOFF", filterControls);
    addDial ("resonance", "RESONANCE", filterControls);
    addDial ("filterEnv", "ENV AMT", filterControls);
    addDial ("keyTrack", "KEY TRACK", filterControls);

    addDial ("attack", "ATTACK", envControls);
    addDial ("decay", "DECAY", envControls);
    addDial ("sustain", "SUSTAIN", envControls);
    addDial ("release", "RELEASE", envControls);
    addDial ("lfoRate", "LFO RATE", envControls);
    addCombo ("lfoSync", "LFO SYNC", lfoSyncNames(), envControls);
    addDial ("loopEnv", "LOOP ENV", envControls);
    addDial ("lfoToPitch", "LFO PITCH", envControls);
    addDial ("lfoToFilter", "LFO FILTER", envControls);

    addDial ("drift", "DRIFT", driftControls);
    addDial ("wow", "WOW", driftControls);
    addDial ("flutter", "FLUTTER", driftControls);
    addDial ("ember", "PITCH EMBERS", driftControls);
    addDial ("ash", "AMP / AIR", driftControls);
    addDial ("envScatter", "ENV SCATTER", driftControls);

    addDial ("phaseWarp", "PHASE", driveControls);
    addDial ("fold", "FOLDER", driveControls);
    addDial ("cmos", "CMOS", driveControls);
    addDial ("drive", "VOICE DRIVE", driveControls);
    addDial ("outputDrive", "OVERDRIVE", driveControls);
    addDial ("spread", "SPREAD", driveControls);
    addDial ("reverb", "PLATE", driveControls);
    addDial ("output", "OUTPUT", driveControls);

    addDial ("bendRange", "BEND RNG", midiControls);
    addDial ("modVibrato", "MOD VIB", midiControls);
    addDial ("modFilter", "MOD FILT", midiControls);
    addDial ("pressureFilter", "PRESSURE", midiControls);
    addDial ("pulse", "PULSE", midiControls);
    addDial ("tremble", "TREMBLE", midiControls);
    addDial ("ruin", "RUIN", midiControls);
    addDial ("skyline", "SKYLINE", midiControls);

    setResizable (true, true);
    setResizeLimits (940, 650, 1500, 1000);
    setSize (1080, 720);
    startTimerHz (24);
}

MagmaFiveAudioProcessorEditor::~MagmaFiveAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

MagmaFiveAudioProcessorEditor::ParameterDial& MagmaFiveAudioProcessorEditor::addDial (const juce::String& parameterID,
                                                                                      const juce::String& displayName,
                                                                                      std::vector<juce::Component*>& group)
{
    auto* control = new ParameterDial (audioProcessor.apvts, parameterID, displayName);
    dials.add (control);
    addAndMakeVisible (control);
    group.push_back (control);
    return *control;
}

MagmaFiveAudioProcessorEditor::ParameterCombo& MagmaFiveAudioProcessorEditor::addCombo (const juce::String& parameterID,
                                                                                        const juce::String& displayName,
                                                                                        const juce::StringArray& choices,
                                                                                        std::vector<juce::Component*>& group)
{
    auto* control = new ParameterCombo (audioProcessor.apvts, parameterID, displayName, choices);
    combos.add (control);
    addAndMakeVisible (control);
    group.push_back (control);
    return *control;
}

void MagmaFiveAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto full = getLocalBounds();
    g.setGradientFill (juce::ColourGradient (juce::Colour::fromRGB (9, 7, 10), 0.0f, 0.0f,
                                             juce::Colour::fromRGB (37, 19, 15), (float) full.getRight(), (float) full.getBottom(), false));
    g.fillAll();
    drawMurmerNoise (g, full);

    auto header = headerBounds.toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.fillRoundedRectangle (header, 18.0f);
    g.setColour (panelEdge().withAlpha (0.70f));
    g.drawRoundedRectangle (header, 18.0f, 1.2f);

    g.setFont (juce::Font (34.0f, juce::Font::bold));
    g.setColour (ashText());
    g.drawText ("MAGMA FIVE", headerBounds.reduced (22, 8).removeFromTop (38), juce::Justification::centredLeft, false);

    g.setFont (juce::Font (13.0f, juce::Font::bold));
    g.setColour (ember());
    auto sub = headerBounds.reduced (24, 8);
    sub.removeFromTop (38);
    g.drawText ("MURMER LABS  //  FIVE-VOICE LAVA ENGINE  //  PRESETS + MIDI PERFORMANCE", sub.removeFromTop (20), juce::Justification::centredLeft, false);

    g.setColour (mutedAsh());
    g.setFont (juce::Font (11.0f, juce::Font::plain));
    g.drawText ("Factory Murmer patches, rotating voices, macro drift, and expressive MIDI control.", sub.removeFromTop (18), juce::Justification::centredLeft, false);

    drawVoiceMeters (g);

    drawPanel (g, voicePanel);
    drawPanel (g, filterPanel);
    drawPanel (g, envPanel);
    drawPanel (g, driftPanel);
    drawPanel (g, drivePanel);
    drawPanel (g, midiPanel);
}

void MagmaFiveAudioProcessorEditor::drawPanel (juce::Graphics& g, const PanelBounds& panel)
{
    auto r = panel.bounds.toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.fillRoundedRectangle (r.translated (0.0f, 4.0f), 14.0f);
    g.setGradientFill (juce::ColourGradient (panelDark().brighter (0.05f), r.getX(), r.getY(),
                                             panelDark().darker (0.55f), r.getRight(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 14.0f);
    g.setColour (panelEdge().withAlpha (0.65f));
    g.drawRoundedRectangle (r, 14.0f, 1.0f);

    auto titleArea = panel.bounds.reduced (14, 6).removeFromTop (22);
    g.setColour (ember());
    g.setFont (juce::Font (13.0f, juce::Font::bold));
    g.drawText (panel.title, titleArea, juce::Justification::centredLeft, false);

    g.setColour (ember().withAlpha (0.42f));
    g.drawLine ((float) titleArea.getX(), (float) titleArea.getBottom() + 2.0f,
                (float) titleArea.getRight(), (float) titleArea.getBottom() + 2.0f, 1.0f);
}

void MagmaFiveAudioProcessorEditor::drawVoiceMeters (juce::Graphics& g)
{
    auto states = audioProcessor.getVoiceActivity();
    auto meterBounds = headerBounds;
    auto area = meterBounds.removeFromRight (260).reduced (18, 16);

    g.setFont (juce::Font (11.0f, juce::Font::bold));
    g.setColour (mutedAsh());
    g.drawText ("VOICE ROTATION", area.removeFromTop (18), juce::Justification::centred, false);

    const int gap = 10;
    const int diameter = juce::jmin (34, (area.getWidth() - gap * 4) / 5);
    const int total = diameter * 5 + gap * 4;
    int x = area.getCentreX() - total / 2;
    const int y = area.getY() + 6;

    for (int i = 0; i < 5; ++i)
    {
        auto dot = juce::Rectangle<int> (x, y, diameter, diameter).toFloat();
        const auto on = states[(size_t) i] > 0.5f;
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (dot.expanded (2.0f));
        g.setColour (on ? ember().withAlpha (0.42f) : juce::Colour::fromRGB (45, 38, 39));
        g.fillEllipse (dot);
        g.setColour (on ? hotGold() : panelEdge());
        g.drawEllipse (dot, on ? 2.2f : 1.0f);

        g.setFont (juce::Font (11.0f, juce::Font::bold));
        g.setColour (on ? juce::Colours::black.withAlpha (0.70f) : mutedAsh());
        g.drawText (juce::String (i + 1), dot.toNearestInt(), juce::Justification::centred, false);
        x += diameter + gap;
    }
}

void MagmaFiveAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (18);
    headerBounds = area.removeFromTop (78);

    auto presetArea = headerBounds;
    presetArea.removeFromLeft (430);
    presetArea.removeFromRight (280);
    presetArea = presetArea.reduced (8, 14);
    presetLabel.setBounds (presetArea.removeFromTop (16));
    presetBox.setBounds (presetArea.removeFromTop (32));

    area.removeFromTop (12);

    const int gap = 12;
    const int colWidth = (area.getWidth() - gap * 2) / 3;
    auto col1 = area.removeFromLeft (colWidth);
    area.removeFromLeft (gap);
    auto col2 = area.removeFromLeft (colWidth);
    area.removeFromLeft (gap);
    auto col3 = area;

    voicePanel.bounds = col1.removeFromTop (250);
    col1.removeFromTop (gap);
    envPanel.bounds = col1;

    filterPanel.bounds = col2.removeFromTop (206);
    col2.removeFromTop (gap);
    driftPanel.bounds = col2;

    drivePanel.bounds = col3.removeFromTop (330);
    col3.removeFromTop (gap);
    midiPanel.bounds = col3;

    placeGrid (voiceControls, voicePanel.bounds, 3);
    placeGrid (filterControls, filterPanel.bounds, 2);
    placeGrid (envControls, envPanel.bounds, 3);
    placeGrid (driftControls, driftPanel.bounds, 3);
    placeGrid (driveControls, drivePanel.bounds, 4);
    placeGrid (midiControls, midiPanel.bounds, 2);
}

void MagmaFiveAudioProcessorEditor::placeGrid (const std::vector<juce::Component*>& controls, juce::Rectangle<int> bounds, int columns)
{
    auto area = bounds.reduced (14);
    area.removeFromTop (32);

    if (controls.empty())
        return;

    const int rows = (int) std::ceil ((double) controls.size() / (double) columns);
    const int gap = 8;
    const int cellW = (area.getWidth() - gap * (columns - 1)) / columns;
    const int cellH = (area.getHeight() - gap * (rows - 1)) / rows;

    for (size_t i = 0; i < controls.size(); ++i)
    {
        const int col = (int) i % columns;
        const int row = (int) i / columns;
        auto cell = juce::Rectangle<int> (area.getX() + col * (cellW + gap),
                                          area.getY() + row * (cellH + gap),
                                          cellW, cellH);
        controls[i]->setBounds (cell);
    }
}

void MagmaFiveAudioProcessorEditor::timerCallback()
{
    repaint (headerBounds);
}
