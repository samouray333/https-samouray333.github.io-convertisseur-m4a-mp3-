#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DynamicNotchCore.h"

/** Passe le signal avant/après du thread audio à l'affichage, sans verrou. */
struct SpectrumTap
{
    static constexpr int capacity = 32768;
    juce::AbstractFifo fifo { capacity };
    std::vector<float> before = std::vector<float> (capacity), after = std::vector<float> (capacity);
    std::atomic<bool> active { false };      // vrai seulement quand un affichage lit les données
};

class DynamicNotchProcessor : public juce::AudioProcessor
{
public:
    DynamicNotchProcessor();
    ~DynamicNotchProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DynamicNotch"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }   // résonance des filtres étroits

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    DynamicNotchCore::Params getCoreParams() const;
    const DynamicNotchCore& getCore() const { return core; }

    juce::AudioProcessorValueTreeState apvts;
    SpectrumTap tap;

private:
    void run (juce::AudioBuffer<float>&, bool bypassed);
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    DynamicNotchCore core;

    struct RawParams
    {
        std::atomic<float> *enable, *outputGain, *mode, *fmin, *fmax, *step, *qNarrow, *qWide,
                           *threshold, *maxReduction, *slope, *envelopeMs, *stereoLink, *delta, *autoDetect;
    } raw;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DynamicNotchProcessor)
};
