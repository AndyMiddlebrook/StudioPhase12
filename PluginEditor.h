#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

// Phosphorescent green theme
static const juce::Colour kPBg      { 0xff0a140a };  // very dark green-black
static const juce::Colour kPGreen   { 0xff39ff14 };  // phosphorescent green
static const juce::Colour kPYellow  { 0xfff5c842 };  // yellow lightning
static const juce::Colour kPDim     { 0xff1a3a1a };  // dark green panel
static const juce::Colour kPBorder  { 0xff1a3a1a };
static const juce::Colour kPSteel   { 0xff7acc8a };  // muted green
static const juce::Colour kPGreenDim { 0xff0a280a };

//==============================================================================
class GreenKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> ((float)x, (float)y, (float)w, (float)h).reduced (4.0f);
        auto centre = bounds.getCentre();
        auto radius = bounds.getWidth() * 0.5f;

        g.setColour (kPDim);
        g.fillEllipse (bounds);
        g.setColour (kPGreen);
        g.drawEllipse (bounds, 2.0f);

        float angle  = startAngle + sliderPos * (endAngle - startAngle);
        float dotDist = radius * 0.65f;
        float dotX   = centre.x + std::sin (angle) * dotDist;
        float dotY   = centre.y - std::cos (angle) * dotDist;
        g.setColour (kPGreen);
        g.fillEllipse (dotX - 3.5f, dotY - 3.5f, 7.0f, 7.0f);
    }
};

//==============================================================================
class GreenButtonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour&, bool, bool) override
    {
        auto bounds  = button.getLocalBounds().toFloat().reduced (2.0f);
        bool toggled = button.getToggleState();
        g.setColour (toggled ? kPGreen : kPDim);
        g.fillRoundedRectangle (bounds, 8.0f);
        g.setColour (kPGreen);
        g.drawRoundedRectangle (bounds, 8.0f, 2.5f);
        if (toggled)
        {
            g.setColour (kPGreen.withAlpha (0.18f));
            g.fillRoundedRectangle (bounds.expanded (5.0f), 12.0f);
        }
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool) override
    {
        bool toggled = button.getToggleState();
        g.setColour (toggled ? kPBg : kPGreen);
        g.setFont (juce::Font (juce::FontOptions().withHeight (12.0f).withStyle ("Bold")));
        g.drawText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred);
    }
};

//==============================================================================
class S12ScopeComponent : public juce::Component, public juce::Timer
{
public:
    S12ScopeComponent() { startTimerHz (30); }
    ~S12ScopeComponent() override { stopTimer(); }

    void setProcessor (StudioPhase12AudioProcessor* p) { processor = p; }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds();
        g.setColour (juce::Colours::black);
        g.fillRect (b);
        g.setColour (kPGreen);
        g.drawRect (b.toFloat(), 1.5f);

        if (processor == nullptr) return;

        int w = b.getWidth(), h = b.getHeight();
        float midY = (float)h * 0.5f;

        constexpr int sz = StudioPhase12AudioProcessor::scopeSize;
        int readPos = processor->scopeWritePos.load (std::memory_order_acquire);
        float snap[sz];
        for (int i = 0; i < sz; ++i)
            snap[i] = processor->scopeData[(readPos + i) % sz];

        float peak = 0.0f;
        for (int i = 0; i < sz; ++i) peak = std::max (peak, std::fabs (snap[i]));
        float scale = (peak > 0.001f) ? ((float)h * 0.4f / peak) : ((float)h * 0.4f);

        juce::Path wave;
        for (int px = 0; px < w; ++px)
        {
            float y = midY - snap[(px * sz / w) % sz] * scale;
            y = juce::jlimit (0.0f, (float)h, y);
            if (px == 0) wave.startNewSubPath ((float)px, y);
            else         wave.lineTo          ((float)px, y);
        }
        g.setColour (kPGreen);
        g.strokePath (wave, juce::PathStrokeType (1.5f));
    }

    void timerCallback() override { repaint(); }

private:
    StudioPhase12AudioProcessor* processor = nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (S12ScopeComponent)
};

//==============================================================================
class StudioPhase12AudioProcessorEditor : public juce::AudioProcessorEditor,
                                           public juce::Timer
{
public:
    StudioPhase12AudioProcessorEditor (StudioPhase12AudioProcessor&);
    ~StudioPhase12AudioProcessorEditor() override;

    void paint   (juce::Graphics&) override;
    void resized () override;

private:
    StudioPhase12AudioProcessor& audioProcessor;

    // Header
    juce::Label emojiLabel, titleLabel, subtitleLabel;

    // Oscilloscope
    S12ScopeComponent scope;

    // Main knobs
    juce::Slider rateSlider, depthSlider, resonanceSlider, mixSlider;
    juce::Label  rateLabel, depthLabel, resonanceLabel, mixLabel;
    juce::Label  rateValue, depthValue, resonanceValue, mixValue;

    // Stereo orbit button
    juce::TextButton orbitButton { "STEREO ORBIT" };

    // Bypass
    juce::TextButton bypassButton { "BYPASS" };
    juce::Label      bypassLabel;

    // Preset selector
    juce::ComboBox presetBox;
    juce::Label    presetLabel;

    // Footer
    juce::Label footerLabel;

    // Look and feels
    GreenKnobLookAndFeel   greenKnobLAF;
    GreenButtonLookAndFeel greenButtonLAF;

    // Attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
        rateAtt, depthAtt, resonanceAtt, mixAtt;

    void drawLightningBranch (juce::Graphics& g, float x1, float y1,
                              float angleDeg, float length, float thickness, int depth);
    void drawLightning (juce::Graphics& g);
    void drawElectronicsBackground (juce::Graphics& g);
    void timerCallback() override
    {
        circuitPulsePhase = std::fmod (circuitPulsePhase + 0.004f, 1.0f);
        repaint();
    }
    float circuitPulsePhase = 0.0f;
    juce::Random rng { 44444LL };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StudioPhase12AudioProcessorEditor)
};
