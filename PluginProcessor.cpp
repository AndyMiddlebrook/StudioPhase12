#include "PluginProcessor.h"
#include "PluginEditor.h"

StudioPhase12AudioProcessor::StudioPhase12AudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo())
        .withOutput ("Output", juce::AudioChannelSet::stereo())),
      apvts (*this, nullptr, "APVTS", createParameterLayout())
{
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(-0.05f, 0.05f);
    for (int i = 0; i < numStages; ++i)
        stageDrift[i] = 1.0f + dis(gen);
}

StudioPhase12AudioProcessor::~StudioPhase12AudioProcessor() {}

const juce::String StudioPhase12AudioProcessor::getName() const { return "Studio Phase 12"; }
bool StudioPhase12AudioProcessor::acceptsMidi() const { return false; }
bool StudioPhase12AudioProcessor::producesMidi() const { return false; }
bool StudioPhase12AudioProcessor::isMidiEffect() const { return false; }
double StudioPhase12AudioProcessor::getTailLengthSeconds() const { return 0.0; }
int StudioPhase12AudioProcessor::getNumPrograms() { return 1; }
int StudioPhase12AudioProcessor::getCurrentProgram() { return 0; }
void StudioPhase12AudioProcessor::setCurrentProgram (int) {}
const juce::String StudioPhase12AudioProcessor::getProgramName (int) { return "Default"; }
void StudioPhase12AudioProcessor::changeProgramName (int, const juce::String&) {}

juce::AudioProcessorValueTreeState::ParameterLayout StudioPhase12AudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> ("rate", "Rate", 0.05f, 12.0f, 0.5f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("depth", "Depth", 0.0f, 100.0f, 80.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("resonance", "Resonance", 0.0f, 95.0f, 30.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("mix", "Mix", 0.0f, 100.0f, 100.0f));
    return layout;
}

float StudioPhase12AudioProcessor::freqToCoeff(float freq) const noexcept
{
    float normalizedFreq = freq / (currentSampleRate * 0.5f);
    normalizedFreq = juce::jlimit (0.0001f, 0.9999f, normalizedFreq);
    return (1.0f - std::tan(juce::MathConstants<float>::pi * normalizedFreq)) /
           (1.0f + std::tan(juce::MathConstants<float>::pi * normalizedFreq));
}

bool StudioPhase12AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() &&
           layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
}

void StudioPhase12AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    for (auto& stage : stagesL) stage.reset();
    for (auto& stage : stagesR) stage.reset();
    feedbackL = feedbackR = 0.0f;
}

void StudioPhase12AudioProcessor::releaseResources() {}

void StudioPhase12AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    auto& apvtsRef = apvts;
    float rate = apvtsRef.getRawParameterValue("rate")->load();
    float depth = apvtsRef.getRawParameterValue("depth")->load() * 0.01f;
    float resonance = apvtsRef.getRawParameterValue("resonance")->load() * 0.01f;
    float mix = apvtsRef.getRawParameterValue("mix")->load() * 0.01f;
    bool isBypassed = bypassed.load();

    if (isBypassed) return;

    auto* L = buffer.getWritePointer(0);
    auto* R = buffer.getWritePointer(1);
    int numSamples = buffer.getNumSamples();
    int scopeWriteIdx = scopeWritePos.load(std::memory_order_acquire);

    const float lfoMin = 300.0f, lfoMax = 2500.0f;
    const float lfoRange = lfoMax - lfoMin;
    const float feedbackGain = 0.95f;
    const float lfoSpeed = (rate * 2.0f * juce::MathConstants<float>::pi) / (float)currentSampleRate;
    bool useOrbit = stereoOrbit.load();

    for (int i = 0; i < numSamples; ++i)
    {
        lfoPhaseL += lfoSpeed;
        if (lfoPhaseL > juce::MathConstants<float>::twoPi)
            lfoPhaseL -= juce::MathConstants<float>::twoPi;

        float lfoValL = std::sin(lfoPhaseL) * 0.5f + 0.5f;
        float lfoValR = useOrbit ? std::sin(lfoPhaseL + juce::MathConstants<float>::halfPi) * 0.5f + 0.5f : lfoValL;

        float freqL = lfoMin + lfoValL * depth * lfoRange;
        float freqR = lfoMin + lfoValR * depth * lfoRange;

        float coeffL = freqToCoeff(freqL);
        float coeffR = freqToCoeff(freqR);

        for (int j = 0; j < numStages; ++j)
        {
            stagesL[j].setCoefficient(coeffL * stageDrift[j]);
            stagesR[j].setCoefficient(coeffR * stageDrift[j]);
        }

        float inL = L[i];
        float inR = R[i];

        float wetL = inL + feedbackL * resonance * feedbackGain;
        float wetR = inR + feedbackR * resonance * feedbackGain;
        wetL = std::tanh(wetL * 0.5f);
        wetR = std::tanh(wetR * 0.5f);

        for (auto& stage : stagesL) wetL = stage.process(wetL);
        for (auto& stage : stagesR) wetR = stage.process(wetR);

        feedbackL = wetL;
        feedbackR = wetR;

        L[i] = inL * (1.0f - mix) + wetL * mix;
        R[i] = inR * (1.0f - mix) + wetR * mix;

        scopeData[scopeWriteIdx] = (L[i] + R[i]) * 0.5f;
        scopeWriteIdx = (scopeWriteIdx + 1) % scopeSize;
    }

    scopeWritePos.store(scopeWriteIdx, std::memory_order_release);
}

juce::AudioProcessorEditor* StudioPhase12AudioProcessor::createEditor()
{
    return new StudioPhase12AudioProcessorEditor (*this);
}

bool StudioPhase12AudioProcessor::hasEditor() const { return true; }

void StudioPhase12AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void StudioPhase12AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState.get() != nullptr)
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StudioPhase12AudioProcessor();
}
