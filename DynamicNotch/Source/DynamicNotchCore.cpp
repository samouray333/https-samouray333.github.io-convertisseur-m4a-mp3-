#include "DynamicNotchCore.h"
#include <algorithm>
#include <cmath>
#include <cstring>

#if defined (__GNUC__)
 #pragma GCC diagnostic ignored "-Wfloat-equal"   // égalités exactes voulues
#endif

namespace
{
    constexpr double pi = 3.14159265358979323846;

    float limit (float v, float lo, float hi, float fallback)
    {
        return std::isfinite (v) ? std::min (std::max (v, lo), hi) : fallback;
    }
}

DynamicNotchCore::Params DynamicNotchCore::sanitise (Params p)
{
    const Params d;
    p.qNarrow        = limit (p.qNarrow,        1.0f,   1000.0f,  d.qNarrow);
    p.qWide          = limit (p.qWide,          0.1f,   100.0f,   d.qWide);
    p.thresholdDb    = limit (p.thresholdDb,   -100.0f, 100.0f,   d.thresholdDb);
    p.maxReductionDb = limit (p.maxReductionDb, 0.0f,   60.0f,    d.maxReductionDb);
    p.slope          = limit (p.slope,          0.0f,   10.0f,    d.slope);
    p.envelopeMs     = limit (p.envelopeMs,     0.1f,   10000.0f, d.envelopeMs);
    p.fmin           = limit (p.fmin,           20.0f,  96000.0f, d.fmin);
    p.fmax           = limit (p.fmax,           20.0f,  96000.0f, d.fmax);
    p.step           = limit (p.step,           1.0f,   20000.0f, d.step);
    p.outputGainDb   = limit (p.outputGainDb,  -100.0f, 24.0f,    d.outputGainDb);
    return p;
}

void DynamicNotchCore::prepare (double sampleRate, int, int numCh)
{
    sr = sampleRate > 0.0 ? sampleRate : 44100.0;
    numChannels = std::clamp (numCh, 0, maxChannels);
    mixStep  = 1.0 / (0.02 * sr);
    gainCoef = 1.0 - std::exp (-1.0 / (0.01 * sr));
    numBands = 0;
    rebuildBands();
    setParams (params);
    reset();
}

void DynamicNotchCore::reset()
{
    clearBands (0, maxBands);
    controlCounter = 0;
    mix  = params.enabled ? 1.0 : 0.0;
    deltaMix = params.delta ? 1.0 : 0.0;
    gain = gainTarget;
}

void DynamicNotchCore::clearBands (int first, int last)
{
    for (auto& c : channels)
        for (auto* lane : { &c.ns1, &c.ns2, &c.ws1, &c.ws2, &c.envN, &c.envW, &c.g, &c.gInc, &c.redDb })
            std::fill (lane->begin() + first, lane->begin() + last, 0.0);
}

void DynamicNotchCore::setParams (const Params& raw)
{
    const auto p = sanitise (raw);
    const bool rebuild = p.mode != params.mode || p.fmin != params.fmin || p.fmax != params.fmax
                      || p.step != params.step || p.qNarrow != params.qNarrow || p.qWide != params.qWide;
    params = p;
    envCoef    = 1.0 - std::exp (-1.0 / (params.envelopeMs * 0.001 * sr));
    gainTarget = std::pow (10.0, params.outputGainDb / 20.0);

    if (rebuild)
        rebuildBands();
}

void DynamicNotchCore::rebuildBands()
{
    const int previous = numBands;
    const double top = 0.49 * sr;    // au-delà, le filtre n'a plus de sens (Nyquist)
    int count = 0;

    auto add = [&] (double f)
    {
        if (count < maxBands && f < top)
            freq[(size_t) count++] = f;
    };

    if (params.mode == 0)
    {
        for (double f : { 3200.0, 4400.0, 6600.0, 7400.0, 8000.0, 9600.0, 10000.0, 12800.0, 13400.0, 14600.0 })
            add (f);
    }
    else
    {
        for (int i = 0; i < maxBands; ++i)     // f recalculée : pas de cumul d'erreur d'arrondi
        {
            const double f = (double) params.fmin + i * (double) params.step;
            if (f > params.fmax + 0.001)
                break;
            add (f);
        }
    }

    // Filtre d'état TPT (Zavalishin) : même réponse que le biquad passe-bande (transformée
    // bilinéaire, gain 1 au centre), mais stable quand les coefficients sont automatisés.
    auto design = [] (Coefs& c, size_t i, double tanHalf, double q)
    {
        c.k[i]  = 1.0 / q;
        c.a1[i] = 1.0 / (1.0 + tanHalf * (tanHalf + c.k[i]));
        c.a2[i] = tanHalf * c.a1[i];
        c.a3[i] = tanHalf * c.a2[i];
    };

    Lane warped {};
    for (size_t i = 0; i < (size_t) count; ++i)
    {
        warped[i] = std::tan (pi * freq[i] / sr);
        design (narrow, i, warped[i], params.qNarrow);
        design (wide,   i, warped[i], params.qWide);
        shownFreq[i].store ((float) freq[i], std::memory_order_relaxed);
    }

    // Quand des bandes serrées se recouvrent, leurs soustractions s'additionnent : sans
    // correction, le plafond de réduction serait dépassé (voire la phase inversée).
    // On divise donc par la somme des parties réelles des filtres au centre de la bande.
    for (size_t i = 0; i < (size_t) count; ++i)
    {
        double sum = 0.0;
        for (size_t j = 0; j < (size_t) count; ++j)
        {
            const double x = params.qNarrow * (warped[i] / warped[j] - warped[j] / warped[i]);
            sum += 1.0 / (1.0 + x * x);
        }
        invOverlap[i] = 1.0 / sum;
    }

    if (count > previous)
        clearBands (previous, count);

    numBands = count;
    shownBands.store (count, std::memory_order_relaxed);
}

