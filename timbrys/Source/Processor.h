#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Dsp.h"
#include "Presets.h"

inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
juce::StringArray choicesFor (P::Id);

struct Tap // file mono sans verrou vers l'analyseur
{
    juce::AbstractFifo fifo { 1 << 14 }; std::vector<float> d = std::vector<float> (1 << 14);
    void push (const float* l, const float* r, int n) { const auto s = fifo.write (n); int k = 0; s.forEach ([&] (int i) { d[(size_t) i] = 0.5f * (l[k] + r[k]); ++k; }); }
    template <class F> void pull (F&& f) { const auto s = fifo.read (fifo.getNumReady()); s.forEach ([&] (int i) { f (d[(size_t) i]); }); }
};

class TimbrysProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    TimbrysProcessor(); ~TimbrysProcessor() override;
    void prepareToPlay (double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Timbrys"; }
    bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Timbrys"; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return tree.getParameter ("bypass"); }

    void setParam (P::Id, float value);
    float getParam (P::Id i) const { return raw[(size_t) i]->load(); }

    // Presets
    static juce::File presetFolder();
    void loadFactory (int); bool loadFile (const juce::File&); bool saveFile (const juce::File&); void step (int);
    juce::String presetName { U ("Page blanche") }; juce::Array<juce::File> userPresets() const;
    // Comparaison A/B
    void switchAB(); void copyAB(); bool isB = false;
    // Réglage auto
    enum Learn { idle, listening, ready }; std::atomic<int> learn { idle }; std::atomic<float> learnProgress { 0 };
    juce::String learnMessage; void startLearn(); void cancelLearn() { learn = idle; }
    bool applyLearn (const float*, int n, double sr);

    juce::UndoManager undo; juce::AudioProcessorValueTreeState tree; tdsp::Engine engine; Tap tapIn, tapOut; std::atomic<double> bpmNow { 120 };
private:
    void timerCallback() override; void run (juce::AudioBuffer<float>&, bool);
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::array<std::atomic<float>*, P::count> raw {}; std::atomic<float>* rawByp = nullptr;
    std::vector<float> learnBuf; int learnPos = 0; std::vector<float> spare; juce::ValueTree other; juce::String otherName;
    std::atomic<int> wantedLatency { 0 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TimbrysProcessor)
};
