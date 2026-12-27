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
    constexpr int releaseAfter = 6;      // mode auto : analyses sans pic avant d'abandonner une bande (0,3 s)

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
    p.patienceSec    = limit (p.patienceSec,    0.0f,   60.0f,    d.patienceSec);
    p.smoothDb       = limit (p.smoothDb,       0.0f,   24.0f,    d.smoothDb);
    for (auto& f : p.manualHz)    f = std::isfinite (f) && f >= 20.0f ? std::min (f, 96000.0f) : 0.0f;
    for (auto& m : p.manualMaxDb) m = limit (m, 0.0f, 60.0f, 3.0f);
    return p;
}

void DynamicNotchCore::prepare (double sampleRate, int, int numCh)
{
    sr = sampleRate > 0.0 ? sampleRate : 44100.0;
    numChannels = std::clamp (numCh, 0, maxChannels);
    mixStep  = 1.0 / (0.02 * sr);
    gainCoef = 1.0 - std::exp (-1.0 / (0.01 * sr));
    numBands = 0;
    finder.prepare (sr);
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
    soloMix = 0.0;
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
    const bool autoReady = params.mode == modeAuto && numBands == PeakFinder::maxPeaks;
    params = p;
    envCoef    = 1.0 - std::exp (-1.0 / (params.envelopeMs * 0.001 * sr));
    gainTarget = std::pow (10.0, params.outputGainDb / 20.0);

    if (params.mode == modeManual && ! rebuild)
        placeManualBands();
    else if (rebuild && params.mode == modeAuto && autoReady)
    {
        for (size_t i = 0; i < (size_t) numBands; ++i)      // les pics trouvés restent en place
            designBand (i);
        updateOverlap();
    }
    else if (rebuild)
        rebuildBands();
}

void DynamicNotchCore::rebuildBands()
{
    const int previous = numBands;
    const double top = 0.49 * sr;    // au-delà, le filtre n'a plus de sens (Nyquist)
    int count = 0;

    if (params.mode == modeAuto || params.mode == modeManual)
    {
        freq.fill (0.0);
        weakFor.fill (0);
        age.fill (0);
        finder.reset();
        clearBands (0, maxBands);
    }

    auto add = [&] (double f)
    {
        if (count < maxBands && f < top)
            freq[(size_t) count++] = f;
    };

    if (params.mode == modeAuto || params.mode == modeManual)
    {
        count = PeakFinder::maxPeaks;      // emplacements, remplis par placeAutoBands() ou placeManualBands()
    }
    else if (params.mode == modeWide)
    {
        for (int i = 0; i < 38; ++i)       // 200 Hz à 14,4 kHz, par sixièmes d'octave
            add (200.0 * std::pow (2.0, i / 6.0));
    }
    else if (params.mode == 0)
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

    for (size_t i = 0; i < (size_t) count; ++i)
        designBand (i);

    if (count > previous)
        clearBands (previous, count);

    numBands = count;
    shownBands.store (count, std::memory_order_relaxed);
    if (params.mode == modeManual)
        placeManualBands();
    updateOverlap();
}

// Filtre d'état TPT (Zavalishin) : même réponse que le biquad passe-bande (transformée
// bilinéaire, gain 1 au centre), mais stable quand les coefficients sont automatisés.
void DynamicNotchCore::designBand (size_t i)
{
    shownFreq[i].store ((float) freq[i], std::memory_order_relaxed);
    if (freq[i] <= 0.0)
        return;

    warped[i] = std::tan (pi * freq[i] / sr);
    auto design = [i] (Coefs& c, double tanHalf, double q)
    {
        c.k[i]  = 1.0 / q;
        c.a1[i] = 1.0 / (1.0 + tanHalf * (tanHalf + c.k[i]));
        c.a2[i] = tanHalf * c.a1[i];
        c.a3[i] = tanHalf * c.a2[i];
    };
    design (narrow, warped[i], params.qNarrow);
    design (wide,   warped[i], params.qWide);
}

// Quand des bandes serrées se recouvrent, leurs soustractions s'additionnent : sans
// correction, le plafond de réduction serait dépassé (voire la phase inversée).
// On divise donc par la somme des parties réelles des filtres au centre de la bande.
void DynamicNotchCore::updateOverlap()
{
    for (size_t i = 0; i < (size_t) numBands; ++i)
    {
        double sum = 0.0;
        for (size_t j = 0; j < (size_t) numBands; ++j)
        {
            if (freq[i] <= 0.0 || freq[j] <= 0.0)
                continue;
            const double x = params.qNarrow * (warped[i] / warped[j] - warped[j] / warped[i]);
            sum += 1.0 / (1.0 + x * x);
        }
        invOverlap[i] = sum > 0.0 ? 1.0 / sum : 1.0;
    }
}

void DynamicNotchCore::placeManualBands()
{
    bool changed = false;
    for (size_t i = 0; i < (size_t) maxManual; ++i)
    {
        const double f = params.manualHz[i] < 0.49 * sr ? (double) params.manualHz[i] : 0.0;
        if (f == freq[i])
            continue;
        if (freq[i] <= 0.0)
            clearBands ((int) i, (int) i + 1);
        freq[i] = f;
        designBand (i);
        changed = true;
    }
    if (changed)
        updateOverlap();
}

bool DynamicNotchCore::isLive (size_t i) const
{
    return freq[i] > 0.0 && (params.mode != modeAuto
        || (weakFor[i] < releaseAfter && age[i] * finder.secondsPerAnalysis() >= params.patienceSec));
}

