#include "DistrhoPlugin.hpp"
#include "Engine.hpp"
START_NAMESPACE_DISTRHO

class AnalogysPlugin : public Plugin {
public:
    AnalogysPlugin() : Plugin(kParamCount, 0, 0) {
        const float* d = kPresets[0].v;
        for (int i = 0; i < 6; ++i) { val[i] = d[i]; engine.set(i, d[i]); }
        engine.reset(getSampleRate());
    }
protected:
    const char* getLabel() const override { return "Analogys"; }
    const char* getDescription() const override { return "Chaleur, punch, espace et volume. Algorithmes Airwindows (MIT)."; }
    const char* getMaker() const override { return "Echo Matras"; }
    const char* getLicense() const override { return "MIT"; }
    uint32_t getVersion() const override { return d_version(1, 0, 0); }

    void initParameter(uint32_t i, Parameter& p) override {
        static const char* names[] = { "Chaleur", "Punch", "Espace", "Volume", "Mix", "Sortie", "Bypass", "In L", "In R", "Out L", "Out R" };
        static const char* syms[] = { "chaleur", "punch", "espace", "volume", "mix", "sortie", "bypass", "in_l", "in_r", "out_l", "out_r" };
        if (i == kBypass) { p.initDesignation(kParameterDesignationBypass); return; }
        p.name = names[i]; p.symbol = syms[i];
        if (i >= kMeterInL) {
            p.hints = kParameterIsOutput;
            p.ranges.min = 0; p.ranges.max = 4; p.ranges.def = 0;
            return;
        }
        p.hints = kParameterIsAutomatable;
        p.ranges.def = kPresets[0].v[i];
        if (i == kSortie) { p.unit = "dB"; p.ranges.min = -24; p.ranges.max = 12; }
        else { p.unit = "%"; p.ranges.min = 0; p.ranges.max = 100; }
    }
    float getParameterValue(uint32_t i) const override { return i < kParamCount ? val[i] : 0; }
    void setParameterValue(uint32_t i, float v) override {
        if (i > kBypass) return;
        val[i] = v; engine.set((int)i, v);
    }
    void activate() override { engine.reset(getSampleRate()); }
    void sampleRateChanged(double r) override { engine.reset(r); }
    void run(const float** in, float** out, uint32_t n) override {
        engine.process(in[0], in[1], out[0], out[1], n);
        const float fall = std::exp(-(float)n / (0.25f * (float)getSampleRate()));
        for (int i = 0; i < 4; ++i) {
            val[kMeterInL + i] = std::min(4.f, std::max(engine.peak[i], val[kMeterInL + i] * fall));
            engine.peak[i] = 0;
        }
    }
private:
    Engine engine;
    float val[kParamCount] = {};
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalogysPlugin)
};
Plugin* createPlugin() { return new AnalogysPlugin(); }
END_NAMESPACE_DISTRHO
