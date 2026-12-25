// La chaîne d'effets complète, dans l'ordre choisi par l'utilisateur.
#pragma once
#include "Dsp.h"
#include "Modules.h"

namespace vq
{
struct Settings
{
    float p[NumParams]; bool on[NumModules]; Order order = defaultOrder();
    int key = 0, scale = Major; bool live = false; float inDb = 0, outDb = 0; double bpm = 120;
    Settings()
    {
        for (int i = 0; i < NumParams; ++i) p[i] = paramDefs[i].def;
        for (int i = 0; i < NumModules; ++i) on[i] = moduleDefs[i].defaultOn;
    }
};

class Engine
{
public:
    static constexpr int kBlock = 32;

    void prepare (double s, const Settings& st)
    {
        sr = s; live = st.live; order = st.order; tuner.prepare (sr, live);
        look = std::max (8, (int) (0.0015 * sr));
        for (int c = 0; c < 2; ++c)
        {
            tuneDry[c].prepare (tuner.latency()); limLine[c].prepare (look);
            dbLine[c].prepare ((int) (0.06 * sr)); chLine[c].prepare ((int) (0.04 * sr)); dl[c].prepare ((int) (4.1 * sr));
        }
        limGain.assign ((size_t) look, 1.0f); limIdx = 0; limHold = 1; limSum = (double) look; peakLine.prepare (look);
        verb.prepare (sr);
        for (int i = 0; i < NumParams; ++i) { sm[i] = st.p[i]; used[i] = -1.0e9f; }
        for (int i = 0; i < NumModules; ++i) wet[i] = st.on[i] ? 1.0f : 0.0f;
        for (auto* b : { &hp1, &hp2, &low, &mud, &pres, &high, &dsHp, &dsShelf, &drLp, &airHp, &airLp, &dlLp, &dlHp }) b->reset();
        dlHp.highpass (150, sr); inG = dbToGain (st.inDb); outG = dbToGain (st.outDb);
        gateEnv = 0; gateG = 1; dsEnv = 0; dsRed = 0; dsCnt = 0; cpGr = 0; duckEnv = 0; dlTime = delaySamples (st); hold = 0; fade = 1;
        for (auto& x : drPrev) x = 0; for (auto& x : airPrev) x = 0;
        dbPh = 0; chPh = 0; update();
    }
    int latency() const { return tuner.latency() + look; }
    float reduction = 0;             // réduction du compresseur, en dB, pour l'affichage
    float detected() const { return tuner.detected; }
    float target() const { return tuner.target; }

