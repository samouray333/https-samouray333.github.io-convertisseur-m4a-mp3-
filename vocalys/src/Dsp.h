// Briques de traitement du son. Aucune dépendance à JUCE : testable seul.
#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

namespace vq
{
constexpr double kPi = 3.14159265358979323846;
inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g)  { return 20.0f * std::log10 (std::max (g, 1.0e-7f)); }
inline float coef (float ms, double sr) { return ms <= 0.0f ? 0.0f : (float) std::exp (-1.0 / (0.001 * ms * sr)); }

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1[2] {}, z2[2] {};
    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    float run (int ch, float x)
    {
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return (float) y;
    }
    void set (double B0, double B1, double B2, double A0, double A1, double A2)
    { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }

    static double w (double f, double sr) { return 2.0 * kPi * std::min (f, sr * 0.45) / sr; }
    void lowpass (double f, double sr, double q = 0.7071)
    { const double o = w (f, sr), c = std::cos (o), a = std::sin (o) / (2 * q); set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a); }
    void highpass (double f, double sr, double q = 0.7071)
    { const double o = w (f, sr), c = std::cos (o), a = std::sin (o) / (2 * q); set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a); }
    void peak (double f, double sr, double q, double db)
    { const double A = std::pow (10.0, db / 40), o = w (f, sr), c = std::cos (o), a = std::sin (o) / (2 * q); set (1 + a * A, -2 * c, 1 - a * A, 1 + a / A, -2 * c, 1 - a / A); }
    void shelf (bool high, double f, double sr, double db)
    {
        const double A = std::pow (10.0, db / 40), o = w (f, sr), c = std::cos (o) * (high ? -1 : 1);
        const double k = 2 * std::sqrt (A) * std::sin (o) * 0.7071, s = high ? -1 : 1;
        set (A * ((A + 1) - (A - 1) * c + k), s * 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - k),
             (A + 1) + (A - 1) * c + k, s * -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - k);
    }
};

// Mémoire circulaire avec lecture entre deux échantillons
struct Line
{
    std::vector<float> d; int mask = 0; long long pos = 0;
    void prepare (int n) { int s = 16; while (s < n + 8) s *= 2; d.assign ((size_t) s, 0.0f); mask = s - 1; pos = 0; }
    void clear() { std::fill (d.begin(), d.end(), 0.0f); }
    void push (float x) { d[(size_t) (pos++ & mask)] = x; }
    float at (long long i) const { return d[(size_t) (i & mask)]; }
    float atFrac (double p) const
    {
        const long long i = (long long) std::floor (p); const float f = (float) (p - (double) i);
        if (f == 0.0f) return at (i);
        const float a = at (i - 1), b = at (i), c = at (i + 1), e = at (i + 2);
        return b + 0.5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a)));
    }
    float back (int n) const { return at (pos - 1 - n); }                        // 0 = dernier entré
    float backFrac (double n) const { return atFrac ((double) (pos - 1) - n); }  // n >= 2
};

inline void fft (std::vector<std::complex<float>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2 * kPi / (double) len;
        const std::complex<double> wl (std::cos (ang), std::sin (ang)); std::complex<double> w (1);
        for (size_t k = 0; k < len / 2; ++k, w *= wl)
        {
            const std::complex<float> wf (w);
            for (size_t i = k; i < n; i += len) { const auto u = a[i], v = a[i + len / 2] * wf; a[i] = u + v; a[i + len / 2] = u - v; }
        }
    }
}

