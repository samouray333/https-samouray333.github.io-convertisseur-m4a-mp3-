#pragma once
#include "Analyzer.h"
#include "Engine.h"
#include "Presets.h"
#include <juce_audio_utils/juce_audio_utils.h>

// Tonalité trouvée par une instance « Écoute du beat », partagée avec les autres
struct SharedKey { std::atomic<int> value { -1 }; std::atomic<int> listeners { 0 }; static SharedKey& get() { static SharedKey k; return k; } };

class VocalysProcessor : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    VocalysProcessor();
    ~VocalysProcessor() override;
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Vocalys"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Vocalys"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    // --- Utilisé par l'interface (fil principal)
    void setValue (const juce::String& id, float value);
    float getValue (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    vq::Order getOrder() const;
    void setOrder (const vq::Order&);
    void loadFactory (int index);
    void resetSound();
    bool savePreset (const juce::File&);
    bool loadPreset (const juce::File&);
    static juce::File presetFolder();
    juce::String presetName { "Voix propre" };

    void startAnalysis() { analysisState = 1; }
    float analysisProgress() const { return juce::jlimit (0.0f, 1.0f, (float) voiced.load() / vq::Analyzer::kFrames); }
    void stopAnalysis() { if (analysisState == 2) analysisState = 3; }
    std::atomic<int> analysisState { 0 };   // 0 repos, 1 demandée, 2 en cours, 3 finir, 4 prête
    std::vector<vq::Suggestion> analysisReport() const { return analyzer.report(); }

    void relisten() { relistenFlag = true; }
    std::atomic<int> foundKey { -1 };       // tonalité + 12 si mineur, -1 = inconnue
    int effectiveKey() const;               // pareil, telle qu'utilisée par l'autotune
    bool keyFromBeat() const { return SharedKey::get().listeners > 0 && SharedKey::get().value >= 0 && ! isListener(); }
    bool isListener() const { return role->load() > 0.5f; }
    std::atomic<float> inPeak { 0 }, outPeak { 0 }, reduction { 0 }, noteIn { 0 }, noteOut { 0 }, keyProgress { 0 };

    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handleAsyncUpdate() override;
    void fill (vq::Settings&) const;
    void resetToDefaults();
    void setListening (bool);
    void render (juce::AudioBuffer<float>&, bool bypassed);

    vq::Engine engine; vq::Settings settings; vq::KeyDetector keys; vq::Analyzer analyzer;
    std::atomic<juce::uint64> packedOrder { 0 }; std::atomic<int> voiced { 0 }, latency { 0 }; std::atomic<bool> relistenFlag { false };
    std::atomic<float>* raw[vq::NumParams] {}; std::atomic<float>* onRaw[vq::NumModules] {};
    std::atomic<float> *role, *live, *inGain, *outGain, *keyAuto, *key, *scale, *bypass;
    std::atomic<bool> counted { false }; bool wasLive = false, wasListener = false; juce::AudioBuffer<float> scratch, dry; vq::Line dryLine[2]; float bypassMix = 0; double sr = 48000;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalysProcessor)
};
