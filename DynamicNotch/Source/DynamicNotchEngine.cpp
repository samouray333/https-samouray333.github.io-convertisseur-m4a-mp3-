#include "DynamicNotchEngine.h"
#include <algorithm>
#include <cmath>

#if defined (__GNUC__)
 #pragma GCC diagnostic ignored "-Wfloat-equal"   // égalités exactes voulues
#endif

void DynamicNotchEngine::prepare (double sampleRate, int numChannels)
{
    channels = std::clamp (numChannels, 0, DynamicNotchCore::maxChannels);
    gainCoef = 1.0 - std::exp (-1.0 / (0.01 * sampleRate));
    step = 1.0 / (0.02 * sampleRate);
    gain = gainTarget;
    delta = deltaTarget;
    narrow.prepare (sampleRate, chunk, channels);
    wide.prepare (sampleRate, chunk, channels);
}

void DynamicNotchEngine::setParams (const DynamicNotchCore::Params& p)
{
    const bool solo = p.soloBand >= 0;
    const float gainDb = std::isfinite (p.outputGainDb) ? std::clamp (p.outputGainDb, -100.0f, 24.0f) : 0.0f;
    gainTarget  = p.enabled ? std::pow (10.0, gainDb / 20.0) : 1.0;
    deltaTarget = p.enabled && p.delta && ! solo ? 1.0 : 0.0;

    auto n = p;
    n.outputGainDb = 0.0f;
    n.delta = false;
    narrow.setParams (n);

    DynamicNotchCore::Params w;
    w.enabled        = p.enabled && ! solo && p.smoothDb > 0.0f;
    w.mode           = DynamicNotchCore::modeWide;
    w.qNarrow        = 6.0f;
    w.qWide          = 0.5f;
    w.thresholdDb    = 3.0f;     // un bruit rose reste intact (0,03 dB)
    w.slope          = 3.0f;
    w.maxReductionDb = p.smoothDb;
    w.envelopeMs     = 80.0f;
    w.stereoLink     = p.stereoLink;
    wide.setParams (w);
}

void DynamicNotchEngine::restartKeepingPeaks()
{
    narrow.restartKeepingPeaks();
    wide.restartKeepingPeaks();
}

void DynamicNotchEngine::process (const float* const* in, float* const* out, int numSamples)
{
    for (int pos = 0; pos < numSamples; pos += chunk)
    {
        const int n = std::min (chunk, numSamples - pos);
        const float* source[DynamicNotchCore::maxChannels] = {};
        float* target[DynamicNotchCore::maxChannels] = {};
        for (int ch = 0; ch < channels; ++ch)
        {
            source[ch] = in[ch] + pos;
            target[ch] = out[ch] + pos;
            std::copy (source[ch], source[ch] + n, dry[(size_t) ch].begin());
        }

        narrow.process (source, target, n);
        wide.process (target, target, n);

        if (gain == 1.0 && gainTarget == 1.0 && delta == 0.0 && deltaTarget == 0.0)
            continue;                               // rien à ajouter : le signal reste exact au bit près

        for (int i = 0; i < n; ++i)
        {
            gain += gainCoef * (gainTarget - gain);
            if (std::abs (gainTarget - gain) < 1.0e-7)
                gain = gainTarget;
            delta = deltaTarget > delta ? std::min (1.0, delta + step) : std::max (deltaTarget, delta - step);

            for (int ch = 0; ch < channels; ++ch)
            {
                const double y = target[ch][i], removed = (double) dry[(size_t) ch][(size_t) i] - y;
                target[ch][i] = (float) ((y + delta * (removed - y)) * gain);
            }
        }
    }
}