// ---------------------------------------------------------------- Hauteur (YIN)
class PitchDetector
{
public:
    void prepare (double sr, double fmin)
    {
        dec = std::max (1, (int) std::lround (sr / 24000.0)); rate = sr / dec;
        lp.lowpass (std::min (4000.0, rate * 0.4), sr); lp.reset();
        maxLag = (int) std::ceil (rate / fmin) + 2; minLag = (int) (rate / 900.0); win = maxLag + maxLag / 4;
        buf.prepare (win + maxLag + 4); diff.assign ((size_t) maxLag + 2, 0.0f); hop = (int) (rate * 0.005);
        cnt = hopCnt = 0; freq = 0;
    }
    // Renvoie vrai quand une nouvelle mesure est prête
    bool push (float x)
    {
        const float y = lp.run (0, x);
        if (++cnt < dec) return false;
        cnt = 0; buf.push (y);
        if (++hopCnt < hop) return false;
        hopCnt = 0; analyse(); return true;
    }
    float freq = 0;   // 0 = pas de note
private:
    void analyse()
    {
        const long long base = buf.pos - win - maxLag;
        float e = 0; for (int i = 0; i < win; ++i) { const float v = buf.at (base + maxLag + i); e += v * v; }
        if (e / (float) win < 1.0e-7f) { freq = 0; return; }
        float run = 0; int best = -1; float bestV = 1; bool found = false;
        for (int lag = 1; lag <= maxLag; ++lag)
        {
            float s = 0;
            for (int i = 0; i < win; ++i) { const float v = buf.at (base + maxLag + i) - buf.at (base + maxLag + i - lag); s += v * v; }
            run += s; const float c = run > 0 ? s * (float) lag / run : 1.0f; diff[(size_t) lag] = c;
            if (lag < minLag) continue;
            if (c < 0.15f && ! found) { found = true; best = lag; bestV = c; }
            else if (found) { if (c < bestV) { best = lag; bestV = c; } else break; }
        }
        if (! found || best >= maxLag) { freq = 0; return; }
        const float a = diff[(size_t) best - 1], b = diff[(size_t) best], c = diff[(size_t) best + 1], den = a - 2 * b + c;
        const float off = std::abs (den) > 1.0e-9f ? std::clamp (0.5f * (a - c) / den, -0.5f, 0.5f) : 0.0f;
        freq = (float) (rate / (best + off));
    }
    Biquad lp; Line buf; std::vector<float> diff; double rate = 24000; int dec = 2, maxLag = 0, minLag = 0, win = 0, hop = 0, cnt = 0, hopCnt = 0;
};

// ---------------------------------------------------------------- Autotune
// On enchaîne des périodes de la voix en fondu, plus ou moins serrées : la note
// change mais le timbre (les formants) reste en place.
class Tuner
{
public:
    void prepare (double s, bool live)
    {
        sr = s; const double fmin = live ? 120.0 : 75.0; tMax = sr / fmin; lat = (int) std::ceil (1.6 * tMax);
        det.prepare (sr, fmin); for (auto& l : in) l.prepare ((int) (lat + 4 * tMax));
        segStart = 0; segLen = idle(); m0 = -lat; m1 = segLen - lat; corr = 0; note = -1; detected = 0; eIn = eOut = 0; gain = 1; eK = 1 - coef (25, sr);
    }
    int latency() const { return lat; }
    void setKey (int k, int sc) { key = k; scale = sc; }
    void set (float a, float ms, float sh) { amt = a; speed = std::exp (-0.005f / std::max (0.0005f, ms * 0.001f)); shift = sh; }
    float detected = 0, target = 0;   // en numéro de note, 0 = rien