void DynamicNotchCore::placeAutoBands()
{
    constexpr double startDb = 10.0, keepDb = 6.0;      // hystérésis : une bande ne clignote pas
    const double high = std::min ((double) params.fmax, 0.45 * sr);
    finder.analyse (params.fmin, high, startDb);

    std::array<bool, PeakFinder::maxPeaks> used {};
    const auto slots = (size_t) numBands;

    // 1. Les bandes en place suivent leur pic, ou se libèrent s'il a disparu.
    for (size_t i = 0; i < slots; ++i)
    {
        if (freq[i] <= 0.0)
            continue;

        ++age[i];
        const double reach = std::max (3.0 * finder.binWidth(), freq[i] * 0.004);
        int best = -1;
        for (int p = 0; p < finder.numPeaks(); ++p)
            if (! used[(size_t) p] && std::abs (finder.peak (p).freq - freq[i]) < reach
                && (best < 0 || std::abs (finder.peak (p).freq - freq[i]) < std::abs (finder.peak (best).freq - freq[i])))
                best = p;

        if (best >= 0)
        {
            used[(size_t) best] = true;
            freq[i] += 0.5 * (finder.peak (best).freq - freq[i]);
            designBand (i);
            weakFor[i] = 0;
            continue;
        }

        const bool inRange = freq[i] >= params.fmin - reach && freq[i] <= high + reach;
        weakFor[i] = inRange && finder.excessNear (freq[i]) >= keepDb ? 0 : weakFor[i] + 1;
        if (weakFor[i] >= releaseAfter && std::max (channels[0].g[i], channels[1].g[i]) < 1.0e-4)
        {
            freq[i] = 0.0;
            designBand (i);
        }
    }

    // 2. Les nouveaux pics, du plus marqué au moins marqué, prennent les places libres.
    for (int p = 0; p < finder.numPeaks(); ++p)
    {
        if (used[(size_t) p])
            continue;
        const double f = finder.peak (p).freq;
        bool tooClose = false;
        size_t slot = slots;
        for (size_t i = 0; i < slots; ++i)
        {
            if (freq[i] <= 0.0) slot = std::min (slot, i);
            else tooClose = tooClose || std::abs (freq[i] - f) < f / params.qNarrow;
        }
        if (tooClose || slot == slots)
            continue;

        freq[slot] = f;
        weakFor[slot] = 0;
        age[slot] = 0;
        designBand (slot);
        clearBands ((int) slot, (int) slot + 1);
    }
    updateOverlap();
}

void DynamicNotchCore::restartKeepingPeaks()
{
    clearBands (0, maxBands);
    controlCounter = 0;
}

void DynamicNotchCore::updateGains()
{
    const double offsetDb = 10.0 * std::log10 (params.qNarrow / params.qWide);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto& c = channels[(size_t) ch];
        for (size_t i = 0; i < (size_t) numBands; ++i)
        {
            double red = 0.0;

            const double maxRed = params.mode == modeManual ? params.manualMaxDb[i] : params.maxReductionDb;
            if (isLive (i) && c.envN[i] + c.envW[i] > 1.0e-12)       // -120 dBFS : silence, on ne touche à rien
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
    const bool solo = params.soloBand >= 0 && params.soloBand < numBands && freq[(size_t) params.soloBand] > 0.0;
    const double soloTarget = solo ? 1.0 : 0.0;
    if (solo)
        soloIndex = (size_t) params.soloBand;

    if (mix == 0.0 && mixTarget == 0.0)            // bypass établi : copie exacte
    {
        for (int ch = 0; ch < numChannels; ++ch)
            if (in[ch] != out[ch])
                std::memcpy (out[ch], in[ch], sizeof (float) * (size_t) numSamples);
        clearBands (0, numBands);
        gain = gainTarget;
        deltaMix = deltaTarget;
        soloMix = 0.0;
        publishMeters (false);
        return;
    }

    const auto nb = (size_t) numBands;
    Lane sub;
    std::array<double, maxChannels> soloPrevious {};

    const bool automatic = params.mode == modeAuto;

    for (int s = 0; s < numSamples; ++s)
    {
        if (automatic && numChannels > 0)
        {
            const float l = in[0][s], r = numChannels > 1 ? in[1][s] : 0.0f;
            if (finder.push (std::isfinite (l) ? l : 0.0, std::isfinite (r) ? r : 0.0))
                placeAutoBands();
        }

        if (controlCounter == 0)
        {
            updateGains();
            controlCounter = controlInterval;
        }
        --controlCounter;

        mix = mixTarget > mix ? std::min (1.0, mix + mixStep) : std::max (mixTarget, mix - mixStep);
        deltaMix = deltaTarget > deltaMix ? std::min (1.0, deltaMix + mixStep) : std::max (deltaTarget, deltaMix - mixStep);
        soloMix = soloTarget > soloMix ? std::min (1.0, soloMix + mixStep) : std::max (soloTarget, soloMix - mixStep);
        gain += gainCoef * (gainTarget - gain);
        if (std::abs (gainTarget - gain) < 1.0e-7)
            gain = gainTarget;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& c = channels[(size_t) ch];
            const float dry = in[ch][s];
            const double x = std::isfinite (dry) ? (double) dry : 0.0;

            soloPrevious[(size_t) ch] = c.ns1[soloIndex];       // état avant : redonne la sortie du filtre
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

            const double alone = soloMix > 0.0 ? narrow.k[soloIndex] * 0.5 * (c.ns1[soloIndex] + soloPrevious[(size_t) ch]) : 0.0;
            double removed = 0.0;
            for (size_t i = 0; i < nb; ++i)
                removed += sub[i];

            double y = x - removed;
            y += deltaMix * (removed - y);
            y += soloMix * (alone - y);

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
