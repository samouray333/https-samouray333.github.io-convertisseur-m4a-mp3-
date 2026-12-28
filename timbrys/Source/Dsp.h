#pragma once
// Moteur audio de Timbrys. Aucune allocation ni verrou après prepare().
#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstring>
#include <memory>
#include <vector>
#include <juce_dsp/juce_dsp.h>
#include "Params.h"

namespace tdsp
{
constexpr float pi = 3.14159265358979f;
inline float db2g (float d) { return std::pow (10.0f, d * 0.05f); }
inline float g2db (float g) { return 20.0f * std::log10 (std::max (g, 1.0e-7f)); }
inline float clamp (float x, float a, float b) { return std::min (std::max (x, a), b); }
inline float coef (float ms, float sr) { return 1.0f - std::exp (-1.0f / (0.001f * std::max (ms, 0.01f) * sr)); }

//==============================================================================
struct Svf // filtre à topologie préservée, 2 pôles
{
    enum Type { lp, hp, bp, bell, highShelf };
    float a1 = 1, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0, s1[2] {}, s2[2] {}, gg = 1, kk = 1;
    void reset() { s1[0] = s1[1] = s2[0] = s2[1] = 0; }
    void set (Type t, float f, float q, float gainDb, float sr)
    {
        float g = std::tan (pi * clamp (f, 5.0f, sr * 0.45f) / sr), k = 1.0f / q;
        const float A = std::pow (10.0f, gainDb / 40.0f);
        if (t == bell) k = 1.0f / (q * A);
        if (t == highShelf) g *= std::sqrt (A);
        gg = g; kk = k;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
        switch (t)
        {
            case lp: m0 = 0; m1 = 0; m2 = 1; break;
            case hp: m0 = 1; m1 = -k; m2 = -1; break;
            case bp: m0 = 0; m1 = k; m2 = 0; break;
            case bell: m0 = 1; m1 = k * (A * A - 1); m2 = 0; break;
            case highShelf: m0 = A * A; m1 = k * (1 - A) * A; m2 = 1 - A * A; break;
        }
    }
    float responseDb (float f, float sr) const // réponse exacte, pour l'affichage
    {
        const std::complex<float> s (0, std::tan (pi * std::min (f, sr * 0.49f) / sr) / gg), d = s * s + kk * s + 1.0f;
        return g2db (std::abs (m0 + (m1 * s + m2) / d));
    }
    float run (float x, int c)
    {
        const float v3 = x - s2[c], v1 = a1 * s1[c] + a2 * v3, v2 = s2[c] + a2 * s1[c] + a3 * v3;
        s1[c] = 2 * v1 - s1[c]; s2[c] = 2 * v2 - s2[c];
        return m0 * x + m1 * v1 + m2 * v2;
    }
};

struct Ring
{
    std::vector<float> b; int mask = 0, w = 0;
    void prepare (int n) { int s = 1; while (s < n + 8) s <<= 1; b.assign ((size_t) s, 0.0f); mask = s - 1; w = 0; }
    void clear() { std::fill (b.begin(), b.end(), 0.0f); }
    void push (float x) { w = (w + 1) & mask; b[(size_t) w] = x; }
    float at (int d) const { return b[(size_t) ((w - d) & mask)]; }
    float lin (float d) const { const int i = (int) d; const float f = d - (float) i; return at (i) + f * (at (i + 1) - at (i)); }
    float cubic (float d) const // d >= 1
    {
        const int i = (int) d; const float f = d - (float) i;
        const float a = at (i - 1), b0 = at (i), c = at (i + 1), e = at (i + 2);
        const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b0 + 2 * c - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b0 - c);
        return ((c3 * f + c2) * f + c1) * f + b0;
    }
};

//==============================================================================
// Détection de hauteur (méthode YIN sur signal ramené vers 24 kHz)
struct Pitch
{
    static constexpr int W = 512, maxLag = 360;
    float sr = 24000; std::vector<float> buf, d; int pos = 0, hop = 0; Svf aa; int dec = 2, phase = 0;
    float f0 = 0, clarity = 0; float held = 0;
    void prepare (float fullSr) { dec = std::max (1, (int) std::lround (fullSr / 24000)); phase = 0; sr = fullSr / (float) dec; buf.assign (W + maxLag + 2, 0); d.assign (maxLag + 2, 0); lin.assign (buf.size(), 0); aa.set (Svf::lp, 2500, 0.707f, 0, fullSr); aa.reset(); pos = hop = 0; f0 = 0; }
    std::vector<float> lin;
    bool push (float x)
    {
        x = aa.run (x, 0); if (++phase < dec) return false; phase = 0;
        buf[(size_t) pos] = x; if (++pos == (int) buf.size()) pos = 0;
        if (++hop < 128) return false;
        hop = 0; analyse(); return true;
    }
    void analyse()
    {
        const int n = (int) buf.size();
        std::copy (buf.begin() + pos, buf.end(), lin.begin());
        std::copy (buf.begin(), buf.begin() + pos, lin.begin() + (n - pos));
        float e = 0; for (int i = 0; i < W; ++i) e += lin[(size_t) i] * lin[(size_t) i];
        if (e / W < 1.0e-7f) { f0 = 0; return; }
        const int top = std::min (maxLag, (int) (sr / 65.0f)), low = std::max (4, (int) (sr / 1100.0f));
        float sum = 0; d[0] = 1;
        const float* x = lin.data();
        for (int t = 1; t <= top; ++t)
        {
            float acc[8] {}; const float* y = x + t; for (int i = 0; i < W; i += 8) for (int j = 0; j < 8; ++j) { const float q = x[i + j] - y[i + j]; acc[j] += q * q; } // 8 voies : vectorisé par le compilateur
            float s = 0; for (float q : acc) s += q;
            sum += s; d[(size_t) t] = sum > 0 ? s * (float) t / sum : 1.0f;
        }
        int best = 0;
        for (int t = low; t < top; ++t)
            if (d[(size_t) t] < 0.15f) { while (t + 1 < top && d[(size_t) t + 1] < d[(size_t) t]) ++t; best = t; break; }
        if (! best) { f0 = 0; return; }
        const float a = d[(size_t) best - 1], b0 = d[(size_t) best], c = d[(size_t) best + 1], den = a - 2 * b0 + c;
        const float off = std::abs (den) > 1.0e-9f ? clamp (0.5f * (a - c) / den, -0.5f, 0.5f) : 0.0f;
        f0 = sr / ((float) best + off); clarity = 1 - b0;
    }
};