    void run (float& l, float& r)
    {
        const long long n = in[0].pos; in[0].push (l); in[1].push (r);
        if (det.push (0.5f * (l + r))) update();
        if ((double) n >= segStart + segLen) next (n);
        const double u = std::max (0.0, (double) n - segStart);
        const float w = (float) (0.5 - 0.5 * std::cos (kPi * std::min (1.0, u / segLen)));
        const double pa = m0 + u, pb = m1 - (segLen - u);
        l = (1 - w) * in[0].atFrac (pa) + w * in[0].atFrac (pb);
        r = (1 - w) * in[1].atFrac (pa) + w * in[1].atFrac (pb);
        // Transposer change un peu le volume : on le recale sur celui de l'entrée
        const float a = in[0].at (n - lat), b = in[1].at (n - lat);
        eIn += (a * a + b * b - eIn) * eK; eOut += (l * l + r * r - eOut) * eK;
        const float want = shift != 0 && detected > 0 ? std::clamp (std::sqrt ((eIn + 1.0e-9f) / (eOut + 1.0e-9f)), 0.7f, 2.0f) : 1.0f;
        gain += (want - gain) * eK; l *= gain; r *= gain;
    }
    static bool inScale (int pc, int key, int scale)
    {
        if (scale == 2) return true;
        static constexpr int maj = 0b101010110101, min = 0b010110101101;
        return ((scale == 0 ? maj : min) >> (((pc - key) % 12 + 12) % 12)) & 1;
    }
private:
    double idle() const { return std::floor (sr * 0.006); }
    void update()
    {
        if (det.freq <= 0) { detected = 0; note = -1; corr *= 0.7f; return; }
        const float m = 69.0f + 12.0f * std::log2 (det.freq / 440.0f); 
        int best = -1; float bd = 99;
        for (int c = (int) m - 3; c <= (int) m + 4; ++c)
        {
            if (! inScale (c % 12, key, scale)) continue;
            float d = std::abs (m - (float) c); if (c == note) d -= 0.15f;   // évite de sauter entre deux notes
            if (d < bd) { bd = d; best = c; }
        }
        const float need = (float) best - m;
        if (note < 0) corr = need * (1 - speed); else corr = need + (corr - need) * speed;
        note = best; detected = m; target = (float) best;
    }
    void next (long long n)
    {
        const double s = segStart + segLen; m0 = m1; segStart = s;
        if (detected <= 0) { segLen = idle(); m1 = s + segLen - lat; return; }
        const double T = std::min (tMax, sr / det.freq);
        const double ratio = std::pow (2.0, (corr * amt + shift) / 12.0);
        segLen = std::clamp (T / ratio, 16.0, (double) lat);
        const double ideal = s + segLen - lat; const double j = std::round ((ideal - m0) / T);
        m1 = m0 + j * T;
        if (j != 0) m1 += align (m0, m1, T, n);
        while (m1 > ideal + 0.6 * T) m1 -= T;
    }
    double align (double a, double b, double T, long long n) const
    {
        const int span = std::max (1, (int) (T * 0.05)); if (b + span + 3 > (double) n) return 0;
        const long long ia = (long long) std::floor (a); const double base = b - (a - (double) ia);
        const long long ib = (long long) std::floor (base); const int len = (int) T;
        float bestC = -1; int bd = 0;
        float cs[3] {}; float prev = 0; bool take = false;
        for (int d = -span - 1; d <= span + 1; ++d)
        {
            float xy = 0, yy = 1.0e-9f;
            for (int u = 0; u < len; u += 2) { const float x = in[0].at (ia - u) + in[1].at (ia - u), y = in[0].at (ib + d - u) + in[1].at (ib + d - u); xy += x * y; yy += y * y; }
            const float c = xy / std::sqrt (yy);
            if (take) { cs[2] = c; take = false; }
            if (c > bestC && d >= -span && d <= span) { bestC = c; bd = d; cs[0] = prev; cs[1] = c; take = true; }
            prev = c;
        }
        const float den = cs[0] - 2 * cs[1] + cs[2];
        const double off = den < -1.0e-9f ? std::clamp (0.5 * (cs[0] - cs[2]) / den, -0.5, 0.5) : 0.0;
        return (double) ib + bd + off - base;
    }
    PitchDetector det; Line in[2]; double sr = 48000, tMax = 640, segStart = 0, segLen = 288, m0 = 0, m1 = 0;
    int lat = 0, key = 0, scale = 0, note = -1; float amt = 1, speed = 0, shift = 0, corr = 0, eIn = 0, eOut = 0, gain = 1, eK = 0;
};