void DynamicNotchCore::updateGains()
{
    const double offsetDb = 10.0 * std::log10 (params.qNarrow / params.qWide);
    const double maxRed = params.maxReductionDb;

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto& c = channels[(size_t) ch];
        for (size_t i = 0; i < (size_t) numBands; ++i)
        {
            double red = 0.0;

            if (c.envN[i] + c.envW[i] > 1.0e-12)       // -120 dBFS : silence, on ne touche à rien
            {
                const double excess = 10.0 * std::log10 ((c.envN[i] + 1.0e-18) / (c.envW[i] + 1.0e-18)) + offsetDb;
                red = std::clamp (excess - params.thresholdDb, 0.0, maxRed);
                red = std::min (red * params.slope, maxRed);
            }
            c.redDb[i] = red;
        }
    }

    if (params.stereoLink && numChannels == 2)
        for (size_t i = 0; i < (size_t) numBands; ++i)
            channels[0].redDb[i] = channels[1].redDb[i] = std::max (channels[0].redDb[i], channels[1].redDb[i]);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto& c = channels[(size_t) ch];
        for (size_t i = 0; i < (size_t) numBands; ++i)
        {
            const double red = c.redDb[i];
            const double target = red > 0.0 ? (1.0 - std::pow (10.0, -red / 20.0)) * invOverlap[i] : 0.0;
            c.gInc[i] = (target - c.g[i]) / controlInterval;
        }
    }
}

void DynamicNotchCore::process (const float* const* in, float* const* out, int numSamples)
{
    if (numSamples <= 0)
        return;

    const double mixTarget = params.enabled ? 1.0 : 0.0;
    const double deltaTarget = params.delta ? 1.0 : 0.0;

    if (mix == 0.0 && mixTarget == 0.0)            // bypass établi : copie exacte
    {
        for (int ch = 0; ch < numChannels; ++ch)
            if (in[ch] != out[ch])
                std::memcpy (out[ch], in[ch], sizeof (float) * (size_t) numSamples);
        clearBands (0, numBands);
        gain = gainTarget;
        deltaMix = deltaTarget;
        publishMeters (false);
        return;
    }

    const auto nb = (size_t) numBands;
    Lane sub;

    for (int s = 0; s < numSamples; ++s)
    {
        if (controlCounter == 0)
        {
            updateGains();
            controlCounter = controlInterval;
        }
        --controlCounter;

        mix = mixTarget > mix ? std::min (1.0, mix + mixStep) : std::max (mixTarget, mix - mixStep);
        deltaMix = deltaTarget > deltaMix ? std::min (1.0, deltaMix + mixStep) : std::max (deltaTarget, deltaMix - mixStep);
        gain += gainCoef * (gainTarget - gain);
        if (std::abs (gainTarget - gain) < 1.0e-7)
            gain = gainTarget;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& c = channels[(size_t) ch];
            const float dry = in[ch][s];
            const double x = std::isfinite (dry) ? (double) dry : 0.0;

            for (size_t i = 0; i < nb; ++i)        // boucle vectorisable, sans dépendance entre bandes
            {
                const double n3 = x - c.ns2[i];
                const double n1 = narrow.a1[i] * c.ns1[i] + narrow.a2[i] * n3;
                const double n2 = c.ns2[i] + narrow.a2[i] * c.ns1[i] + narrow.a3[i] * n3;
                c.ns1[i] = 2.0 * n1 - c.ns1[i];
                c.ns2[i] = 2.0 * n2 - c.ns2[i];
                const double yn = narrow.k[i] * n1;

                const double w3 = x - c.ws2[i];
                const double w1 = wide.a1[i] * c.ws1[i] + wide.a2[i] * w3;
                const double w2 = c.ws2[i] + wide.a2[i] * c.ws1[i] + wide.a3[i] * w3;
                c.ws1[i] = 2.0 * w1 - c.ws1[i];
                c.ws2[i] = 2.0 * w2 - c.ws2[i];
                const double yw = wide.k[i] * w1;

                c.envN[i] += envCoef * (yn * yn - c.envN[i]);
                c.envW[i] += envCoef * (yw * yw - c.envW[i]);
                c.g[i]    += c.gInc[i];
                sub[i]     = c.g[i] * yn;
            }

            double removed = 0.0;
            for (size_t i = 0; i < nb; ++i)
                removed += sub[i];

            double y = x - removed;
            y += deltaMix * (removed - y);

            out[ch][s] = (float) (x + mix * (y * gain - x));
        }
    }

    publishMeters (true);
}

void DynamicNotchCore::publishMeters (bool active)
{
    for (size_t i = 0; i < (size_t) numBands; ++i)
    {
        double r = 0.0;
        if (active)
            for (int ch = 0; ch < numChannels; ++ch)
                r = std::max (r, channels[(size_t) ch].redDb[i]);
        shownRed[i].store ((float) r, std::memory_order_relaxed);
    }
}