// Correction de justesse : lecture à vitesse variable et sauts d'une période exacte en fondu
struct Tuner
{
    static constexpr float latencyMs = 20.0f;
    float sr = 48000, delay = 960, base = 960, corr = 0, period = 200, ratio = 1;
    float oldDelay = 0; int fade = 0, fadeLen = 1; Ring r[2]; Pitch pitch; int target = -1; bool live = false;
    static constexpr float liveMs = 8.0f; // mode direct : pour chanter en s'entendant
    std::atomic<float> shownNote { -1 }, shownTarget { -1 };
    static int latencyFor (float s, bool lv) { return (int) std::round (s * (lv ? liveMs : latencyMs) * 0.001f); }
    void setLive (bool lv)
    {
        if (lv == live) return; live = lv; const float b = (float) latencyFor (sr, lv);
        oldDelay = delay; delay = std::max (2.0f, delay + b - base); base = b; fadeLen = fade = (int) (sr * 0.006f); // glissement sans clic
    }
    void prepare (float s) { sr = s; base = (float) latencyFor (s, live); for (auto& q : r) q.prepare ((int) (s * 0.08f)); pitch.prepare (s); reset(); }
    void reset() { delay = base; corr = 0; fade = 0; target = -1; for (auto& q : r) q.clear(); }
    static bool allowed (int note, int key, int scale)
    {
        static const int masks[] = { 0xFFF, 0xAB5, 0x5AD, 0x295, 0x4A9 }; // chromatique, majeur, mineur, penta majeure, penta mineure
        return (masks[scale] >> (((note - key) % 12 + 12) % 12)) & 1;
    }
    void feed (float l, float rr) { r[0].push (l); r[1].push (rr); }
    void track (float l, float rr, float amount, float speedMs, int key, int scale)
    {
        if (pitch.push (0.5f * (l + rr)))
        {
            const float hopMs = 128000.0f / pitch.sr;
            if (pitch.f0 > 0)
            {
                const float note = 69 + 12 * std::log2 (pitch.f0 / 440.0f);
                int best = -1; float bd = 99;
                for (int n = (int) note - 4; n <= (int) note + 5; ++n)
                    if (allowed (n, key, scale)) { float ds = std::abs (note - (float) n); if (n == target) ds -= 0.15f; if (ds < bd) { bd = ds; best = n; } }
                target = best; period = sr / pitch.f0;
                const float want = clamp ((float) best - note, -4, 4);
                corr += (want - corr) * (speedMs < 1 ? 1.0f : 1 - std::exp (-hopMs / speedMs));
                shownNote = note; shownTarget = (float) best;
            }
            else { corr *= 0.7f; target = -1; shownNote = -1; shownTarget = -1; }
            ratio = std::exp2 (corr * amount / 12.0f);
        }
    }
    void process (float& l, float& rr)
    {
        delay += 1 - ratio;
        const bool late = ratio < 1 && delay > base + 0.52f * period, early = ratio > 1 && delay < base - std::min (0.52f * period, base - 0.001f * sr);
        if (fade == 0 && std::abs (ratio - 1) > 1.0e-5f && (late || early))
        {
            oldDelay = delay; delay += late ? -period : period;
            delay = std::max (delay, 2.0f); fadeLen = fade = (int) std::min (period * 0.6f, sr * 0.006f);
        }
        const float mixOld = fade > 0 ? (float) fade / (float) fadeLen : 0.0f;
        float o[2];
        for (int c = 0; c < 2; ++c)
        {
            o[c] = r[c].cubic (delay);
            if (fade > 0) o[c] += mixOld * (r[c].cubic (std::max (2.0f, oldDelay)) - o[c]);
        }
        if (fade > 0) { oldDelay += 1 - ratio; --fade; }
        l = o[0]; rr = o[1];
    }
};

//==============================================================================
struct Comp // deux étages : crête rapide puis nivellement lent
{
    float sr = 48000, e1 = 0, e2 = 0, gr = 0; Svf sc;
    void prepare (float s) { sr = s; sc.set (Svf::hp, 90, 0.707f, 0, s); sc.reset(); e1 = e2 = gr = mk = 0; mkC = coef (12, s); amt = -1; setup (0, 0); }
    static float curve (float lv, float thr, float ratio, float knee)
    {
        const float o = lv - thr, s = 1 - 1 / ratio;
        if (o <= -knee * 0.5f) return 0;
        if (o >= knee * 0.5f) return o * s;
        const float q = o + knee * 0.5f; return s * q * q / (2 * knee);
    }
    float thr1 = 0, thr2 = 0, rat1 = 4, rat2 = 2, at1 = 0, rl1 = 0, at2 = 0, rl2 = 0, makeup = 0, mk = 0, mkC = 1, amt = -1; int sty = -1;
    void setup (float amount, int style)
    {
        if (std::abs (amount - amt) < 1.0e-5f && style == sty) return;
        amt = amount; sty = style;
        static const float A1[] = { 8, 12, 0.8f }, R1[] = { 120, 70, 50 }, Q1[] = { 2.5f, 4, 8 };
        rat1 = 1 + (Q1[style] - 1) * std::min (1.0f, amount * 2); rat2 = 1 + 2 * std::min (1.0f, amount * 2);
        thr1 = -8 - 24 * amount; thr2 = -14 - 24 * amount;
        at1 = coef (A1[style], sr); rl1 = coef (R1[style], sr); at2 = coef (30, sr); rl2 = coef (260, sr);
        const float a = curve (-9, thr2, rat2, 10);
        makeup = a + curve (-9 - a, thr1, rat1, 6) + 3 * std::min (1.0f, amount * 2);
    }
    float gain (float l, float r) // renvoie le gain linéaire
    {
        const float pk = std::max (std::abs (sc.run (l, 0)), std::abs (sc.run (r, 1)));
        const float lv = g2db (pk);
        const float g2 = curve (lv, thr2, rat2, 10); e2 += (g2 - e2) * (g2 > e2 ? at2 : rl2);
        const float g1 = curve (lv - e2, thr1, rat1, 6); e1 += (g1 - e1) * (g1 > e1 ? at1 : rl1);
        gr = e1 + e2; mk += (makeup - mk) * mkC;
        return db2g (mk - gr);
    }
};

struct DeEss
{
    float sr = 48000, eh = 0, ef = 0, g = 0; Svf hp, shelf; float at = 0, rl = 0; int tick = 0;
    void prepare (float s) { sr = s; hp.set (Svf::hp, 5200, 0.707f, 0, s); hp.reset(); shelf.reset(); shelf.set (Svf::highShelf, 4700, 0.8f, 0, s); tick = 0; at = coef (1, s); rl = coef (45, s); eh = ef = g = 0; }
    void process (float& l, float& r, float amt)
    {
        const float hl = hp.run (l, 0), hr = hp.run (r, 1);
        const float ph = std::max (std::abs (hl), std::abs (hr)), pf = std::max (std::abs (l), std::abs (r));
        eh += (ph - eh) * (ph > eh ? at : rl); ef += (pf - ef) * (pf > ef ? at : rl);
        float red = 0;
        if (eh > 0.0005f) red = clamp ((g2db (eh / (ef + 1.0e-6f)) - (-3 - 14 * amt)) * 0.85f, 0, amt < 0 ? 0.0f : 4 + 12 * amt);
        g += (red - g) * (red > g ? at : rl);
        // plateau aigu dynamique : coupe vraiment dès 5 kHz (soustraire un passe-haut déphasé n'y faisait presque rien)
        if ((tick++ & 7) == 0) shelf.set (Svf::highShelf, 4700, 0.8f, -g, sr);
        l = shelf.run (l, 0); r = shelf.run (r, 1);
    }
};