// ---------------------------------------------------------------- Tonalité
class KeyDetector
{
public:
    static constexpr int N = 8192;
    void prepare (double s) { sr = s; dec = std::max (1, (int) std::lround (sr / 24000.0)); lp.lowpass (5000, sr); buf.prepare (N); work.resize (N); reset(); }
    void reset() { std::fill (chroma, chroma + 12, 0.0f); key = -1; frames = cnt = hop = 0; lp.reset(); buf.clear(); }
    int key = -1, scale = 1;            // -1 = pas encore trouvée
    float progress() const { return std::min (1.0f, (float) frames / 24.0f); }
    void push (float x)
    {
        const float y = lp.run (0, x); if (++cnt < dec) return; cnt = 0; buf.push (y);
        if (++hop < N / 2) return; hop = 0; analyse();
    }
private:
    void analyse()
    {
        float e = 0;
        for (int i = 0; i < N; ++i)
        { const float v = buf.at (buf.pos - N + i); e += v * v; work[(size_t) i] = v * (float) (0.5 - 0.5 * std::cos (2 * kPi * i / N)); }
        if (e / N < 1.0e-6f) return;
        fft (work);
        const double hz = sr / dec / N; float c[12] {}, sum = 0;
        for (int i = (int) (100 / hz); i < (int) (2000 / hz); ++i)
        {
            const float m = std::abs (work[(size_t) i]);
            if (m <= std::abs (work[(size_t) i - 1]) || m < std::abs (work[(size_t) i + 1])) continue;   // pics seulement
            const double p = 69 + 12 * std::log2 (i * hz / 440.0); const int pc = ((int) std::lround (p) % 12 + 12) % 12;
            const float v = std::sqrt (m); c[pc] += v; sum += v;
        }
        if (sum <= 0) return;
        for (int i = 0; i < 12; ++i) chroma[i] = chroma[i] * 0.985f + c[i] / sum;
        if (++frames < 24) return;
        static constexpr float maj[12] = { 6.35f,2.23f,3.48f,2.33f,4.38f,4.09f,2.52f,5.19f,2.39f,3.66f,2.29f,2.88f };
        static constexpr float min[12] = { 6.33f,2.68f,3.52f,5.38f,2.60f,3.53f,2.54f,4.75f,3.98f,2.69f,3.34f,3.17f };
        float best = -2, cur = -2; int bk = 0, bs = 0;
        for (int s = 0; s < 2; ++s) for (int k = 0; k < 12; ++k)
        {
            const float v = corr (s == 0 ? maj : min, k);
            if (v > best) { best = v; bk = k; bs = s; }
            if (k == key && s == scale) cur = v;
        }
        if (key < 0 || best > cur + 0.04f) { key = bk; scale = bs; }
    }
    float corr (const float* p, int k) const
    {
        float mx = 0, my = 0; for (int i = 0; i < 12; ++i) { mx += p[i] / 12; my += chroma[i] / 12; }
        float xy = 0, xx = 0, yy = 1.0e-9f;
        for (int i = 0; i < 12; ++i) { const float a = p[i] - mx, b = chroma[(i + k) % 12] - my; xy += a * b; xx += a * a; yy += b * b; }
        return xy / std::sqrt (xx * yy);
    }
    Biquad lp; Line buf; std::vector<std::complex<float>> work; float chroma[12] {}; double sr = 48000; int dec = 2, cnt = 0, hop = 0, frames = 0;
};

// ---------------------------------------------------------------- Reverb (réseau de 8 lignes)
class Fdn
{
public:
    void prepare (double s)
    {
        sr = s; static constexpr double ms[8] = { 31.7, 37.1, 41.9, 47.3, 53.9, 59.3, 67.7, 73.1 };
        static constexpr double ap[4] = { 5.3, 7.9, 11.7, 3.1 };
        for (int i = 0; i < 8; ++i) { len[i] = (int) (ms[i] * 0.001 * sr); line[i].prepare (len[i] + 64); lp[i] = 0; }
        for (int i = 0; i < 4; ++i) { al[i] = (int) (ap[i] * 0.001 * sr); diff[i].prepare (al[i] + 4); }
        pre.prepare ((int) (0.16 * sr)); hp.highpass (180, sr); hp.reset(); phase = 0;
    }
    void set (float decay, float preMs, float tone)
    {
        for (int i = 0; i < 8; ++i) fb[i] = std::pow (10.0f, (float) (-3.0 * len[i] / sr / decay));
        damp = (float) std::exp (-2 * kPi * std::min ((double) tone, sr * 0.45) / sr); preN = (int) (preMs * 0.001 * sr);
    }
    void run (float l, float r, float& ol, float& orr)
    {
        pre.push (hp.run (0, 0.5f * (l + r))); float x = pre.back (preN);
        for (int i = 0; i < 4; ++i) { const float d = diff[i].back (al[i] - 1), v = x - 0.62f * d; diff[i].push (v); x = d + 0.62f * v; }
        float o[8], sum = 0; phase += 0.6 / sr; if (phase >= 1) phase -= 1;
        for (int i = 0; i < 8; ++i)
        {
            const double mod = i < 2 ? 6.0 + 5.0 * std::sin (2 * kPi * (phase + i * 0.5)) : 0.0;
            const float d = i < 2 ? line[i].backFrac (len[i] - 1 + mod) : line[i].back (len[i] - 1);
            lp[i] = d + damp * (lp[i] - d); o[i] = lp[i] * fb[i]; sum += o[i];
        }
        for (int i = 0; i < 8; ++i) line[i].push (o[i] - 0.25f * sum + ((i & 2) ? -x : x) * 0.35f);
        ol = o[0] - o[2] + o[4] - o[6]; orr = o[1] - o[3] + o[5] - o[7];
    }
private:
    Line line[8], diff[4], pre; Biquad hp; int len[8] {}, al[4] {}, preN = 0; float lp[8] {}, fb[8] {}, damp = 0; double sr = 48000, phase = 0;
};
}
