#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
void StudioPhase12AudioProcessorEditor::drawLightningBranch (
    juce::Graphics& g, float x1, float y1,
    float angleDeg, float length, float thickness, int depth)
{
    if (depth <= 0 || length < 4.0f) return;

    float angleRad = angleDeg * (juce::MathConstants<float>::pi / 180.0f);
    float x2 = x1 + std::sin (angleRad) * length;
    float y2 = y1 + std::cos (angleRad) * length;

    juce::Path seg;
    seg.startNewSubPath (x1, y1);
    seg.lineTo (x2, y2);
    g.setColour (kPGreen);
    g.strokePath (seg, juce::PathStrokeType (std::max (thickness, 0.3f)));

    float spread      = 15.0f + rng.nextFloat() * 20.0f;
    float childLen    = length * (0.55f + rng.nextFloat() * 0.15f);
    float childThick  = thickness - 0.4f;

    drawLightningBranch (g, x2, y2, angleDeg + spread, childLen, childThick, depth - 1);
    drawLightningBranch (g, x2, y2, angleDeg - spread, childLen, childThick, depth - 1);
}

void StudioPhase12AudioProcessorEditor::drawLightning (juce::Graphics& g)
{
    rng.setSeed (44444LL);
    float w = (float) getWidth();

    g.beginTransparencyLayer (0.75f);  // very pronounced phosphorescent green lightning

    int numBolts = 12 + rng.nextInt (6);
    for (int i = 0; i < numBolts; ++i)
    {
        float startX    = 20.0f + rng.nextFloat() * (w - 40.0f);
        float startY    = -10.0f + rng.nextFloat() * 15.0f;
        float initAngle = -15.0f + rng.nextFloat() * 30.0f;
        float length    = 70.0f  + rng.nextFloat() * 70.0f;
        drawLightningBranch (g, startX, startY, initAngle, length, 2.5f, 8);
    }

    g.endTransparencyLayer();
}