struct Gate
{
    float sr = 48000, env = 0, g = 1; int hold = 0;
    void prepare (float s) { sr = s; env = 0; g = 1; hold = 0; ea = coef (0.5f, s); er = coef (30, s); op = coef (1.5f, s); cl = coef (90, s); }
    float ea = 0, er = 0, op = 0, cl = 0;
    float run (float l, float r, float thrDb)
    {
        const float p = std::max (std::abs (l), std::abs (r)); env += (p - env) * (p > env ? ea : er);
        const float t = db2g (thrDb);
        if (env > t) hold = (int) (sr * 0.12f); else if (hold > 0 && env < t * 0.6f) --hold;
        const float want = hold > 0 ? 1.0f : 0.02f; g += (want - g) * (want > g ? op : cl); return g;
    }
};

// Suiveur de voix : mémorise le niveau des passages chantés et ignore les silences
struct VoiceGate
{
    float fast = 0, top = -90, c = 0, sr = 48000; Svf hp;
    void prepare (float s) { sr = s; c = coef (25, s); hp.set (Svf::hp, 120, 0.707f, 0, s); hp.reset(); fast = 0; top = -90; }
    void push (float m) { const float x = hp.run (m, 0); fast += (x * x - fast) * c; }
    float db() const { return 10 * std::log10 (fast + 1.0e-12f); }
    bool active (int n) { const float l = db(); top = l > top ? top + (l - top) * 0.2f : top - 1.5f * (float) n / sr; return l > -62 && l > top - 18; }
};

struct Leveler // ramène la voix vers -20 dB RMS, gelé pendant les silences
{
    float g = 0, avg = -20, heard = 0;
    void reset() { g = 0; avg = -20; heard = 0; }
    void step (float lv, bool on, float sec)
    {
        if (! on) return;
        heard += sec; const float tau = clamp (heard, 0.03f, 0.9f); avg += (lv - avg) * (1 - std::exp (-sec / tau));
        const float want = clamp (-20 - avg, -18, 24); g += (want - g) * (1 - std::exp (-sec / (want < g ? 0.06f : clamp (heard * 0.5f, 0.02f, 0.25f))));
    }
};

struct Balance // compare en continu la voix à une balance de voix mixée et corrige l'écart
{
    static constexpr int n = 5; Svf band[n + 1], eq[n]; float e[n + 1] {}, avg[n] {}, g[n] {}, heard = 0, c = 0, sr = 48000;
    void prepare (float s)
    {
        static const float f[] = { 180, 380, 3000, 6000, 11000, 1000 }, q[] = { 1.2f, 1.2f, 1.0f, 1.2f, 1.2f, 0.8f };
        sr = s; c = coef (25, s); heard = 0; for (int i = 0; i <= n; ++i) { band[i].set (Svf::bp, f[i], q[i], 0, s); band[i].reset(); e[i] = 0; } for (int i = 0; i < n; ++i) { eq[i].reset(); avg[i] = target (i); g[i] = 0; }
    }
    static float target (int i) { static const float t[] = { 3.5f, 2.0f, -3.0f, -8.5f, -7.5f }; return t[i]; }
    void push (float m) { for (int i = 0; i <= n; ++i) { const float x = band[i].run (m, 0); e[i] += (x * x - e[i]) * c; } }
    void step (bool on, float sec, float amt)
    {
        static const float up[] = { 5, 2, 7, 8, 11 }, dn[] = { -6, -7, -6, -7, -7 }, f[] = { 170, 400, 2900, 5600, 9500 };
        if (on) { heard += sec; const float k = 1 - std::exp (-sec / clamp (heard, 0.1f, 4.0f)); const float r = 10 * std::log10 (e[n] + 1.0e-10f); for (int i = 0; i < n; ++i) avg[i] += (clamp (10 * std::log10 (e[i] + 1.0e-10f) - r, -45, 25) - avg[i]) * k; }
        const float s = 1 - std::exp (-sec / 0.25f);
        for (int i = 0; i < n; ++i) { g[i] += (amt * clamp (target (i) - avg[i], dn[i], up[i]) - g[i]) * s; eq[i].set (i == n - 1 ? Svf::highShelf : Svf::bell, f[i], i == n - 1 ? 0.6f : 0.75f, g[i], sr); }
    }
    float run (float x, int ch) { for (auto& q : eq) x = q.run (x, ch); return x; }
};

struct Lfo { float ph = 0; float step (float hz, float sr) { ph += hz / sr; if (ph >= 1) ph -= 1; return std::sin (2 * pi * ph); } };

struct Doubler // deux voix désaccordées de +/- 9 cents
{
    Ring b; float ph[2] { 0, 0.5f }; float sr = 48000;
    void prepare (float s) { sr = s; b.prepare ((int) (s * 0.12f)); }
    void run (float in, float& wl, float& wr)
    {
        b.push (in); const float win = 0.045f * sr; float o[2];
        for (int v = 0; v < 2; ++v)
        {
            const float det = v ? -0.0058f : 0.0052f, off = (v ? 0.021f : 0.013f) * sr;
            ph[v] += det / win * -1; if (ph[v] >= 1) ph[v] -= 1; if (ph[v] < 0) ph[v] += 1;
            const float p2 = ph[v] >= 0.5f ? ph[v] - 0.5f : ph[v] + 0.5f, s = std::sin (pi * ph[v]);
            o[v] = s * s * b.lin (off + ph[v] * win) + (1 - s * s) * b.lin (off + p2 * win);
        }
        wl = o[0]; wr = o[1];
    }
};

