#pragma once
#include "DynamicNotchCore.h"

/** Chaîne complète : pics étroits, puis résonances larges, puis écoute du retiré et gain de sortie. */
class DynamicNotchEngine
{
public:
    void prepare (double sampleRate, int numChannels);
    void setParams (const DynamicNotchCore::Params&);
    void process (const float* const* in, float* const* out, int numSamples);
    void restartKeepingPeaks();

    const DynamicNotchCore& getNarrow() const { return narrow; }
    const DynamicNotchCore& getWide() const   { return wide; }

private:
    static constexpr int chunk = 256;
    DynamicNotchCore narrow, wide;
    int channels = 2;
    double gain = 1.0, gainTarget = 1.0, gainCoef = 0.0;
    double delta = 0.0, deltaTarget = 0.0, step = 0.0;
    std::array<std::array<float, chunk>, DynamicNotchCore::maxChannels> dry {};
};
