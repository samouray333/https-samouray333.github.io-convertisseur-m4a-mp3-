// Tests du cœur DSP, sans JUCE. Code de sortie 0 = tout est bon.
#include "../Source/DynamicNotchEngine.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <random>
#include <string>
#include <vector>

using Core = DynamicNotchCore;
using Buf = std::vector<float>;
static int failures = 0;

static void check (bool ok, const std::string& what)
{
    std::printf ("[%s] %s\n", ok ? "OK" : "ECHEC", what.c_str());
    if (! ok) ++failures;
}
static std::string num (double v) { char b[40]; std::snprintf (b, sizeof b, "%.3f", v); return b; }

static Buf sine (double f, double sr, int n, double a = 0.25)
{
    Buf b ((size_t) n);
    for (int i = 0; i < n; ++i) b[(size_t) i] = (float) (a * std::sin (2.0 * 3.14159265358979 * f * i / sr));
    return b;
}
static Buf noise (int n, unsigned seed = 1, double a = 0.1)
{
    std::mt19937 r (seed); std::normal_distribution<double> d (0, a);
    Buf b ((size_t) n); for (auto& v : b) v = (float) d (r); return b;
}
static Buf run (const Core::Params& p, const Buf& in, double sr, int block = 512)
{
    static Core c;
    c.setParams (p); c.prepare (sr, block, 1);
    Buf out (in.size());
    for (size_t pos = 0; pos < in.size(); pos += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, in.size() - pos);
        const float* i[] = { in.data() + pos }; float* o[] = { out.data() + pos };
        c.process (i, o, n);
    }
    return out;
}
// Niveau de f (dB) sur la seconde moitié du signal, par corrélation.
static double level (const Buf& b, double f, double sr)
{
    double re = 0, im = 0; const size_t h = b.size() / 2;
    for (size_t i = h; i < b.size(); ++i)
    { const double w = 2.0 * 3.14159265358979 * f * (double) i / sr; re += b[i] * std::cos (w); im += b[i] * std::sin (w); }
    return 20.0 * std::log10 (2.0 * std::sqrt (re * re + im * im) / (double) h + 1e-12);
}
static double rmsDb (const Buf& b)
{
    double e = 0; const size_t h = b.size() / 2;
    for (size_t i = h; i < b.size(); ++i) e += (double) b[i] * b[i];
    return 10.0 * std::log10 (e / (double) h + 1e-18);
}