struct Reverb // réseau de 8 lignes à retard modulées, matrice de Hadamard
{
    Ring pre, ap[2][3], ln[8]; float len[8] {}, gn[8] {}, damp[8] {}, lpS[8] {}, sr = 48000, fade = 1; Lfo lfo[4]; Svf inHp;
    int type = 0, pending = 0; float dec = -1, dampC = 0.4f, diff = 0.6f; Svf outLp;
    void prepare (float s)
    {
        sr = s; pre.prepare ((int) (s * 0.25f)); for (auto& c : ap) for (auto& a : c) a.prepare ((int) (s * 0.03f));
        for (auto& l : ln) l.prepare ((int) (s * 0.2f)); inHp.set (Svf::hp, 180, 0.707f, 0, s); inHp.reset(); outLp.reset(); setType (0);
        for (int i = 0; i < 4; ++i) lfo[i].ph = 0.23f * (float) i;
        std::fill (lpS, lpS + 8, 0.0f);
    }
    void setType (int t)
    {
        type = pending = t; dec = -1;
        static const float ms[] = { 31.7f, 37.3f, 41.9f, 47.1f, 53.3f, 59.9f, 67.1f, 73.7f };
        static const float size[] = { 0.62f, 0.42f, 1.15f, 1.9f }, cut[] = { 9500, 6500, 7000, 3800 }, df[] = { 0.72f, 0.55f, 0.66f, 0.7f };
        for (int i = 0; i < 8; ++i) len[i] = ms[i] * size[t] * 0.001f * sr;
        dampC = 1 - std::exp (-2 * pi * cut[t] / sr); diff = df[t]; outLp.set (Svf::lp, cut[t] * 1.4f, 0.6f, 0, sr);
        for (auto& l : ln) l.clear();
    }
    void clear() { pre.clear(); for (auto& c : ap) for (auto& a : c) a.clear(); for (auto& l : ln) l.clear(); std::fill (lpS, lpS + 8, 0.0f); inHp.reset(); outLp.reset(); }
    void setDecay (float d) { if (std::abs (d - dec) < 1.0e-4f) return; dec = d; for (int i = 0; i < 8; ++i) gn[i] = std::pow (10.0f, -3 * len[i] / (d * sr)); }
    void run (float l, float r, float preMs, float& ol, float& orr)
    {
        static const float at[2][3] = { { 4.7f, 8.3f, 13.1f }, { 5.3f, 9.1f, 12.3f } };
        if (pending != type) { fade -= 1 / (0.02f * sr); if (fade <= 0) { fade = 0; setType (pending); } } else fade = std::min (1.0f, fade + 1 / (0.05f * sr));
        pre.push (inHp.run (0.5f * (l + r), 0));
        const float x = pre.lin (1 + preMs * 0.001f * sr); float in[2];
        for (int c = 0; c < 2; ++c)
        {
            float v = x;
            for (int k = 0; k < 3; ++k) { const float d = ap[c][k].at ((int) (at[c][k] * 0.001f * sr)); const float u = v - diff * d; ap[c][k].push (u); v = d + diff * u; }
            in[c] = v;
        }
        float y[8]; float m[4]; for (int i = 0; i < 4; ++i) m[i] = lfo[i].step (0.31f + 0.17f * (float) i, sr) * 0.00012f * sr;
        for (int i = 0; i < 8; ++i) { const float v = ln[i].lin (len[i] + ((i & 1) ? -m[i / 2] : m[i / 2])); lpS[i] += (v - lpS[i]) * dampC; y[i] = lpS[i] * gn[i]; }
        ol = 0.42f * (y[0] - y[2] + y[4] - y[6]); orr = 0.42f * (y[1] - y[3] + y[5] - y[7]);
        for (int s = 1; s < 8; s <<= 1) for (int i = 0; i < 8; ++i) if (! (i & s)) { const float a = y[i], b = y[i | s]; y[i] = a + b; y[i | s] = a - b; }
        for (int i = 0; i < 8; ++i) ln[i].push (y[i] * 0.353553f + in[i & 1]);
        ol = outLp.run (ol, 0) * fade; orr = outLp.run (orr, 1) * fade;
    }
};

struct Delay
{
    Ring b[2]; Svf hp, lp, lhp, llp; Lfo wow; float t = -1, sr = 48000, slew = 0; int filled = 0;
    void prepare (float s) { sr = s; for (auto& q : b) q.prepare ((int) (s * 4.2f)); hp.set (Svf::hp, 160, 0.707f, 0, s); lp.set (Svf::lp, 7500, 0.707f, 0, s); lhp.set (Svf::hp, 420, 0.8f, 0, s); llp.set (Svf::lp, 2900, 0.9f, 0, s); for (auto* f : { &hp, &lp, &lhp, &llp }) f->reset(); t = -1; slew = coef (120, s); filled = 0; }
    void restart() { t = -1; filled = 0; for (auto* f : { &hp, &lp, &lhp, &llp }) f->reset(); } // repart à vide sans effacer 4 s de mémoire
    void run (float l, float r, float ms, float fb, float pp, float lofi, float& ol, float& orr)
    {
        const float want = clamp (ms * 0.001f * sr, 8, sr * 4.0f); if (t < 0) t = want; t += (want - t) * slew;
        const float d = t + (1 + wow.step (0.9f, sr)) * lofi * 0.0012f * sr;
        const bool any = (int) d + 2 < filled; if (filled < b[0].mask) ++filled; float y[2] = { any ? b[0].lin (d) : 0.0f, any ? b[1].lin (d) : 0.0f };
        for (int c = 0; c < 2; ++c)
        {
            const float n = lp.run (hp.run (y[c], c), c), m = llp.run (lhp.run (y[c], c), c);
            y[c] = lofi > 0 ? n + lofi * (std::tanh (2.2f * m) * 0.55f - n) : n;
        }
        ol = y[0]; orr = y[1]; const float mono = 0.5f * (l + r);
        b[0].push (l + pp * (mono * 1.4f - l) + fb * (y[0] + pp * (y[1] - y[0])));
        b[1].push (r * (1 - pp) + fb * (y[1] + pp * (y[0] - y[1])));
    }
};