//==============================================================================
StudioPhase12AudioProcessorEditor::StudioPhase12AudioProcessorEditor (StudioPhase12AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    scope.setProcessor (&audioProcessor);
    addAndMakeVisible (scope);

    // Emoji 🛸 fully gone
    emojiLabel.setText (juce::CharPointer_UTF8 ("\xf0\x9f\x9b\xb8"),
                        juce::dontSendNotification);
    emojiLabel.setFont (juce::Font (juce::FontOptions().withHeight (28.0f)));
    emojiLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (emojiLabel);

    titleLabel.setText ("STUDIO PHASE 12", juce::dontSendNotification);
    titleLabel.setFont (juce::Font (juce::FontOptions().withHeight (22.0f).withStyle ("Bold")));
    titleLabel.setColour (juce::Label::textColourId, kPGreen);
    titleLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (titleLabel);

    subtitleLabel.setText (juce::CharPointer_UTF8 ("12-Stage Phaser \xc2\xb7 The Physics of Sound"),
                           juce::dontSendNotification);
    subtitleLabel.setFont (juce::Font (juce::FontOptions().withHeight (12.0f)));
    subtitleLabel.setColour (juce::Label::textColourId, kPSteel);
    subtitleLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (subtitleLabel);

    // Knob setup helper
    auto setupKnob = [&] (juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setLookAndFeel (&greenKnobLAF);
        addAndMakeVisible (s);
    };
    setupKnob (rateSlider);
    setupKnob (depthSlider);
    setupKnob (resonanceSlider);
    setupKnob (mixSlider);

    auto setupLabel = [&] (juce::Label& l, const juce::String& t)
    {
        l.setText (t, juce::dontSendNotification);
        l.setFont (juce::Font (juce::FontOptions().withHeight (11.0f)));
        l.setColour (juce::Label::textColourId, kPSteel);
        l.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
    };
    setupLabel (rateLabel,      "RATE");
    setupLabel (depthLabel,     "DEPTH");
    setupLabel (resonanceLabel, "RESONANCE");
    setupLabel (mixLabel,       "MIX");

    auto setupValue = [&] (juce::Label& l)
    {
        l.setText ("0", juce::dontSendNotification);
        l.setFont (juce::Font (juce::FontOptions().withHeight (11.0f)));
        l.setColour (juce::Label::textColourId, kPGreen);
        l.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
    };
    setupValue (rateValue);
    setupValue (depthValue);
    setupValue (resonanceValue);
    setupValue (mixValue);

    rateSlider     .onValueChange = [this] { rateValue     .setText (juce::String (rateSlider.getValue(), 2),          juce::dontSendNotification); };
    depthSlider    .onValueChange = [this] { depthValue    .setText (juce::String ((int) depthSlider.getValue()),      juce::dontSendNotification); };
    resonanceSlider.onValueChange = [this] { resonanceValue.setText (juce::String ((int) resonanceSlider.getValue()), juce::dontSendNotification); };
    mixSlider      .onValueChange = [this] { mixValue      .setText (juce::String ((int) mixSlider.getValue()),       juce::dontSendNotification); };

    // Stereo orbit button
    orbitButton.setClickingTogglesState (true);
    orbitButton.setLookAndFeel (&greenButtonLAF);
    orbitButton.onClick = [this]
    {
        audioProcessor.stereoOrbit.store (orbitButton.getToggleState());
    };
    addAndMakeVisible (orbitButton);

    // Bypass
    bypassButton.setClickingTogglesState (true);
    bypassButton.setLookAndFeel (&greenButtonLAF);
    bypassButton.onClick = [this]
    {
        audioProcessor.bypassed.store (bypassButton.getToggleState());
        bypassLabel.setText (bypassButton.getToggleState() ? "ON" : "OFF",
                             juce::dontSendNotification);
        repaint();
    };
    addAndMakeVisible (bypassButton);

    bypassLabel.setText ("OFF", juce::dontSendNotification);
    bypassLabel.setFont (juce::Font (juce::FontOptions().withHeight (11.0f)));
    bypassLabel.setColour (juce::Label::textColourId, kPSteel);
    bypassLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (bypassLabel);

    // Footer
    footerLabel.setText ("The Physics of Sound", juce::dontSendNotification);
    footerLabel.setFont (juce::Font (juce::FontOptions().withHeight (10.0f)));
    footerLabel.setColour (juce::Label::textColourId, juce::Colour (0xff336633));
    footerLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (footerLabel);

    // Preset selector
    presetLabel.setText ("PRESET", juce::dontSendNotification);
    presetLabel.setFont (juce::Font (juce::FontOptions().withHeight (10.0f)));
    presetLabel.setColour (juce::Label::textColourId, kPSteel);
    presetLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (presetLabel);

    presetBox.addItem ("-- Select Preset --",   1);
    presetBox.addItem ("Slow Vintage Sweep",     2);
    presetBox.addItem ("Wide Pad Motion",        3);
    presetBox.addItem ("Synth Laser",            4);
    presetBox.addItem ("Ambient Cloud",          5);
    presetBox.addItem ("Resonant Space",         6);
    presetBox.addItem ("Rhythmic Phase",         7);
    presetBox.addItem ("Stereo Orbit Wash",      8);
    presetBox.addItem ("Deep Studio Sweep",      9);
    presetBox.addItem ("Phase Chorus Hybrid",   10);
    presetBox.addItem ("Psychedelic Swirl",     11);
    presetBox.addItem ("Self Oscillation",      12);
    presetBox.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff050e05));
    presetBox.setColour (juce::ComboBox::textColourId,       kPGreen);
    presetBox.setColour (juce::ComboBox::outlineColourId,    kPBorder);
    presetBox.setColour (juce::ComboBox::arrowColourId,      kPGreen);
    presetBox.setSelectedId (1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        struct P { float rate, depth, resonance, mix; bool orbit; };
        const P presets[] = {
            { 0,    0,   0,  0,  false },  // placeholder
            { 0.3f, 80, 20, 60, false },  // Slow Vintage Sweep
            { 0.6f, 75, 55, 65, true  },  // Wide Pad Motion
            { 4.0f, 85, 60, 50, false },  // Synth Laser
            { 0.4f, 90, 70, 70, true  },  // Ambient Cloud
            { 0.7f, 85, 90, 60, false },  // Resonant Space
            { 3.0f, 65, 50, 55, false },  // Rhythmic Phase
            { 0.8f, 85, 65, 65, true  },  // Stereo Orbit Wash
            { 0.5f, 90, 75, 70, false },  // Deep Studio Sweep
            { 1.2f, 80, 70, 60, true  },  // Phase Chorus Hybrid
            { 2.5f, 95, 85, 65, true  },  // Psychedelic Swirl
            { 1.0f, 95, 93, 55, false },  // Self Oscillation
        };
        int id = presetBox.getSelectedId();
        if (id < 2 || id > 12) return;
        const auto& p = presets[id - 1];
        rateSlider     .setValue (p.rate,      juce::sendNotification);
        depthSlider    .setValue (p.depth,     juce::sendNotification);
        resonanceSlider.setValue (p.resonance, juce::sendNotification);
        mixSlider      .setValue (p.mix,       juce::sendNotification);
        orbitButton.setToggleState (p.orbit, juce::sendNotification);
        audioProcessor.stereoOrbit.store (p.orbit);
        presetBox.setSelectedId (1, juce::dontSendNotification);
    };
    addAndMakeVisible (presetBox);

    // APVTS attachments
    rateAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "rate",      rateSlider);
    depthAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "depth",     depthSlider);
    resonanceAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "resonance", resonanceSlider);
    mixAtt       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "mix",       mixSlider);

    // Initial readouts
    rateValue     .setText (juce::String (rateSlider.getValue(), 2),          juce::dontSendNotification);
    depthValue    .setText (juce::String ((int) depthSlider.getValue()),       juce::dontSendNotification);
    resonanceValue.setText (juce::String ((int) resonanceSlider.getValue()),   juce::dontSendNotification);
    mixValue      .setText (juce::String ((int) mixSlider.getValue()),         juce::dontSendNotification);

    setSize (500, 500);
}