    void process (float* L, float* R, int n, const Settings& st)
    {
        tuner.setKey (st.key, st.scale); float gr = 0;
        for (int i = 0; i < n; i += kBlock) { block (L + i, R + i, std::min (kBlock, n - i), st); gr = std::min (gr, cpGr); }
        reduction = st.on[Comp] ? gr : 0;
    }
private:
    double delaySamples (const Settings& st) const
    {
        const int d = std::clamp ((int) std::lround (st.p[DlDiv]), 0, 6);
        return std::min (4.0 * sr, delayBeats[d] * 60.0 / std::max (30.0, st.bpm) * sr);
    }
    bool changed (std::initializer_list<int> ids)
    { bool c = false; for (int i : ids) if (std::abs (sm[i] - used[i]) > 1.0e-4f * std::max (1.0f, std::abs (sm[i]))) { used[i] = sm[i]; c = true; } return c; }
    void update()
    {
        if (changed ({ EqHp })) { hp1.highpass (sm[EqHp], sr, 0.541); hp2.highpass (sm[EqHp], sr, 1.307); }
        if (changed ({ EqLow })) low.shelf (false, 180, sr, sm[EqLow]);
        if (changed ({ EqMud })) mud.peak (350, sr, 0.9, sm[EqMud]);
        if (changed ({ EqPres })) pres.peak (3500, sr, 0.8, sm[EqPres]);
        if (changed ({ EqAir })) high.shelf (true, 9000, sr, sm[EqAir]);
        if (changed ({ DsFreq })) dsHp.highpass (sm[DsFreq], sr);
        if (changed ({ DrTone })) drLp.lowpass (sm[DrTone], sr);
        if (changed ({ AirFreq })) { airHp.highpass (sm[AirFreq], sr); airLp.lowpass (17000, sr); }
        if (changed ({ DlTone })) dlLp.lowpass (sm[DlTone], sr);
        if (changed ({ RvDecay, RvTone, RvPre })) verb.set (sm[RvDecay], sm[RvPre], sm[RvTone]);
        tuner.set (sm[TuneAmt] * 0.01f, sm[TuneSpeed], std::round (sm[TuneShift]));
    }
    void block (float* L, float* R, int n, const Settings& st)
    {
        const float k = 1 - coef (15, sr / kBlock);
        for (int i = 0; i < NumParams; ++i)
        {
            const bool step = i == DlDiv || i == TuneShift;
            sm[i] += (st.p[i] - sm[i]) * (step ? 1.0f : k);
            if (std::abs (st.p[i] - sm[i]) < 1.0e-4f) sm[i] = st.p[i];
        }
        update();
        const float ig = dbToGain (st.inDb), og = dbToGain (st.outDb), gk = 1 - coef (10, sr);
        for (int i = 0; i < n; ++i)
        {
            inG += (ig - inG) * gk;
            if (! std::isfinite (L[i])) L[i] = 0; if (! std::isfinite (R[i])) R[i] = 0;
            L[i] = std::clamp (L[i] * inG, -16.0f, 16.0f); R[i] = std::clamp (R[i] * inG, -16.0f, 16.0f);
        }
        const float wk = (float) (1.0 / (0.01 * sr));
        for (int m : order)
        {
            const bool delayed = m == Tune || m == Limiter;
            const float t = st.on[m] ? 1.0f : 0.0f;
            if (! delayed && t == 0 && wet[m] == 0) { if (! cleared[m]) clear (m); continue; }
            cleared[m] = false;
            float a[kBlock], b[kBlock]; std::copy (L, L + n, a); std::copy (R, R + n, b);
            if (m == Tune) for (int i = 0; i < n; ++i)
            { tuneDry[0].push (L[i]); tuneDry[1].push (R[i]); a[i] = tuneDry[0].back (tuner.latency()); b[i] = tuneDry[1].back (tuner.latency()); }
            if (m == Limiter) for (int i = 0; i < n; ++i)
            { limLine[0].push (L[i]); limLine[1].push (R[i]); a[i] = limLine[0].back (look); b[i] = limLine[1].back (look); }
            run (m, L, R, n, st);
            for (int i = 0; i < n; ++i)
            {
                if (wet[m] != t) wet[m] = t > wet[m] ? std::min (t, wet[m] + wk) : std::max (t, wet[m] - wk);
                L[i] = a[i] + wet[m] * (L[i] - a[i]); R[i] = b[i] + wet[m] * (R[i] - b[i]);
            }
        }
        // Changement d'ordre : on baisse le son 5 ms, on échange, on remonte
        const float fk = (float) (1.0 / (0.005 * sr)); const bool swap = order != st.order;
        for (int i = 0; i < n; ++i)
        {
            fade = std::clamp (fade + (swap ? -fk : fk), 0.0f, 1.0f); outG += (og - outG) * gk;
            L[i] *= fade * outG; R[i] *= fade * outG;
        }
        if (swap && fade <= 0) order = st.order;
    }
    void clear (int m)
    {
        cleared[m] = true;
        if (m == Delay) for (auto& d : dl) d.clear();
        if (m == Reverb) { verb.prepare (sr); used[RvDecay] = -1.0e9f; }
    }
    static double logcosh (double x) { x = std::abs (x); return x + std::log1p (std::exp (-2 * x)) - 0.6931471805599453; }
    // tanh sans repliement (moyenne exacte entre deux échantillons)
    static float sat (float x, double& prev)
    {
        const double d = x - prev; const double y = std::abs (d) < 1.0e-5 ? std::tanh (0.5 * (x + prev)) : (logcosh (x) - logcosh (prev)) / d;
        prev = x; return (float) y;
    }
    void run (int m, float* L, float* R, int n, const Settings& st)
    {
        const float* p = sm;
        switch (m)
        {
            case Gate:
            {
                const float ek = coef (8, sr), open = coef (1.5f, sr), close = coef (p[GateRel], sr), floorG = dbToGain (-p[GateRange]);
                const float on = dbToGain (p[GateThr]), off = on * 0.6f;
                for (int i = 0; i < n; ++i)
                {
                    const float x = std::max (std::abs (L[i]), std::abs (R[i])); gateEnv = std::max (x, gateEnv * ek);
                    if (gateEnv > on) hold = (int) (0.05 * sr); else if (gateEnv < off && hold > 0) --hold;
                    const float t = hold > 0 ? 1.0f : floorG; gateG = t + (gateG - t) * (t > gateG ? open : close);
                    L[i] *= gateG; R[i] *= gateG;
                }
                break;
            }
            case Tune: for (int i = 0; i < n; ++i) tuner.run (L[i], R[i]); break;
            case Eq:
                for (int c = 0; c < 2; ++c) { float* x = c ? R : L;
                    for (int i = 0; i < n; ++i) x[i] = high.run (c, pres.run (c, mud.run (c, low.run (c, hp2.run (c, hp1.run (c, x[i])))))); }
                break;
            case DeEss:
            {
                const float at = coef (0.6f, sr), re = coef (45, sr);
                for (int i = 0; i < n; ++i)
                {
                    const float a = dsHp.run (0, L[i]), b = dsHp.run (1, R[i]), x = std::max (std::abs (a), std::abs (b));
                    dsEnv = x + (dsEnv - x) * (x > dsEnv ? at : re);
                    // Étagère d'aigus mobile : elle ne déphase presque pas, contrairement à une soustraction
                    if (dsCnt-- <= 0)
                    {
                        dsCnt = 15; const float over = std::max (0.0f, gainToDb (dsEnv) - p[DsThr]), r = std::min (p[DsRange], over * 0.8f);
                        dsRed = r; dsShelf.shelf (true, p[DsFreq] * 0.85, sr, -dsRed);
                    }
                    L[i] = dsShelf.run (0, L[i]); R[i] = dsShelf.run (1, R[i]);
                }
                break;
            }
            case Comp:
            {
                const float at = coef (p[CpAtt], sr), re = coef (p[CpRel], sr), sl = 1 / p[CpRatio] - 1, mk = p[CpGain];
                for (int i = 0; i < n; ++i)
                {
                    const float o = gainToDb (std::max (std::abs (L[i]), std::abs (R[i]))) - p[CpThr];
                    const float knee = o <= -3 ? 0 : o >= 3 ? o : (o + 3) * (o + 3) / 12, t = knee * sl;
                    cpGr = t + (cpGr - t) * (t < cpGr ? at : re);
                    const float g = dbToGain (cpGr + mk); L[i] *= g; R[i] *= g;
                }
                break;
            }
            case Drive:
            {
                const float g = dbToGain (p[DrAmt] * 0.3f), back = 1 / std::pow (g, 0.65f), mix = p[DrMix] * 0.01f, bias = 0.15f * p[DrAmt] * 0.01f, off = std::tanh (bias);
                for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c)
                { float& x = c ? R[i] : L[i]; const float w = drLp.run (c, (sat (x * g + bias, drPrev[c]) - off) * back); x += mix * (w - x); }
                break;
            }
            case Air:
            {
                const float a = p[AirAmt] * 0.01f;
                for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c)
                { float& x = c ? R[i] : L[i]; x += a * airLp.run (c, sat (airHp.run (c, x) * 5, airPrev[c])) * 0.3f; }
                break;
            }
            case Doubler:
            {
                // Deux copies dont le retard glisse sans arrêt : c'est ce glissement qui désaccorde
                const double win = 0.03 * sr, rate = (std::pow (2.0, p[DbDetune] / 1200.0) - 1); const float mix = p[DbMix] * 0.01f, w = p[DbWidth] * 0.01f;
                for (int i = 0; i < n; ++i)
                {
                    const float mono = 0.5f * (L[i] + R[i]); dbLine[0].push (mono); dbPh += rate / win; if (dbPh >= 1) dbPh -= 1;
                    float v[2] {};
                    for (int k = 0; k < 2; ++k)
                    {
                        const double q = dbPh + k * 0.5 - (dbPh + k * 0.5 >= 1 ? 1 : 0); const float g = (float) (0.5 - 0.5 * std::cos (2 * kPi * q));
                        v[0] += g * dbLine[0].backFrac (0.009 * sr + (1 - q) * win); v[1] += g * dbLine[0].backFrac (0.014 * sr + q * win);
                    }
                    const float mid = 0.5f * (v[0] + v[1]) * (1 - w);
                    L[i] += mix * (w * v[0] + mid); R[i] += mix * (w * v[1] + mid);
                }
                break;
            }
            case Chorus:
            {
                const float mix = p[ChMix] * 0.01f; const double dep = p[ChDepth] * 0.01 * 0.005 * sr;
                for (int i = 0; i < n; ++i)
                {
                    chPh += p[ChRate] / sr; if (chPh >= 1) chPh -= 1; chLine[0].push (L[i]); chLine[1].push (R[i]);
                    L[i] += mix * (chLine[0].backFrac (0.012 * sr + dep * std::sin (2 * kPi * chPh)) - 0.3f * L[i]);
                    R[i] += mix * (chLine[1].backFrac (0.012 * sr + dep * std::cos (2 * kPi * chPh)) - 0.3f * R[i]);
                }
                break;
            }
            case Delay:
            {
                const double t = delaySamples (st); const float fb = p[DlFb] * 0.01f, mix = p[DlMix] * 0.01f, dk = p[DlDuck] * 0.01f, re = coef (250, sr), tk = 1 - coef (80, sr);
                for (int i = 0; i < n; ++i)
                {
                    dlTime += (t - dlTime) * tk; const double q = std::abs (t - dlTime) < 0.01 ? (dlTime = t) : dlTime;
                    const float a = dl[0].backFrac (q - 1), b = dl[1].backFrac (q - 1), x = 0.5f * (L[i] + R[i]);
                    dl[0].push (dlHp.run (0, dlLp.run (0, x + fb * b))); dl[1].push (dlHp.run (1, dlLp.run (1, a)));   // gauche puis droite
                    duckEnv = std::max (std::abs (x), duckEnv * re); const float g = mix * (1 - dk * std::min (1.0f, duckEnv * 5));
                    L[i] += g * (a + 0.25f * b); R[i] += g * (b + 0.25f * a);
                }
                break;
            }
            case Reverb:
            {
                const float mix = p[RvMix] * 0.01f;
                for (int i = 0; i < n; ++i) { float a, b; verb.run (L[i], R[i], a, b); L[i] += mix * a; R[i] += mix * b; }
                break;
            }
            case Limiter:
            {
                // Le gain est calculé en avance, donc aucun échantillon ne dépasse le plafond
                const float push = dbToGain (p[LmGain]), ceil = dbToGain (p[LmCeil]), re = 1 - coef (60, sr);
                for (int i = 0; i < n; ++i)
                {
                    const float x = push * std::max (std::abs (L[i]), std::abs (R[i])); peakLine.push (x);
                    float pk = 0; for (int j = 0; j <= look; ++j) pk = std::max (pk, peakLine.back (j));
                    const float need = pk > ceil ? ceil / pk : 1.0f; limHold = need < limHold ? need : limHold + (need - limHold) * re;
                    limSum += limHold - limGain[(size_t) limIdx]; limGain[(size_t) limIdx] = limHold; if (++limIdx >= look) limIdx = 0;
                    const float g = push * (float) (limSum / look);
                    L[i] = std::clamp (limLine[0].back (n - 1 - i + look) * g, -ceil, ceil); R[i] = std::clamp (limLine[1].back (n - 1 - i + look) * g, -ceil, ceil);
                }
                break;
            }
            default: break;
        }
    }

    double sr = 48000; bool live = false; Order order = defaultOrder(); Tuner tuner; Fdn verb;
    Line tuneDry[2], limLine[2], dbLine[2], chLine[2], dl[2], peakLine;
    Biquad hp1, hp2, low, mud, pres, high, dsHp, dsShelf, drLp, airHp, airLp, dlLp, dlHp;
    float sm[NumParams] {}, used[NumParams] {}, wet[NumModules] {}; bool cleared[NumModules] {};
    std::vector<float> limGain; double limSum = 0; int limIdx = 0, look = 72, hold = 0; float limHold = 1;
    float inG = 1, outG = 1, gateEnv = 0, gateG = 1, dsEnv = 0, dsRed = 0, cpGr = 0, duckEnv = 0, fade = 1; int dsCnt = 0; double drPrev[2] {}, airPrev[2] {}, dlTime = 0, dbPh = 0, chPh = 0;
};
}