struct Limiter // crête réelle (true peak, x4) : minimum glissant puis moyenne sur la même fenêtre
{
    static constexpr int taps = 24, look = 12;
    int n = 72; Ring d[2]; std::vector<float> avg, mv; std::vector<int> mi; int head = 0, tail = 0, k = 0, ap = 0; double sum = 0; float rel = 1, rc = 0;
    float h[4][taps] {}, hist[2][taps * 2] {}; int hp = 0, hot = 0;
    void prepare (float s)
    {
        n = (int) (s * 0.0015f); for (auto& q : d) q.prepare (n + look + 4); avg.assign ((size_t) n, 1.0f); mv.assign ((size_t) n + 2, 1.0f); mi.assign ((size_t) n + 2, 0); head = tail = k = ap = 0; sum = n; rel = 1; rc = coef (60, s);
        for (int p = 0; p < 4; ++p)
        {
            float t = 0;
            for (int i = 0; i < taps; ++i) { const float x = (float) (i - 11) - 0.25f * (float) p, w = 0.5f + 0.5f * std::cos (pi * x / 12.5f); h[p][i] = (std::abs (x) < 1.0e-6f ? 1.0f : std::sin (pi * x) / (pi * x)) * w; t += h[p][i]; }
            for (auto& q : h[p]) q /= t;
        }
        std::memset (hist, 0, sizeof (hist)); hp = hot = 0;
    }
    int latency() const { return n - 1 + look; }
    float peak (float l, float r) // plus forte valeur entre les échantillons, pas seulement dessus
    {
        const float a = std::max (std::abs (l), std::abs (r)); hist[0][hp] = hist[0][hp + taps] = l; hist[1][hp] = hist[1][hp + taps] = r; hp = (hp + 1) % taps;
        if (a > 0.4f) hot = taps + 1; if (hot == 0) return a; --hot; float m = a;
        for (auto& c : hist) { const float* x = c + hp; for (auto& q : h) { float y = 0; for (int i = 0; i < taps; ++i) y += q[i] * x[i]; m = std::max (m, std::abs (y)); } }
        return m;
    }
    void run (float& l, float& r, bool on)
    {
        constexpr float ceil = 0.891f, aim = 0.884f; // -1 dBTP : marge pour l'encodage MP3 et le streaming
        const int cap = (int) mv.size();
        d[0].push (l); d[1].push (r);
        const float p = on ? peak (l, r) : 0.0f, g = p > aim ? aim / p : 1.0f;
        while (head != tail) { const int last = (tail + cap - 1) % cap; if (mv[(size_t) last] >= g) tail = last; else break; }
        mv[(size_t) tail] = g; mi[(size_t) tail] = k; tail = (tail + 1) % cap;
        while (k - mi[(size_t) head] >= n) head = (head + 1) % cap;
        k = (k + 1) & 0x3FFFFFFF; if (k == 0) { const float keep = mv[(size_t) head]; head = 0; tail = 1; mv[0] = keep; mi[0] = 0; }
        const float mn = mv[(size_t) head]; rel = std::min (mn, rel + (1 - rel) * rc);
        sum += rel - avg[(size_t) ap]; avg[(size_t) ap] = rel; ap = (ap + 1) % n;
        const float q = (float) (sum / n); l = d[0].at (latency()) * q; r = d[1].at (latency()) * q;
        if (on) { l = clamp (l, -ceil, ceil); r = clamp (r, -ceil, ceil); }
    }
};

// Harmonies : deux voix recalées période par période (PSOLA), le timbre de la voix est conservé
struct Harmony
{
    struct Grain { float delay = 0, half = 1, pos = 0; bool on = false; };
    struct Voice { Grain g[6]; float next = 0, semi = 0, drift = 0; Lfo lfo; } v[2];
    Ring b; float sr = 48000, period = 200, sinceMark = 0, env = 0, up = 0, dn = 0, glide = 0; bool voiced = false;
    void prepare (float s) { sr = s; b.prepare ((int) (s * 0.08f)); up = coef (12, s); dn = coef (25, s); glide = coef (18, s); clear(); }
    void clear() { b.clear(); env = 0; sinceMark = 0; period = sr / 200; for (int i = 0; i < 2; ++i) { for (auto& q : v[i].g) q.on = false; v[i].next = 0; v[i].semi = 0; v[i].lfo.ph = 0.4f * (float) i; } }
    static int stepInScale (int note, int degrees, int key, int scale) // tierce, quinte... dans la gamme du morceau
    {
        static const int fixed[] = { 0, 2, 4, 5, 7, 9, 11, 12 };
        if (scale == 0) return note + (degrees < 0 ? -1 : 1) * fixed[std::min (7, std::abs (degrees))];
        const int full = scale == 3 ? 1 : scale == 4 ? 2 : scale, dir = degrees < 0 ? -1 : 1; int n = note, left = std::abs (degrees);
        for (int guard = 0; left > 0 && guard < 40; ++guard) { n += dir; if (Tuner::allowed (n, key, full)) --left; }
        return n;
    }
    static void intervals (int type, int note, int key, int scale, float* out)
    {
        static const int deg[][2] = { { 2, 2 }, { -2, -2 }, { 2, -2 }, { 4, 4 }, { 2, 4 }, { 7, -7 } };
        for (int i = 0; i < 2; ++i) out[i] = (float) (stepInScale (note, deg[type][i], key, scale) - note);
    }
    // f0 : hauteur chantée (0 si pas de note) ; semi : intervalle visé par voix
    void run (float in, float f0, const float* semi, float& o0, float& o1)
    {
        b.push (in); const bool was = voiced; voiced = f0 > 0; if (voiced) period = clamp (sr / f0, sr / 1200, sr / 62);
        if (voiced && ! was) for (int i = 0; i < 2; ++i) if (env < 0.01f) v[i].semi = semi[i];
        env += ((voiced ? 1.0f : 0.0f) - env) * (voiced ? up : dn); o0 = o1 = 0;
        sinceMark += 1;
        if (sinceMark >= period * 1.12f) // recale le repère sur le sommet le plus proche, une fois par période
        {
            sinceMark -= period; const int w = (int) (period * 0.12f); int at = 0; float m = -1; const int c = (int) sinceMark;
            for (int k = -w; k <= w; ++k) if (c + k >= 0) { const float x = b.at (c + k); if (x > m) { m = x; at = k; } }
            sinceMark += 0.3f * (float) at;
        }
        if (env < 1.0e-4f) return;
        float o[2] {};
        for (int i = 0; i < 2; ++i)
        {
            auto& q = v[i]; q.semi += (semi[i] - q.semi) * glide;
            const float cents = (i ? -7.0f : 6.0f) + 5.0f * q.lfo.step (i ? 4.3f : 5.1f, sr), ratio = std::exp2 ((q.semi + cents * 0.01f) / 12);
            if ((q.next -= 1) <= 0)
            {
                Grain* s = nullptr; for (auto& g : q.g) if (! g.on) { s = &g; break; }
                if (s != nullptr) { s->on = true; s->half = period; s->pos = -q.next; s->delay = std::max (2.0f, period + sinceMark + q.next + (i ? 0.004f * sr : 0.0f)); } // seconde voix légèrement en retard
                q.next += std::max (8.0f, period / ratio);
            }
            for (auto& g : q.g) if (g.on)
            {
                const float x = g.pos / g.half; o[i] += (0.5f - 0.5f * std::cos (pi * x)) * b.lin (g.delay) / std::sqrt (std::max (0.5f, ratio));
                if ((g.pos += 1) >= 2 * g.half) g.on = false;
            }
        }
        o0 = o[0] * env; o1 = o[1] * env;
    }
};

