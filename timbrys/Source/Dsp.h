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
            float s = 0; for (int i = 0; i < W; ++i) { const float q = x[i] - x[i + t]; s += q * q; }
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
    float oldDelay = 0; int fade = 0, fadeLen = 1; Ring r[2]; Pitch pitch; int target = -1;
    std::atomic<float> shownNote { -1 }, shownTarget { -1 };
    int latency() const { return (int) base; }
    void prepare (float s) { sr = s; base = std::round (s * latencyMs * 0.001f); for (auto& q : r) q.prepare ((int) (s * 0.08f)); pitch.prepare (s); reset(); }
    void reset() { delay = base; corr = 0; fade = 0; target = -1; for (auto& q : r) q.clear(); }
    static bool allowed (int note, int key, int scale)
    {
        static const int masks[] = { 0xFFF, 0xAB5, 0x5AD, 0x295, 0x4A9 }; // chromatique, majeur, mineur, penta majeure, penta mineure
        return (masks[scale] >> (((note - key) % 12 + 12) % 12)) & 1;
    }
    void process (float& l, float& rr, float amount, float speedMs, int key, int scale)
    {
        r[0].push (l); r[1].push (rr);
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
        delay += 1 - ratio;
        if (fade == 0 && std::abs (delay - base) > 0.52f * period && std::abs (ratio - 1) > 1.0e-5f)
        {
            oldDelay = delay; delay += delay > base ? -period : period;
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
    void prepare (float s) { sr = s; sc.set (Svf::hp, 90, 0.707f, 0, s); sc.reset(); e1 = e2 = gr = 0; setup (0, 0); }
    static float curve (float lv, float thr, float ratio, float knee)
    {
        const float o = lv - thr, s = 1 - 1 / ratio;
        if (o <= -knee * 0.5f) return 0;
        if (o >= knee * 0.5f) return o * s;
        const float q = o + knee * 0.5f; return s * q * q / (2 * knee);
    }
    float thr1 = 0, thr2 = 0, rat1 = 4, rat2 = 2, at1 = 0, rl1 = 0, at2 = 0, rl2 = 0, makeup = 0, amt = -1; int sty = -1;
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
        gr = e1 + e2;
        return db2g (makeup - gr);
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
        if (eh > 0.0005f) red = clamp ((g2db (eh / (ef + 1.0e-6f)) - (-3 - 14 * amt)) * 0.85f, 0, 4 + 12 * amt);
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
    Ring b[2]; Svf hp, lp, lhp, llp; Lfo wow; float t = -1, sr = 48000, slew = 0;
    void prepare (float s) { sr = s; for (auto& q : b) q.prepare ((int) (s * 4.2f)); hp.set (Svf::hp, 160, 0.707f, 0, s); lp.set (Svf::lp, 7500, 0.707f, 0, s); lhp.set (Svf::hp, 420, 0.8f, 0, s); llp.set (Svf::lp, 2900, 0.9f, 0, s); for (auto* f : { &hp, &lp, &lhp, &llp }) f->reset(); t = -1; slew = coef (120, s); }
    void run (float l, float r, float ms, float fb, float pp, float lofi, float& ol, float& orr)
    {
        const float want = clamp (ms * 0.001f * sr, 8, sr * 4.0f); if (t < 0) t = want; t += (want - t) * slew;
        const float d = t + (1 + wow.step (0.9f, sr)) * lofi * 0.0012f * sr;
        float y[2] = { b[0].lin (d), b[1].lin (d) };
        for (int c = 0; c < 2; ++c)
        {
            const float n = lp.run (hp.run (y[c], c), c), g = std::tanh (2.2f * llp.run (lhp.run (y[c], c), c)) * 0.55f;
            y[c] = n + lofi * (g - n);
        }
        ol = y[0]; orr = y[1]; const float mono = 0.5f * (l + r);
        b[0].push (l + pp * (mono * 1.4f - l) + fb * (y[0] + pp * (y[1] - y[0])));
        b[1].push (r * (1 - pp) + fb * (y[1] + pp * (y[0] - y[1])));
    }
};

struct Limiter // crête garantie : minimum glissant puis moyenne sur la même fenêtre
{
    int n = 72; Ring d[2]; std::vector<float> avg, mv; std::vector<int> mi; int head = 0, tail = 0, k = 0, ap = 0; double sum = 0; float rel = 1, rc = 0;
    void prepare (float s) { n = (int) (s * 0.0015f); for (auto& q : d) q.prepare (n + 4); avg.assign ((size_t) n, 1.0f); mv.assign ((size_t) n + 2, 1.0f); mi.assign ((size_t) n + 2, 0); head = tail = k = ap = 0; sum = n; rel = 1; rc = coef (60, s); }
    int latency() const { return n - 1; }
    void run (float& l, float& r, bool on)
    {
        constexpr float ceil = 0.891f; // -1 dB : marge pour l'encodage MP3 et le streaming
        const int cap = (int) mv.size();
        d[0].push (l); d[1].push (r);
        const float p = std::max (std::abs (l), std::abs (r)), g = on && p > ceil ? ceil / p : 1.0f;
        while (head != tail) { const int last = (tail + cap - 1) % cap; if (mv[(size_t) last] >= g) tail = last; else break; }
        mv[(size_t) tail] = g; mi[(size_t) tail] = k; tail = (tail + 1) % cap;
        while (k - mi[(size_t) head] >= n) head = (head + 1) % cap;
        k = (k + 1) & 0x3FFFFFFF; if (k == 0) { const float keep = mv[(size_t) head]; head = 0; tail = 1; mv[0] = keep; mi[0] = 0; }
        const float mn = mv[(size_t) head]; rel = std::min (mn, rel + (1 - rel) * rc);
        sum += rel - avg[(size_t) ap]; avg[(size_t) ap] = rel; ap = (ap + 1) % n;
        const float q = (float) (sum / n); l = d[0].at (n - 1) * q; r = d[1].at (n - 1) * q;
        if (on) { l = clamp (l, -ceil, ceil); r = clamp (r, -ceil, ceil); }
    }
};

//==============================================================================
struct Engine
{
    float sr = 48000; P::Values cur = P::defaults(); std::atomic<float> meterIn { 0 }, meterOut { 0 }, meterGr { 0 }, meterEss { 0 };
    Tuner tuner; Gate gate; Svf hpf, body, mud, pres, air; DeEss dees; Comp comp; Doubler dbl; VoiceGate vg; Leveler lev; Balance bal; Reverb rev, amb; Delay dly; Limiter lim;
    Ring cho[2], flg[2], lofR[2], dry[2]; Lfo choL, flgL, panL, lofL; float flgFb[2] {}, hold[2] {}, holdPh = 0; Svf fxF, ph1, ph2, toneHp, tiltLp;
    std::unique_ptr<juce::dsp::Oversampling<float>> os; int osLat = 0; float duck = 0, dA = 0, dR = 0, byp = 0, lvG = 1; bool first = true;

    void prepare (double s, int)
    {
        sr = (float) s; os = std::make_unique<juce::dsp::Oversampling<float>> (2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        os->initProcessing (32); osLat = juce::roundToInt (os->getLatencyInSamples());
        tuner.prepare (sr); gate.prepare (sr); dees.prepare (sr); comp.prepare (sr); dbl.prepare (sr); rev.prepare (sr); amb.prepare (sr); amb.setType (1); amb.setDecay (0.35f); vg.prepare (sr); lev.reset(); bal.prepare (sr); dly.prepare (sr); lim.prepare (sr);
        for (int c = 0; c < 2; ++c) { cho[c].prepare ((int) (sr * 0.05f)); flg[c].prepare ((int) (sr * 0.02f)); lofR[c].prepare ((int) (sr * 0.03f)); dry[c].prepare ((int) (sr * 0.1f)); flgFb[c] = hold[c] = 0; }
        for (auto* f : { &hpf, &body, &mud, &pres, &air, &fxF, &ph1, &ph2, &toneHp, &tiltLp }) f->reset();
        toneHp.set (Svf::hp, 3200, 0.707f, 0, sr * 4); dA = coef (8, sr); dR = coef (280, sr); duck = 0; first = true;
    }
    int latency (bool tuneOn) const { return osLat + lim.latency() + (tuneOn ? tuner.latency() : 0); }

    void process (float* L, float* R, int n, const P::Values& target, double bpm, bool bypassed)
    {
        float pkI = 0, pkO = 0, mGr = 0, mEs = 0;
        for (int o = 0; o < n; o += 32) chunk (L + o, R + o, std::min (32, n - o), target, bpm, bypassed, pkI, pkO, mGr, mEs);
        auto up = [] (std::atomic<float>& a, float v) { if (v > a.load()) a = v; };
        up (meterIn, pkI); up (meterOut, pkO); meterGr = mGr; meterEss = mEs;
    }

    void chunk (float* L, float* R, int n, const P::Values& t, double bpm, bool bypassed, float& pkI, float& pkO, float& mGr, float& mEs)
    {
        const float k = first ? 1.0f : 1 - std::exp (-(float) n / (0.015f * sr));
        for (size_t i = 0; i < P::count; ++i) if (P::info[i].type == 2) cur[i] = t[i]; else { cur[i] += (t[i] - cur[i]) * k; if (std::abs (t[i] - cur[i]) < 1.0e-5f) cur[i] = t[i]; }
        byp += ((bypassed ? 1.0f : 0.0f) - byp) * k; if (byp < 1.0e-4f) byp = 0; if (byp > 0.9999f) byp = 1; first = false;
        auto v = [this] (P::Id i) { return cur[(size_t) i]; };
        auto pc = [this] (P::Id i, P::Id on) { const float x = cur[(size_t) i] * 0.01f * cur[(size_t) on]; return x < 1.0e-4f ? 0.0f : x; };

        const float gi = db2g (v (P::in)), eqOn = v (P::eq_on), gateOn = v (P::gate_on), tn = v (P::tune_on);
        hpf.set (Svf::hp, 8 + (v (P::hpf) - 8) * eqOn, 0.707f, 0, sr);
        body.set (Svf::bell, v (P::body_f), 0.8f, v (P::body) * eqOn, sr); mud.set (Svf::bell, v (P::mud_f), 1.1f, v (P::mud) * eqOn, sr);
        pres.set (Svf::bell, v (P::pres_f), 0.8f, v (P::pres) * eqOn, sr); air.set (Svf::highShelf, v (P::air_f), 0.6f, v (P::air) * eqOn, sr);
        const float dAmt = pc (P::dees, P::dees_on), cAmt = pc (P::comp, P::comp_on), cMix = v (P::comp_mix) * 0.01f;
        comp.setup (cAmt, (int) t[P::comp_sty]);
        const int key = (int) t[P::tune_key], scl = (int) t[P::tune_scl]; const bool tuneLat = t[P::tune_on] > 0.5f;

        const float lvA = v (P::lvl) * 0.01f, blA = v (P::bal) * 0.01f * eqOn; const bool act = vg.active (n); const float sec = (float) n / sr;
        lev.step (vg.db(), act, sec); bal.step (act, sec, blA); const float lvG0 = lvG, lvG1 = db2g (lev.g * lvA); lvG = lvG1;
        const int dl = latency (tuneLat);
        for (int i = 0; i < n; ++i)
        {
            dry[0].push (L[i]); dry[1].push (R[i]);
            float l = L[i] * gi, r = R[i] * gi; pkI = std::max (pkI, std::max (std::abs (l), std::abs (r)));
            if (tn > 0.0f) { float a = l, b = r; tuner.process (a, b, v (P::tune_amt) * 0.01f, v (P::tune_spd), key, scl); l += tn * (a - l); r += tn * (b - r); }
            if (gateOn > 0) { const float g = 1 + gateOn * (gate.run (l, r, v (P::gate_thr)) - 1); l *= g; r *= g; }
            { const float m = 0.5f * (l + r); vg.push (m); bal.push (m); const float g = lvG0 + (lvG1 - lvG0) * (float) (i + 1) / (float) n; l = bal.run (l * g, 0); r = bal.run (r * g, 1); }
            l = air.run (pres.run (mud.run (body.run (hpf.run (l, 0), 0), 0), 0), 0); r = air.run (pres.run (mud.run (body.run (hpf.run (r, 1), 1), 1), 1), 1);
            if (cAmt > 0) { const float g = 1 + cMix * (comp.gain (l, r) - 1); l *= g; r *= g; }
            L[i] = l; R[i] = r;
        }
        mGr = cAmt > 0 ? comp.gr : 0;

        // Saturation, brillance et distorsion en suréchantillonnage x4 (dry et wet restent en phase)
        {
            float* ch[] = { L, R }; juce::dsp::AudioBlock<float> bl (ch, 2, (size_t) n); auto up = os->processSamplesUp (bl);
            const float drv = pc (P::drive, P::col_on), ton = pc (P::tone, P::col_on), ds = pc (P::dst, P::dst_on);
            if (drv > 0 || ton > 0 || ds > 0)
            {
                const float g = 1 + 7 * drv, bias = 0.18f * drv, dc = std::tanh (bias), nrm = 1 / std::pow (g, 0.62f), mx = std::min (1.0f, drv * 1.6f), dg = 3 + 45 * ds * ds, dn = 0.42f / std::pow (dg, 0.26f);
                for (int c = 0; c < 2; ++c)
                {
                    float* x = up.getChannelPointer ((size_t) c);
                    for (int i = 0; i < n * 4; ++i)
                    {
                        float s = x[i];
                        if (ton > 0) { const float h = toneHp.run (s, c); s += ton * (0.45f * h + 0.35f * std::tanh (6 * h + 0.3f) - 0.35f * 0.29131f); }
                        if (drv > 0) s += mx * ((std::tanh (g * s + bias) - dc) * nrm - s);
                        if (ds > 0) { const float q = dg * s; s += std::min (1.0f, ds * 2.5f) * (dn * q / (1 + std::abs (q)) * 1.2f - s); }
                        x[i] = s;
                    }
                }
            }
            os->processSamplesDown (bl);
        }
        // Dé-esseur après la compression et la brillance, sinon elles remontent les sifflantes
        if (dAmt > 0) for (int i = 0; i < n; ++i) dees.process (L[i], R[i], dAmt);
        mEs = dAmt > 0 ? dees.g : 0;

        const float flOn = v (P::flt_on), fl = v (P::flt), pn = pc (P::pan, P::pan_on), ph = pc (P::phn, P::phn_on), fg = pc (P::flg, P::flg_on), lf = pc (P::lof, P::lof_on);
        const float ch = pc (P::chorus, P::col_on), db = pc (P::dbl, P::col_on);
        if (fl < 0) fxF.set (Svf::lp, 18000 * std::pow (150.0f / 18000, -fl * 0.01f), 1.1f, 0, sr); else fxF.set (Svf::hp, 25 * std::pow (4000.0f / 25, fl * 0.01f), 1.1f, 0, sr);
        ph1.set (Svf::hp, 420, 0.9f, 0, sr); ph2.set (Svf::lp, 3100, 0.9f, 0, sr);
        const float beat = (float) (bpm > 20 ? bpm : 120) / 60.0f, holdN = std::max (1.0f, sr / (24000 * std::pow (0.16f, lf))), bits = std::exp2 (13 - 7 * lf);
        const float rv = pc (P::rev, P::rev_on), dv = pc (P::dly, P::dly_on); rev.pending = (int) t[P::rev_typ]; rev.setDecay (v (P::rev_dec));
        const float ms = t[P::dly_sync] > 0.5f ? 1000 * P::divBeats[(int) t[P::dly_div]] / beat : v (P::dly_ms);
        const float wid = v (P::rev_wid) * 0.01f, go = db2g (v (P::out)), rd = v (P::rev_duck) * 0.01f, dd = v (P::dly_duck) * 0.01f; const bool lon = t[P::lim_on] > 0.5f;
        const float am = v (P::amb) * 0.01f; const float wet = dv * dv * 1.1f, wrv = rv * rv * 1.3f;

        for (int i = 0; i < n; ++i)
        {
            float x[2] = { L[i], R[i] };
            if (lf > 0)
            {
                const float wob = (1.1f + lofL.step (0.7f, sr)) * 0.0011f * sr * lf + 1; holdPh += 1; const bool take = holdPh >= holdN; if (take) holdPh -= holdN;
                for (int c = 0; c < 2; ++c) { lofR[c].push (x[c]); if (take) hold[c] = std::round (lofR[c].lin (wob) * bits) / bits; x[c] += std::min (1.0f, lf * 4) * (hold[c] - x[c]); }
            }
            if (ph > 0) for (int c = 0; c < 2; ++c) { const float q = std::tanh (3 * ph2.run (ph1.run (x[c], c), c)) * 0.6f; x[c] += ph * (q - x[c]); }
            if (flOn > 0) for (int c = 0; c < 2; ++c) x[c] += flOn * (fxF.run (x[c], c) - x[c]);
            if (fg > 0)
            {
                const float a = flgL.step (0.25f, sr);
                for (int c = 0; c < 2; ++c) { flg[c].push (x[c] + 0.65f * fg * flgFb[c]); flgFb[c] = flg[c].lin ((0.0032f + 0.0026f * (c ? -a : a) * 0.95f) * sr); x[c] = x[c] * (1 - 0.25f * fg) + 0.7f * fg * flgFb[c]; }
            }
            if (ch > 0)
            {
                const float a = choL.step (0.6f, sr); const float b = std::cos (2 * pi * choL.ph);
                for (int c = 0; c < 2; ++c) cho[c].push (x[c]);
                x[0] = x[0] * (1 - 0.2f * ch) + 0.6f * ch * cho[0].lin ((0.012f + 0.0028f * a) * sr); x[1] = x[1] * (1 - 0.2f * ch) + 0.6f * ch * cho[1].lin ((0.0145f + 0.0028f * b) * sr);
            }
            if (db > 0) { float a, b; dbl.run (0.5f * (x[0] + x[1]), a, b); x[0] += 0.75f * db * a; x[1] += 0.75f * db * b; }
            if (pn > 0) { const float a = panL.step (beat * 0.5f, sr) * pn, q = (a + 1) * pi * 0.25f; x[0] *= std::cos (q) * 1.41421f; x[1] *= std::sin (q) * 1.41421f; }

            const float loud = std::min (1.0f, std::max (std::abs (x[0]), std::abs (x[1])) * 6); duck += (loud - duck) * (loud > duck ? dA : dR);
            float a = 0, b = 0, dl0 = 0, dr0 = 0;
            dly.run (x[0] * std::min (1.0f, dv * 20), x[1] * std::min (1.0f, dv * 20), ms, v (P::dly_fb) * 0.01f, v (P::dly_pp), v (P::dly_lofi), dl0, dr0);
            const float kd = wet * (1 - 0.9f * dd * duck); dl0 *= kd; dr0 *= kd;
            rev.run ((x[0] + 0.35f * dl0) * std::min (1.0f, rv * 20), (x[1] + 0.35f * dr0) * std::min (1.0f, rv * 20), v (P::rev_pre), a, b);
            const float m = 0.5f * (a + b), sd = 0.5f * (a - b) * wid, kr = wrv * (1 - 0.85f * rd * duck);
            if (am > 0) { float p, q; amb.run (x[0], x[1], 4, p, q); dl0 += am * am * 1.5f * p; dr0 += am * am * 1.5f * q; }
            float l = (x[0] + dl0 + (m + sd) * kr) * go, r = (x[1] + dr0 + (m - sd) * kr) * go;
            lim.run (l, r, lon);
            if (byp > 0) { l += byp * (dry[0].at (dl + n - 1 - i) - l); r += byp * (dry[1].at (dl + n - 1 - i) - r); }
            if (! (std::abs (l) < 1.0e6f)) l = 0; if (! (std::abs (r) < 1.0e6f)) r = 0;
            pkO = std::max (pkO, std::max (std::abs (l), std::abs (r))); L[i] = l; R[i] = r;
        }
    }
};
}
