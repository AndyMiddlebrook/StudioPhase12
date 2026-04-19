#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <random>

class AllPassStage
{
public:
    void setCoefficient(float newA) noexcept{a=newA;}
    float process(float x) noexcept{float y=-a*x+z1;z1=x+a*y;return y;}
    void reset() noexcept{z1=0.0f;}
private:
    float a=0.0f,z1=0.0f;
};

class StudioPhase12AudioProcessor : public juce::AudioProcessor
{
public:
    StudioPhase12AudioProcessor();
    ~StudioPhase12AudioProcessor() override;
    void prepareToPlay(double,int) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;
    const juce::String getName() const override;
    bool acceptsMidi() const override; bool producesMidi() const override;
    bool isMidiEffect() const override; double getTailLengthSeconds() const override;
    int getNumPrograms() override; int getCurrentProgram() override;
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int,const juce::String&) override;
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<bool> bypassed{false};
    std::atomic<bool> stereoOrbit{false};
    float feedbackL=0.0f, feedbackR=0.0f;

    static constexpr int scopeSize=512;
    std::array<float,scopeSize> scopeData{};
    std::atomic<int> scopeWritePos{0};

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    float freqToCoeff(float) const noexcept;
    static constexpr int numStages=12;
    std::array<AllPassStage,numStages> stagesL,stagesR;
    float lfoPhaseL=0.0f;
    double currentSampleRate=44100.0;
    std::array<float,numStages> stageDrift;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioPhase12AudioProcessor)
};