//==============================================================================
struct Engine
{
    float sr = 48000; P::Values cur = P::defaults(), pre = P::defaults(); std::atomic<float> meterIn { 0 }, meterOut { 0 }, meterGr { 0 }, meterEss { 0 };
    Tuner tuner; Gate gate; Svf hpf, body, mud, pres, air; DeEss dees; Comp comp; Doubler dbl; Harmony harm; VoiceGate vg; Leveler lev; Balance bal; Reverb rev, amb; Delay dly; Limiter lim;
    Ring cho[2], flg[2], lofR[2], dry[2], thru[2]; Lfo choL, flgL, panL, lofL; float flgFb[2] {}, hold[2] {}, holdPh = 0; Svf fxLp, fxHp, ph1, ph2, toneHp;
    std::unique_ptr<juce::dsp::Oversampling<float>> os; int osLat = 0, satWarm = 0; float duck = 0, dA = 0, dR = 0, byp = 0, lvG = 1, dstP[2] {}, semi[2] {};
    bool first = true, satOn = false, revOn = false, ambOn = false, dlyOn = false, harmOn = false; double eA = 0, eB = 0; float matchDb = 0;

    // Valeurs interpolées à chaque échantillon : aucun palier audible quand on tourne un bouton
    struct Ramp { float v, d; float next() { return v += d; } };
    enum { rIn, rOut, rGate, rTune, rMix, rLof, rPhn, rLp, rHp, rFlg, rCho, rDbl, rPan, rDly, rRev, rAmb, rWid, rPre, rHarm, rHw, rMatch, rSat, rByp, rCount };
    float last[rCount] {};
    Ramp ramp (int i, float target, int n) { const float a = first ? target : last[i]; last[i] = target; return { a, (target - a) / (float) n }; }