StudioPhase12AudioProcessorEditor::~StudioPhase12AudioProcessorEditor()
{
    rateSlider     .setLookAndFeel (nullptr);
    depthSlider    .setLookAndFeel (nullptr);
    resonanceSlider.setLookAndFeel (nullptr);
    mixSlider      .setLookAndFeel (nullptr);
    orbitButton    .setLookAndFeel (nullptr);
    bypassButton   .setLookAndFeel (nullptr);
}

//==============================================================================
void StudioPhase12AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kPBg);

    drawLightning (g);

    // Emoji circle
    juce::Rectangle<float> emojiCircle (10.0f, 12.0f, 48.0f, 48.0f);
    g.setColour (kPDim);
    g.fillEllipse (emojiCircle);
    g.setColour (kPGreen);
    g.drawEllipse (emojiCircle, 2.0f);

    // LED
    bool active = !bypassButton.getToggleState();
    juce::Rectangle<float> led (476.0f, 28.0f, 14.0f, 14.0f);
    g.setColour (active ? kPGreen : kPBorder);
    g.fillEllipse (led);
    if (active)
    {
        g.setColour (kPGreen.withAlpha (0.3f));
        g.fillEllipse (led.expanded (4.0f));
    }
    g.setColour (kPGreen);
    g.drawEllipse (led, 1.0f);
}

void StudioPhase12AudioProcessorEditor::resized()
{
    // Header
    emojiLabel   .setBounds (10, 12, 48, 48);
    titleLabel   .setBounds (68,  8, 400, 34);
    subtitleLabel.setBounds (68, 44, 400, 20);

    // Oscilloscope
    scope.setBounds (10, 74, 480, 80);

    // Knobs row — 4 across at centres 62, 187, 312, 437
    const int knobW = 80, knobY = 164;
    const int labelY = knobY + knobW + 4, valueY = labelY + 18;
    int cols[] = { 62, 187, 312, 437 };

    rateSlider     .setBounds (cols[0] - knobW/2, knobY, knobW, knobW);
    depthSlider    .setBounds (cols[1] - knobW/2, knobY, knobW, knobW);
    resonanceSlider.setBounds (cols[2] - knobW/2, knobY, knobW, knobW);
    mixSlider      .setBounds (cols[3] - knobW/2, knobY, knobW, knobW);

    rateLabel     .setBounds (cols[0] - knobW/2, labelY, knobW, 18);
    depthLabel    .setBounds (cols[1] - knobW/2, labelY, knobW, 18);
    resonanceLabel.setBounds (cols[2] - knobW/2, labelY, knobW, 18);
    mixLabel      .setBounds (cols[3] - knobW/2, labelY, knobW, 18);

    rateValue     .setBounds (cols[0] - knobW/2, valueY, knobW, 16);
    depthValue    .setBounds (cols[1] - knobW/2, valueY, knobW, 16);
    resonanceValue.setBounds (cols[2] - knobW/2, valueY, knobW, 16);
    mixValue      .setBounds (cols[3] - knobW/2, valueY, knobW, 16);

    // Stereo orbit button
    const int orbitY = valueY + 16 + 14;
    orbitButton.setBounds (150, orbitY, 200, 40);

    // Bypass
    const int bypassY = orbitY + 40 + 14;
    bypassButton.setBounds (420, bypassY, 60, 40);
    bypassLabel .setBounds (420, bypassY + 42, 60, 16);

    // Preset selector
    presetLabel.setBounds (10, getHeight() - 52, 60, 14);
    presetBox  .setBounds (10, getHeight() - 36, 300, 28);

    // Footer
    footerLabel.setBounds (0, getHeight() - 16, 500, 16);
}