int main()
{
    for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
    {
        Core::Params p; p.maxReductionDb = 6;
        const auto in = sine (9600, sr, (int) sr);
        const double d = level (run (p, in, sr), 9600, sr) - level (in, 9600, sr);
        check (std::abs (d + 6.0) < 0.1, "sinus sur une bande, " + num (sr) + " Hz : " + num (d) + " dB (attendu -6)");
    }
    {
        const auto in = sine (5500, 48000, 48000);
        const double d = level (run ({}, in, 48000), 5500, 48000) - level (in, 5500, 48000);
        check (std::abs (d) < 0.05, "sinus entre deux bandes (5500 Hz) : " + num (d) + " dB");
    }
    {
        Core c; Core::Params p; p.mode = 1; c.setParams (p); c.prepare (48000, 512, 2);
        check (c.getNumBands() == 65 && c.getBandFrequency (64) == 15800.0f, "peigne par defaut : 65 bandes, jusqu'a 15800 Hz");
        p.fmin = 1000; p.fmax = 20000; p.step = 100; c.setParams (p);
        check (c.getNumBands() == 191, "peigne maximal : " + std::to_string (c.getNumBands()) + " bandes");
        c.prepare (22050, 512, 2);
        check (c.getBandFrequency (c.getNumBands() - 1) < 11025, "aucune bande au-dela de Nyquist a 22,05 kHz");
    }
    {
        // Bandes très serrées : le plafond doit tenir au centre d'une bande.
        Core::Params p; p.mode = 1; p.step = 100; p.fmax = 20000; p.qNarrow = 50; p.maxReductionDb = 12; p.thresholdDb = -20;
        const auto in = sine (15800, 48000, 48000);
        const double d = level (run (p, in, 48000), 15800, 48000) - level (in, 15800, 48000);
        check (d > -12.5 && d < -10, "bandes chevauchantes, plafond 12 dB : " + num (d) + " dB");
    }
    {
        const auto in = noise (480000);
        const double d = rmsDb (run ({}, in, 48000)) - rmsDb (in);
        check (std::abs (d) < 0.1, "bruit blanc, reglages par defaut : niveau global " + num (d) + " dB");
    }
    {
        Core::Params p; p.enabled = false; p.outputGainDb = -6;
        const auto in = noise (20000);
        check (run (p, in, 48000) == in, "desactive : copie bit a bit");
        p.enabled = true; p.outputGainDb = 0; p.maxReductionDb = 0;
        check (run (p, in, 48000) == in, "reduction max 0 dB : copie bit a bit");
    }
    {
        Core::Params p; p.mode = 1;
        const auto in = noise (30000);
        check (run (p, in, 48000, 1) == run (p, in, 48000, 512) && run (p, in, 48000, 333) == run (p, in, 48000, 4096),
               "resultat identique quelle que soit la taille de bloc");
    }
    for (double sr : { 44100.0, 96000.0, 192000.0 })
    {
        // Mode auto : trois pics hors des bandes fixes, noyés dans du bruit.
        Core::Params p; p.mode = 2; p.maxReductionDb = 6; p.thresholdDb = 3;
        auto in = noise ((int) sr * 4, 9, 0.05); const double f[] = { 3517.3, 5341.7, 11234.5 };
        for (double q : f) { const auto s = sine (q, sr, (int) in.size(), 0.03); for (size_t i = 0; i < in.size(); ++i) in[i] += s[i]; }
        const auto out = run (p, in, sr); std::string t; bool ok = true;
        for (double q : f) { const double d = level (out, q, sr) - level (in, q, sr); ok = ok && std::abs (d + 6) < 0.6; t += num (d) + " "; }
        check (ok, "auto, " + num (sr) + " Hz : 3 pics trouves, " + t + "dB (attendu -6)");
        check (run (p, in, sr, 1) == out && run (p, in, sr, 777) == out, "auto : resultat independant de la taille de bloc");
    }
    {
        // Du bruit seul ne doit presque rien déclencher, et un pic qui s'arrête doit libérer sa bande.
        auto used = [] (const Core& c) { int n = 0; for (int i = 0; i < c.getNumBands(); ++i) n += c.getBandFrequency (i) > 0; return n; };
        Core c; Core::Params p; p.mode = 2; c.setParams (p); c.prepare (48000, 480, 1);
        auto feed = [&] (Buf b) { int worst = 0; for (size_t i = 0; i + 480 <= b.size(); i += 480) { float* io[] = { &b[i] }; c.process (io, io, 480); worst = std::max (worst, used (c)); } return worst; };
        const int inNoise = feed (noise (48000 * 20, 11));
        check (inNoise <= 1, "auto, 20 s de bruit blanc : " + std::to_string (inNoise) + " bande(s) au pire");
        auto tone = noise (96000, 12, 0.01); const auto s = sine (7123, 48000, 96000, 0.1); for (size_t i = 0; i < tone.size(); ++i) tone[i] += s[i];
        feed (tone); const int during = used (c); feed (noise (48000 * 6, 13, 0.01));
        check (during >= 1 && used (c) == 0, "auto : bande prise pendant le pic (" + std::to_string (during) + "), liberee ensuite (" + std::to_string (used (c)) + ")");
    }
    {
        // Bandes manuelles : chacune son plafond, et déplacement en cours de route sans clic.
        Core::Params p; p.mode = Core::modeManual; p.thresholdDb = 3; p.manualHz[0] = 5317; p.manualMaxDb[0] = 6; p.manualHz[7] = 2100; p.manualMaxDb[7] = 9;
        auto in = noise (96000, 21, 0.02); const double f[] = { 5317, 2100, 9600 };
        for (double q : f) { const auto s = sine (q, 48000, 96000, 0.05); for (size_t i = 0; i < in.size(); ++i) in[i] += s[i]; }
        const auto out = run (p, in, 48000);
        const double a = level (out, 5317, 48000) - level (in, 5317, 48000), b = level (out, 2100, 48000) - level (in, 2100, 48000), c = level (out, 9600, 48000) - level (in, 9600, 48000);
        check (std::abs (a + 6) < 0.3 && std::abs (b + 9) < 0.3 && std::abs (c) < 0.05, "manuel : " + num (a) + ", " + num (b) + " et " + num (c) + " dB (attendu -6, -9, 0)");
        auto solo = p; solo.soloBand = 0; const auto alone = run (solo, in, 48000);
        check (std::abs (level (alone, 5317, 48000) - level (in, 5317, 48000)) < 0.1 && level (alone, 9600, 48000) < level (in, 9600, 48000) - 35,
               "ecoute d'une seule bande : la bande passe, le reste est coupe");
    }
    {
        // Patience : une note de 1 s est épargnée, un sifflement continu est traité.
        Core::Params p; p.mode = Core::modeAuto; p.thresholdDb = 3; p.maxReductionDb = 6; p.patienceSec = 2;
        auto in = noise (48000 * 6, 31, 0.01); const auto s = sine (6100, 48000, 48000 * 6, 0.05), note = sine (8300, 48000, 48000, 0.05);
        for (size_t i = 0; i < in.size(); ++i) in[i] += s[i];
        for (size_t i = 0; i < note.size(); ++i) in[i + 48000 * 4] += note[i];
        const auto out = run (p, in, 48000);
        const auto part = [] (const Buf& b, int a, int e) { return Buf (b.begin() + a, b.begin() + e); };
        const double whistle = level (part (out, 192000, 288000), 6100, 48000) - level (part (in, 192000, 288000), 6100, 48000);
        const double kept = level (part (out, 192000, 240000), 8300, 48000) - level (part (in, 192000, 240000), 8300, 48000);
        check (std::abs (whistle + 6) < 0.3 && std::abs (kept) < 0.1, "patience 2 s : sifflement " + num (whistle) + " dB, note de 1 s " + num (kept) + " dB");
    }
    {
        auto engine = [] (const Core::Params& p, const Buf& in, int block) {
            DynamicNotchEngine e; e.setParams (p); e.prepare (48000, 1); Buf out (in.size());
            for (size_t pos = 0; pos < in.size(); pos += (size_t) block) { const float* i[] = { &in[pos] }; float* o[] = { &out[pos] }; e.process (i, o, (int) std::min ((size_t) block, in.size() - pos)); }
            return out; };
        const auto in = noise (96000, 41); Core::Params p; p.maxReductionDb = 0;
        check (engine (p, in, 512) == in, "moteur : lissage a 0 et reduction a 0, copie bit a bit");
        p.smoothDb = 6; auto out = engine (p, in, 512);
        check (std::abs (rmsDb (out) - rmsDb (in)) < 0.5 && out == engine (p, in, 100), "lissage : bruit neutre change de " + num (rmsDb (out) - rmsDb (in)) + " dB");

        // Bosse large de +12 dB (Q = 5) à 3 kHz.
        Buf bump = in; const double w = 2 * 3.14159265358979 * 3000 / 48000, A = std::pow (10.0, 12 / 40.0), al = std::sin (w) / 10; double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        for (auto& v : bump) { const double x = v, y = ((1 + al * A) * x - 2 * std::cos (w) * x1 + (1 - al * A) * x2 + 2 * std::cos (w) * y1 - (1 - al / A) * y2) / (1 + al / A); x2 = x1; x1 = x; y2 = y1; y1 = y; v = (float) y; }
        auto around = [] (const Buf& b, double f) { Core::Params q; q.mode = Core::modeManual; q.qNarrow = 6; q.manualHz[0] = (float) f; q.soloBand = 0; return rmsDb (run (q, b, 48000)); };
        out = engine (p, bump, 512); const double d = around (out, 3000) - around (bump, 3000), far = around (out, 9000) - around (bump, 9000);
        check (d < -2.5 && d > -6.5 && std::abs (far) < 1, "lissage : bosse a 3 kHz " + num (d) + " dB, a 9 kHz " + num (far) + " dB");

        auto q = p; q.maxReductionDb = 6; const auto treated = engine (q, bump, 512); q.delta = true; const auto removed = engine (q, bump, 512); double worst = 0;
        for (size_t i = 0; i < bump.size(); ++i) worst = std::max (worst, (double) std::abs (treated[i] + removed[i] - bump[i]));
        check (worst < 1e-6, "moteur : traite + retire = original");
    }
    {
        Core::Params p, q; p.maxReductionDb = 12; q = p; q.delta = true;
        auto in = noise (48000); const auto s = sine (9600, 48000, 48000, 0.05);
        for (size_t i = 0; i < in.size(); ++i) in[i] += s[i];
        const auto a = run (p, in, 48000), d = run (q, in, 48000); double worst = 0;
        for (size_t i = 0; i < in.size(); ++i) worst = std::max (worst, (double) std::abs (a[i] + d[i] - in[i]));
        check (worst < 1e-6 && rmsDb (d) > -60, "traite + retire = original, ecart max " + std::to_string (worst));
    }
    for (bool link : { false, true })
    {
        // Fort sifflement à gauche. À droite, témoin trop faible pour déclencher seul la réduction.
        Core c; Core::Params p; p.maxReductionDb = 6; p.thresholdDb = 3; p.stereoLink = link; c.setParams (p); c.prepare (48000, 512, 2);
        auto r = noise (96000, 5, 0.01), l = r; const auto s = sine (9600, 48000, 96000);
        for (size_t i = 0; i < l.size(); ++i) { l[i] += s[i]; r[i] += 0.0016f * s[i]; }
        const auto r0 = r;
        float* io[] = { l.data(), r.data() }; c.process (io, io, 96000);
        const double d = level (r, 9600, 48000) - level (r0, 9600, 48000);
        check (link ? std::abs (d + 6) < 0.3 : std::abs (d) < 1.0, std::string (link ? "stereo liee" : "stereo separee") + " : canal droit " + num (d) + " dB");
    }
    {
        Core c; c.prepare (48000, 512, 1); Core::Params p;
        const auto in = sine (200, 48000, 48000, 0.5); Buf out (in.size()); double worst = 0;
        for (size_t pos = 0, k = 0; pos + 480 <= in.size(); pos += 480, ++k)
        {
            p.enabled = (k / 5) % 2 == 0; c.setParams (p);
            const float* i[] = { &in[pos] }; float* o[] = { &out[pos] }; c.process (i, o, 480);
        }
        for (size_t i = 1; i < out.size(); ++i) worst = std::max (worst, (double) std::abs (out[i] - out[i - 1]));
        check (worst < 0.0145, "bypass repete sans clic, saut max " + num (worst));
    }
    {
        // Automation folle de tous les paramètres + entrées pathologiques.
        std::mt19937 r (7); std::uniform_real_distribution<float> u (0, 1);
        Core c; c.prepare (44100, 64, 2); bool ok = true; float peak = 0;
        auto l = noise (64 * 6000, 3), rr = noise (64 * 6000, 4);
        l[70000] = std::numeric_limits<float>::quiet_NaN(); rr[90000] = std::numeric_limits<float>::infinity();
        for (int b = 0; b < 6000; ++b)
        {
            Core::Params p; p.enabled = u (r) > 0.1f; p.mode = (int) (b / 50) % 5; p.patienceSec = u (r); p.soloBand = u (r) > 0.9f ? (int) (u (r) * 40) : -1; for (size_t i = 0; i < 24; ++i) { p.manualHz[i] = u (r) > 0.5f ? 20000 * u (r) : 0; p.manualMaxDb[i] = 12 * u (r); } p.fmin = 1000 + 4000 * u (r); p.fmax = 8000 + 12000 * u (r);
            p.step = 100 + 300 * u (r); p.qNarrow = 50 + 350 * u (r); p.qWide = 1 + 9 * u (r); p.thresholdDb = -20 + 40 * u (r);
            p.maxReductionDb = 12 * u (r); p.slope = 0.1f + 2.9f * u (r); p.envelopeMs = 5 + 495 * u (r); p.outputGainDb = 0; p.stereoLink = u (r) > 0.5f; p.delta = u (r) > 0.7f;
            c.setParams (p); float* io[] = { &l[(size_t) b * 64], &rr[(size_t) b * 64] }; c.process (io, io, 64);
        }
        for (auto* v : { &l, &rr }) for (size_t i = 100000; i < v->size(); ++i) { ok = ok && std::isfinite ((*v)[i]); peak = std::max (peak, std::abs ((*v)[i])); }
        check (ok && peak < 1.5f, "automation aleatoire + NaN/Inf en entree : sortie finie, crete " + num (peak));
    }
    for (int mode = 0; mode < 4; ++mode)
    {
        Core c; Core::Params p; p.mode = mode == 0 ? 0 : mode == 3 ? 2 : 1; if (mode == 2) { p.fmin = 1000; p.fmax = 20000; p.step = 100; }
        c.setParams (p); c.prepare (48000, 128, 2);
        auto l = noise (480000), r = noise (480000, 2);
        const auto t0 = std::chrono::steady_clock::now();
        for (int pos = 0; pos + 128 <= 480000; pos += 128) { float* io[] = { &l[(size_t) pos], &r[(size_t) pos] }; c.process (io, io, 128); }
        const double pc = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() * 10.0;
        std::printf ("[INFO] CPU stereo 48 kHz, %d bandes : %.2f %% d'un coeur\n", c.getNumBands(), pc);
    }
    std::printf ("%s\n", failures ? "DES TESTS ONT ECHOUE" : "Tous les tests sont passes");
    return failures;
}