    void prepare (double s, int)
    {
        sr = (float) s; os = std::make_unique<juce::dsp::Oversampling<float>> (2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        os->initProcessing (32); osLat = juce::roundToInt (os->getLatencyInSamples());
        tuner.prepare (sr); gate.prepare (sr); dees.prepare (sr); comp.prepare (sr); dbl.prepare (sr); harm.prepare (sr); rev.prepare (sr); amb.prepare (sr); amb.setType (1); amb.setDecay (0.35f); vg.prepare (sr); lev.reset(); bal.prepare (sr); dly.prepare (sr); lim.prepare (sr);
        for (int c = 0; c < 2; ++c) { cho[c].prepare ((int) (sr * 0.05f)); flg[c].prepare ((int) (sr * 0.02f)); lofR[c].prepare ((int) (sr * 0.03f)); dry[c].prepare ((int) (sr * 0.1f)); thru[c].prepare (osLat + 40); flgFb[c] = hold[c] = dstP[c] = 0; }
        for (auto* f : { &hpf, &body, &mud, &pres, &air, &fxLp, &fxHp, &ph1, &ph2, &toneHp }) f->reset();
        toneHp.set (Svf::hp, 3200, 0.707f, 0, sr * 4); dA = coef (8, sr); dR = coef (280, sr); duck = 0; first = true; satOn = revOn = ambOn = dlyOn = harmOn = false; satWarm = 0; eA = eB = 0; matchDb = 0;
    }
    int latency (bool tuneOn, bool live) const { return osLat + lim.latency() + (tuneOn ? Tuner::latencyFor (sr, live) : 0); }

    void process (float* L, float* R, int n, const P::Values& target, double bpm, bool bypassed)
    {
        float pkI = 0, pkO = 0, mGr = 0, mEs = 0;
        for (int o = 0; o < n; o += 32) chunk (L + o, R + o, std::min (32, n - o), target, bpm, bypassed, pkI, pkO, mGr, mEs);
        auto up = [] (std::atomic<float>& a, float v) { if (v > a.load()) a = v; };
        up (meterIn, pkI); up (meterOut, pkO); meterGr = mGr; meterEss = mEs;
    }

    void chunk (float* L, float* R, int n, const P::Values& t, double bpm, bool bypassed, float& pkI, float& pkO, float& mGr, float& mEs)
    {
        // Double lissage : départ et arrivée en douceur
        const float k = first ? 1.0f : 1 - std::exp (-(float) n / (0.008f * sr));
        for (size_t i = 0; i < P::count; ++i)
        {
            if (P::info[i].type == 2) { cur[i] = pre[i] = t[i]; continue; }
            pre[i] += (t[i] - pre[i]) * k; cur[i] += (pre[i] - cur[i]) * k; if (std::abs (t[i] - cur[i]) < 1.0e-4f && std::abs (t[i] - pre[i]) < 1.0e-4f) cur[i] = pre[i] = t[i];
        }
        byp += ((bypassed ? 1.0f : 0.0f) - byp) * k; if (byp < 1.0e-4f) byp = 0; if (byp > 0.9999f) byp = 1;
        auto v = [this] (P::Id i) { return cur[(size_t) i]; };
        auto pc = [this] (P::Id i, P::Id on) { const float x = cur[(size_t) i] * 0.01f * cur[(size_t) on]; return x < 1.0e-4f ? 0.0f : x; };

        const float eqOn = v (P::eq_on);
        hpf.set (Svf::hp, 8 + (v (P::hpf) - 8) * eqOn, 0.707f, 0, sr);
        body.set (Svf::bell, v (P::body_f), 0.8f, v (P::body) * eqOn, sr); mud.set (Svf::bell, v (P::mud_f), 1.1f, v (P::mud) * eqOn, sr);
        pres.set (Svf::bell, v (P::pres_f), 0.8f, v (P::pres) * eqOn, sr); air.set (Svf::highShelf, v (P::air_f), 0.6f, v (P::air) * eqOn, sr);
        const float dAmt = pc (P::dees, P::dees_on); comp.setup (pc (P::comp, P::comp_on), (int) t[P::comp_sty]);
        const int key = (int) t[P::tune_key], scl = (int) t[P::tune_scl]; const bool tuneLat = t[P::tune_on] > 0.5f, live = t[P::live] > 0.5f;
        const float hv = pc (P::harm, P::harm_on), hw = v (P::harm_wid) * 0.01f; const int hType = (int) t[P::harm_typ];
        tuner.setLive (live); if (hv > 0 && ! harmOn) harm.clear(); harmOn = hv > 0;

        const float lvA = v (P::lvl) * 0.01f, blA = v (P::bal) * 0.01f * eqOn; const bool act = vg.active (n); const float sec = (float) n / sr;
        lev.step (vg.db(), act, sec); bal.step (act, sec, blA); const float lvG0 = lvG, lvG1 = db2g (lev.g * lvA); lvG = lvG1;
        const int dl = latency (tuneLat, live);
        auto gi = ramp (rIn, db2g (v (P::in)), n), gt = ramp (rGate, v (P::gate_on), n), tn = ramp (rTune, v (P::tune_on), n), mx = ramp (rMix, v (P::comp_mix) * 0.01f, n), hg = ramp (rHarm, 1.3f * hv * std::sqrt (hv), n), hp = ramp (rHw, hw, n);
        const bool tuning = tn.v > 0 || last[rTune] > 0, gating = gt.v > 0 || last[rGate] > 0; double sA = 0, sB = 0;
        for (int i = 0; i < n; ++i)
        {
            dry[0].push (L[i]); dry[1].push (R[i]);
            const float g0 = gi.next(); float l = L[i] * g0, r = R[i] * g0; pkI = std::max (pkI, std::max (std::abs (l), std::abs (r)));
            tuner.feed (l, r); if (tuning || harmOn) tuner.track (l, r, v (P::tune_amt) * 0.01f, v (P::tune_spd), key, scl);
            const float tw = tn.next(); if (tuning) { float a = l, b = r; tuner.process (a, b); l += tw * (a - l); r += tw * (b - r); }
            const float gw = gt.next(); if (gating) { const float g = 1 + gw * (gate.run (l, r, v (P::gate_thr)) - 1); l *= g; r *= g; }
            { const float m = 0.5f * (l + r); vg.push (m); bal.push (m); const float g = lvG0 + (lvG1 - lvG0) * (float) (i + 1) / (float) n; l = bal.run (l * g, 0); r = bal.run (r * g, 1); }
            l = air.run (pres.run (mud.run (body.run (hpf.run (l, 0), 0), 0), 0), 0); r = air.run (pres.run (mud.run (body.run (hpf.run (r, 1), 1), 1), 1), 1);
            sA += l * l + r * r;
            { const float g = 1 + mx.next() * (comp.gain (l, r) - 1); l *= g; r *= g; }
            const float hq = hg.next(), hs = hp.next();
            if (harmOn)
            {
                const float f = tuner.pitch.f0 > 0 ? tuner.pitch.f0 * (tuning ? tuner.ratio : 1.0f) : 0.0f; float a, b;
                if (tuner.target > 0) Harmony::intervals (hType, tuner.target, key, scl, semi);
                harm.run (0.5f * (l + r), f, semi, a, b); const float m = 0.5f * (a + b); l += hq * (m + hs * (a - m)); r += hq * (m + hs * (b - m));
            }
            L[i] = l; R[i] = r;
        }
        mGr = comp.gr;

        // Saturation, brillance et distorsion en suréchantillonnage x4 ; simple retard quand rien n'est actif
        {
            const float drv = pc (P::drive, P::col_on), ton = pc (P::tone, P::col_on), ds = pc (P::dst, P::dst_on); const bool want = drv > 0 || ton > 0 || ds > 0;
            if (want && ! satOn && last[rSat] <= 0) { os->reset(); toneHp.reset(); dstP[0] = dstP[1] = 0; satWarm = first ? 0 : 6; }
            satOn = want; const bool ready = satWarm <= 0; if (satWarm > 0) --satWarm;
            float sm = last[rSat] + ((want && ready ? 1.0f : 0.0f) - last[rSat]) * 0.25f; if (sm < 0.002f && ! want) sm = 0; if (sm > 0.998f || (first && want)) sm = 1;
            const bool run = want || last[rSat] > 0; auto sr1 = ramp (rSat, sm, n);
            float dly0[2][32]; for (int i = 0; i < n; ++i) { thru[0].push (L[i]); thru[1].push (R[i]); dly0[0][i] = thru[0].at (osLat); dly0[1][i] = thru[1].at (osLat); }
            if (run)
            {
                float* ch[] = { L, R }; juce::dsp::AudioBlock<float> bl (ch, 2, (size_t) n); auto up = os->processSamplesUp (bl);
                const float g = 1 + 7 * drv, bias = 0.18f * drv, dc = std::tanh (bias), nrm = 1 / std::pow (g, 0.62f), mix = std::min (1.0f, drv * 1.6f), dg = 3 + 45 * ds * ds, dn = 0.504f / std::pow (dg, 0.26f), dm = std::min (1.0f, ds * 2.5f);
                for (int c = 0; c < 2; ++c)
                {
                    float* x = up.getChannelPointer ((size_t) c); float pv = dstP[c]; auto F = [] (double q) { q = std::abs (q); return q - std::log1p (q); }; double pF = F (dg * pv);
                    for (int i = 0; i < n * 4; ++i)
                    {
                        float s = x[i];
                        if (ton > 0) { const float h = toneHp.run (s, c); s += ton * (0.45f * h + 0.35f * std::tanh (6 * h + 0.3f) - 0.35f * 0.29131f); }
                        if (drv > 0) s += mix * ((std::tanh (g * s + bias) - dc) * nrm - s);
                        if (ds > 0) // anti-repliement par primitive : le grain reste, pas les fréquences parasites
                        {
                            const float in = s, m = 0.5f * (s + pv); const double q = (double) dg * s, d = q - (double) dg * pv, nF = F (q);
                            const float y = std::abs (d) > 1.0e-3 ? (float) ((nF - pF) / d) : dg * m / (1 + std::abs (dg * m)); s = m + dm * (dn * y - m); pv = in; pF = nF;
                        }
                        else pv = s;
                        x[i] = s;
                    }
                    dstP[c] = pv;
                }
                os->processSamplesDown (bl);
                for (int i = 0; i < n; ++i) { const float w = sr1.next(); L[i] = dly0[0][i] + w * (L[i] - dly0[0][i]); R[i] = dly0[1][i] + w * (R[i] - dly0[1][i]); }
            }
            else for (int i = 0; i < n; ++i) { L[i] = dly0[0][i]; R[i] = dly0[1][i]; }
        }
        // Dé-esseur après la compression et la brillance, sinon elles remontent les sifflantes
        for (int i = 0; i < n; ++i) { if (dAmt > 0 || dees.g > 1.0e-3f) dees.process (L[i], R[i], dAmt > 0 ? dAmt : -1.0f); sB += L[i] * L[i] + R[i] * R[i]; }
        mEs = dAmt > 0 ? dees.g : 0;

        // Volume égal : rend au son traité le volume qu'il avait avant compression et couleur
        if (act) { const double q = 1 - std::exp (-sec / 0.4); eA += (sA / n - eA) * q; eB += (sB / n - eB) * q; }
        if (eA > 1.0e-8 && eB > 1.0e-8) matchDb += (clamp ((float) (10 * std::log10 (eA / eB)), -24, 12) - matchDb) * (1 - std::exp (-sec / 0.08f));
        auto mt = ramp (rMatch, db2g (matchDb * v (P::match)), n);

        const float fl = v (P::flt), fOn = v (P::flt_on), lf = pc (P::lof, P::lof_on), fg = pc (P::flg, P::flg_on), pn = pc (P::pan, P::pan_on), rv = pc (P::rev, P::rev_on), dv = pc (P::dly, P::dly_on), am = v (P::amb) * 0.01f;
        fxLp.set (Svf::lp, 18000 * std::pow (150.0f / 18000, clamp (-fl * 0.01f, 0, 1)), 1.1f, 0, sr); fxHp.set (Svf::hp, 25 * std::pow (4000.0f / 25, clamp (fl * 0.01f, 0, 1)), 1.1f, 0, sr);
        ph1.set (Svf::hp, 420, 0.9f, 0, sr); ph2.set (Svf::lp, 3100, 0.9f, 0, sr);
        const float beat = (float) (bpm > 20 ? bpm : 120) / 60.0f, holdN = std::max (1.0f, sr / (24000 * std::pow (0.16f, lf))), bits = std::exp2 (13 - 7 * lf);
        rev.pending = (int) t[P::rev_typ]; rev.setDecay (v (P::rev_dec));
        const float ms = t[P::dly_sync] > 0.5f ? 1000 * P::divBeats[(int) t[P::dly_div]] / beat : v (P::dly_ms);
        const float rd = v (P::rev_duck) * 0.01f, dd = v (P::dly_duck) * 0.01f; const bool lon = t[P::lim_on] > 0.5f;
        auto rl = ramp (rLof, lf, n), rp = ramp (rPhn, pc (P::phn, P::phn_on), n), r1 = ramp (rLp, fOn * clamp (-fl * 0.2f, 0, 1), n), r2 = ramp (rHp, fOn * clamp (fl * 0.2f, 0, 1), n), rf = ramp (rFlg, fg, n), rc = ramp (rCho, pc (P::chorus, P::col_on), n), rdb = ramp (rDbl, pc (P::dbl, P::col_on), n), rpn = ramp (rPan, pn, n),
             rdl = ramp (rDly, dv * dv * 1.1f, n), rrv = ramp (rRev, rv * rv * 1.3f, n), ram = ramp (rAmb, am * am * 1.5f, n), rw = ramp (rWid, v (P::rev_wid) * 0.01f, n), rpr = ramp (rPre, v (P::rev_pre), n), ro = ramp (rOut, db2g (v (P::out)), n), rb = ramp (rByp, byp, n);
        auto active = [this] (const Ramp& q, int id) { return q.v > 0 || last[id] > 0; };
        const bool dOn = active (rdl, rDly), vOn = active (rrv, rRev), aOn = active (ram, rAmb);
        if (dOn && ! dlyOn) dly.restart(); if (vOn && ! revOn) rev.clear(); if (aOn && ! ambOn) amb.clear(); dlyOn = dOn; revOn = vOn; ambOn = aOn; first = false;

        for (int i = 0; i < n; ++i)
        {
            const float mg = mt.next(); float x[2] = { L[i] * mg, R[i] * mg };
            for (int c = 0; c < 2; ++c) lofR[c].push (x[c]);
            if (const float q = rl.next(); q > 0)
            {
                const float wob = (1.1f + lofL.step (0.7f, sr)) * 0.0011f * sr * q + 1; holdPh += 1; const bool take = holdPh >= holdN; if (take) holdPh -= holdN;
                for (int c = 0; c < 2; ++c) { if (take) hold[c] = std::round (lofR[c].lin (wob) * bits) / bits; x[c] += std::min (1.0f, q * 4) * (hold[c] - x[c]); }
            }
            if (const float q = rp.next(); q > 0) for (int c = 0; c < 2; ++c) { const float y = std::tanh (3 * ph2.run (ph1.run (x[c], c), c)) * 0.6f; x[c] += q * (y - x[c]); }
            const float w1 = r1.next(), w2 = r2.next();
            if (fOn > 0) for (int c = 0; c < 2; ++c) { x[c] += w1 * (fxLp.run (x[c], c) - x[c]); x[c] += w2 * (fxHp.run (x[c], c) - x[c]); }
            const float qf = std::max (0.0f, rf.next()); for (int c = 0; c < 2; ++c) flg[c].push (x[c] + 0.65f * qf * flgFb[c]);
            if (qf > 0)
            {
                const float a = flgL.step (0.25f, sr);
                for (int c = 0; c < 2; ++c) { flgFb[c] = flg[c].lin ((0.0032f + 0.0026f * (c ? -a : a) * 0.95f) * sr); x[c] = x[c] * (1 - 0.25f * qf) + 0.7f * qf * flgFb[c]; }
            }
            for (int c = 0; c < 2; ++c) cho[c].push (x[c]);
            if (const float q = rc.next(); q > 0)
            {
                const float a = choL.step (0.6f, sr), b = std::cos (2 * pi * choL.ph);
                x[0] = x[0] * (1 - 0.2f * q) + 0.6f * q * cho[0].lin ((0.012f + 0.0028f * a) * sr); x[1] = x[1] * (1 - 0.2f * q) + 0.6f * q * cho[1].lin ((0.0145f + 0.0028f * b) * sr);
            }
            if (const float q = rdb.next(); q > 0) { float a, b; dbl.run (0.5f * (x[0] + x[1]), a, b); x[0] += 0.75f * q * a; x[1] += 0.75f * q * b; } else dbl.b.push (0.5f * (x[0] + x[1]));
            if (const float q = rpn.next(); q > 0) { const float a = panL.step (beat * 0.5f, sr) * q, z = (a + 1) * pi * 0.25f; x[0] *= std::cos (z) * 1.41421f; x[1] *= std::sin (z) * 1.41421f; }

            const float loud = std::min (1.0f, std::max (std::abs (x[0]), std::abs (x[1])) * 6); duck += (loud - duck) * (loud > duck ? dA : dR);
            float a = 0, b = 0, dl0 = 0, dr0 = 0; const float kd = rdl.next() * (1 - 0.9f * dd * duck), kr = rrv.next() * (1 - 0.85f * rd * duck), pd = rpr.next(), wd = rw.next(), ka = ram.next();
            if (dOn) { dly.run (x[0], x[1], ms, v (P::dly_fb) * 0.01f, v (P::dly_pp), v (P::dly_lofi), dl0, dr0); dl0 *= kd; dr0 *= kd; }
            if (vOn) rev.run (x[0] + 0.35f * dl0, x[1] + 0.35f * dr0, pd, a, b);
            const float m = 0.5f * (a + b), sd = 0.5f * (a - b) * wd;
            if (aOn) { float p, q; amb.run (x[0], x[1], 4, p, q); dl0 += ka * p; dr0 += ka * q; }
            const float go = ro.next(); float l = (x[0] + dl0 + (m + sd) * kr) * go, r = (x[1] + dr0 + (m - sd) * kr) * go;
            lim.run (l, r, lon);
            if (const float q = rb.next(); q > 0) { l += q * (dry[0].at (dl + n - 1 - i) - l); r += q * (dry[1].at (dl + n - 1 - i) - r); if (byp >= 1 && rb.d == 0) { l = dry[0].at (dl + n - 1 - i); r = dry[1].at (dl + n - 1 - i); } }
            if (! (std::abs (l) < 1.0e6f)) l = 0; if (! (std::abs (r) < 1.0e6f)) r = 0;
            pkO = std::max (pkO, std::max (std::abs (l), std::abs (r))); L[i] = l; R[i] = r;
        }
    }
};
}
