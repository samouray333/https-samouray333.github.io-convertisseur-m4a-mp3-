#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DynamicNotchEngine.h"

/** Passe le signal avant/après du thread audio à l'affichage, sans verrou. */
struct SpectrumTap
{
    static constexpr int capacity = 32768;
    juce::AbstractFifo fifo { capacity };
    std::vector<float> before = std::vector<float> (capacity), after = std::vector<float> (capacity);
    std::atomic<bool> active { false };      // vrai seulement quand un affichage lit les données
};

class DynamicNotchProcessor : public juce::AudioProcessor, private juce::ValueTree::Listener
{
public:
    DynamicNotchProcessor();
    ~DynamicNotchProcessor() override;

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
    const DynamicNotchCore& getCore() const   { return engine.getNarrow(); }
    const DynamicNotchCore& getWide() const   { return engine.getWide(); }

    /** Bandes du mode Manuel. Conservées dans l'état du plugin, avec annulation. */
    struct ManualBand { float hz = 0.0f, maxDb = 0.0f; };      // hz = 0 : emplacement libre
    using ManualBands = std::array<ManualBand, DynamicNotchCore::maxManual>;
    ManualBands getManualBands() const;
    void setManualBands (const ManualBands&);
    /** Copie les bandes visibles (Auto, Peigne...) dans le mode Manuel. */
    void freezeBands();

    juce::UndoManager undo;            // avant apvts, qui s'en sert
    std::atomic<int> soloBand { -1 };  // écoute momentanée, jamais enregistrée

    juce::AudioProcessorValueTreeState apvts;
    SpectrumTap tap;

private:
    void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier&) override;
    void valueTreeRedirected (juce::ValueTree&) override { readBandsFromState(); }
    void readBandsFromState();
    void run (juce::AudioBuffer<float>&, bool bypassed);
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    DynamicNotchEngine engine;
    std::array<std::atomic<float>, DynamicNotchCore::maxManual> manualHz {}, manualMaxDb {};

    struct RawParams
    {
        std::atomic<float> *enable, *outputGain, *mode, *fmin, *fmax, *step, *qNarrow, *qWide,
                           *threshold, *maxReduction, *slope, *envelopeMs, *stereoLink, *delta, *autoDetect,
                           *manual, *patience, *smooth;
    } raw;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DynamicNotchProcessor)
};
