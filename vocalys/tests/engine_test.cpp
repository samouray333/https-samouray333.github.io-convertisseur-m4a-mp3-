#include "../src/Analyzer.h"
#include "../src/Engine.h"
#include "../src/Presets.h"
#include <chrono>
#include <cstdio>
#include <random>
using namespace vq;
static int bad = 0;
#define CHECK(c, ...) do { const bool ok_ = (c); if (! ok_) ++bad; printf ("%s ", ok_ ? "ok  " : "RATE"); printf (__VA_ARGS__); printf ("\n"); } while (0)
using V = std::vector<float>;

static V voice (double f, double sec, double sr, double vib = 0)      // voix de synthèse : dents de scie + 2 formants
{
    V x ((size_t) (sec * sr)); double ph = 0; Biquad a, b; a.peak (700, sr, 4, 18); b.peak (1800, sr, 5, 14);
    for (size_t i = 0; i < x.size(); ++i)
    { const double t = i / sr, g = f * std::pow (2.0, vib * std::sin (2 * kPi * 5 * t) / 12); double s = 0; ph += g / sr;
      for (int h = 1; h * g < 5000; ++h) s += std::sin (2 * kPi * h * ph) / h; x[i] = 0.05f * b.run (0, a.run (0, (float) s)); }
    return x;
}
static void run (Engine& e, V& l, V& r, const Settings& s, int bs = 256)
{ for (size_t i = 0; i < l.size(); i += (size_t) bs) e.process (&l[i], &r[i], (int) std::min ((size_t) bs, l.size() - i), s); }
static Settings onlyModule (int m) { Settings s; for (auto& o : s.on) o = false; if (m >= 0) s.on[m] = true; return s; }
static float measure (const V& x, double sr) { PitchDetector d; d.prepare (sr, 60); V f; for (size_t i = 0; i < x.size(); ++i) if (d.push (x[i]) && i > x.size() / 2) f.push_back (d.freq); std::sort (f.begin(), f.end()); return f[f.size() / 2]; }
static float cents (float a, double b) { return 1200 * std::log2 (a / (float) b); }
static float rms (const V& x, size_t a = 0) { double s = 0; for (size_t i = a; i < x.size(); ++i) s += x[i] * x[i]; return (float) std::sqrt (s / (x.size() - a)); }

int main()
{
    std::mt19937 g (1); std::uniform_real_distribution<float> u (-1, 1);
    for (double sr : { 44100.0, 48000.0, 96000.0 }) for (bool live : { false, true })
    {
        Settings s = onlyModule (-1); s.live = live; Engine e; e.prepare (sr, s); V x ((size_t) sr / 2); for (auto& v : x) v = u (g) * 0.5f; V l = x, r = x; run (e, l, r, s, 173);
        float err = 0; for (size_t i = (size_t) e.latency(); i < x.size(); ++i) err = std::max (err, std::abs (l[i] - x[i - (size_t) e.latency()]));
        CHECK (err < 1e-4f, "tout coupé = son intact, latence exacte %d ech = %.1f ms (%.0f Hz, direct %d) err %.1e", e.latency(), 1000 * e.latency() / sr, sr, live, err);
        s = onlyModule (Tune); s.p[TuneAmt] = 0; e.prepare (sr, s); l = r = x; run (e, l, r, s); err = 0;
        for (size_t i = 9000; i < x.size(); ++i) err = std::max (err, std::abs (l[i] - x[i - (size_t) e.latency()]));
        if (! live) CHECK (err < 1e-3f, "autotune neutre sur du souffle : intact, err %.1e", err);
    }
    for (double sr : { 44100.0, 48000.0 }) for (double f : { 98.0, 142.0, 205.0, 337.0, 530.0 }) for (int sh : { 0, -5, 7 })
    {
        Settings s = onlyModule (Tune); s.key = 9; s.scale = Minor; s.p[TuneSpeed] = 0; s.p[TuneShift] = (float) sh; Engine e; e.prepare (sr, s);
        V l = voice (f, 1.5, sr), r = l; const float in = rms (l, 20000); run (e, l, r, s);
        const float m = 69 + 12 * std::log2 ((float) f / 440); int best = 0; float bd = 99; for (int c = 30; c < 90; ++c) if (Tuner::inScale (c % 12, 9, Minor) && std::abs (m - c) < bd) { bd = std::abs (m - c); best = c; }
        const double want = 440 * std::pow (2.0, (best + sh - 69) / 12.0); const float c = cents (measure (l, sr), want), lv = gainToDb (rms (l, 20000) / in);
        CHECK (std::abs (c) < 6 && std::abs (lv) < 3, "autotune %.0f Hz, transpose %+d : ecart %.1f centiemes, niveau %+.1f dB", f, sh, c, lv);
    }
    {
        Settings s = onlyModule (Tune); s.scale = Chromatic; s.p[TuneSpeed] = 0; Engine e; e.prepare (48000, s); V l = voice (220, 2, 48000, 0.4), r = l; run (e, l, r, s);
        PitchDetector d; d.prepare (48000, 60); float w = 0; for (size_t i = 0; i < l.size(); ++i) if (d.push (l[i]) && i > 20000 && d.freq > 0) w = std::max (w, std::abs (cents (d.freq, 220)));
        CHECK (w < 20, "vibrato de 40 centiemes aplati a %.0f", w);
    }
    {
        Settings s = onlyModule (Limiter); s.p[LmGain] = 18; s.p[LmCeil] = -3; Engine e; e.prepare (48000, s); V l (48000), r; for (auto& v : l) v = u (g); r = l; run (e, l, r, s);
        float pk = 0; for (float v : l) pk = std::max (pk, std::abs (v)); CHECK (pk <= dbToGain (-3) + 1e-5f, "limiteur : crete %.2f dB pour un plafond de -3", gainToDb (pk));
        s.p[LmGain] = 0; e.prepare (48000, s); V x (48000); for (size_t i = 0; i < x.size(); ++i) x[i] = 0.3f * std::sin (0.05f * (float) i); l = r = x; run (e, l, r, s); float er = 0; for (size_t i = 3000; i < x.size(); ++i) er = std::max (er, std::abs (l[i] - x[i - (size_t) e.latency()]));
        CHECK (er < 1e-3f, "limiteur transparent sous le plafond, err %.1e", er);
    }
    {
        Settings s = onlyModule (Gate); Engine e; e.prepare (48000, s); V l (96000), r; for (auto& v : l) v = u (g) * 0.0003f; r = l; const float a = rms (l, 48000); run (e, l, r, s);
        CHECK (gainToDb (rms (l, 48000) / a) < -16, "gate : bruit %.1f dB", gainToDb (rms (l, 48000) / a));
        s = onlyModule (Comp); s.p[CpGain] = 0; s.p[CpThr] = -20; e.prepare (48000, s); for (size_t i = 0; i < l.size(); ++i) l[i] = 0.5f * std::sin (0.13f * (float) i); r = l; const float b = rms (l, 48000); run (e, l, r, s);
        CHECK (std::abs (gainToDb (rms (l, 48000) / b) + 10.5f) < 2.5f, "compresseur : %.1f dB (attendu environ -10.5)", gainToDb (rms (l, 48000) / b));
        s = onlyModule (DeEss); e.prepare (48000, s); for (size_t i = 0; i < l.size(); ++i) l[i] = 0.3f * std::sin (0.13f * (float) i); r = l; const float lo = rms (l, 48000); run (e, l, r, s); const float lo2 = gainToDb (rms (l, 48000) / lo);
        e.prepare (48000, s); for (size_t i = 0; i < l.size(); ++i) l[i] = 0.3f * std::sin (1.05f * (float) i); r = l; run (e, l, r, s); CHECK (lo2 > -0.5f && gainToDb (rms (l, 48000) / lo) < -5, "de-esser : 1 kHz %.1f dB, 8 kHz %.1f dB", lo2, gainToDb (rms (l, 48000) / lo));
        s = onlyModule (Delay); s.p[DlMix] = 100; s.p[DlDuck] = 0; s.p[DlDiv] = 4; e.prepare (48000, s); l.assign (96000, 0); l[0] = 1; r = l; run (e, l, r, s); size_t at = 0; float mx = 0; for (size_t i = 5000; i < 40000; ++i) if (std::abs (l[i]) > mx) { mx = std::abs (l[i]); at = i; }
        CHECK (std::abs ((int) at - 24000 - e.latency()) < 12, "delay 1/4 a 120 bpm : %d ech (attendu 24000)", (int) at - e.latency());
        s = onlyModule (Reverb); s.p[RvMix] = 100; s.p[RvDecay] = 1; s.p[RvTone] = 16000; e.prepare (48000, s); l.assign (96000, 0); l[0] = 1; r = l; run (e, l, r, s);
        V a1 (l.begin() + 14400, l.begin() + 19200), a2 (l.begin() + 38400, l.begin() + 43200); const float slope = gainToDb (rms (a2) / rms (a1)) / 0.5f; CHECK (slope < -45 && slope > -85, "reverb 1 s : %.0f dB/s (attendu -60)", slope);
    }
    {   // tonalité : quatre accords par cas
        struct K { const char* n; int key, sc; int ch[4][3]; };
        const K ks[] = { { "La mineur", 9, 1, { { 57,60,64 }, { 53,57,60 }, { 50,53,57 }, { 52,55,59 } } }, { "Do majeur", 0, 0, { { 60,64,67 }, { 53,57,60 }, { 55,59,62 }, { 60,64,67 } } }, { "Fa mineur", 5, 1, { { 53,56,60 }, { 49,53,56 }, { 58,61,65 }, { 53,56,60 } } }, { "Ré majeur", 2, 0, { { 50,54,57 }, { 55,59,62 }, { 57,61,64 }, { 50,54,57 } } } };
        for (const auto& k : ks) for (double sr : { 44100.0, 96000.0 })
        {
            KeyDetector d; d.prepare (sr); for (int i = 0; i < (int) (16 * sr); ++i) { const double t = i / sr; double s = 0; for (int n : k.ch[(int) (t / 2) % 4]) for (int h = 1; h < 5; ++h) s += std::sin (2 * kPi * h * 440 * std::pow (2, (n - 69) / 12.0) * t) / h; d.push ((float) (0.05 * s)); }
            CHECK (d.key == k.key && d.scale == k.sc, "tonalite %s : trouve %s %s", k.n, d.key < 0 ? "?" : noteNames[d.key], d.scale ? "mineur" : "majeur");
        }
    }
    {   // tests aléatoires : tout change tout le temps
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            Settings s; Engine e; e.prepare (sr, s); bool ok = true; float pk = 0; const V src = voice (180, 1, sr);
            for (int it = 0; it < (sr > 100000 ? 150 : 400); ++it)
            {
                for (int i = 0; i < NumParams; ++i) if (u (g) > 0.6f) s.p[i] = paramDefs[i].min + (u (g) * 0.5f + 0.5f) * (paramDefs[i].max - paramDefs[i].min);
                for (auto& o : s.on) if (u (g) > 0.8f) o = ! o; if (it % 7 == 0) std::shuffle (s.order.begin(), s.order.end(), g); s.bpm = 60 + 100 * std::abs (u (g)); s.key = it % 12; s.scale = it % 3;
                const int n = 1 + (int) (std::abs (u (g)) * 900); V l ((size_t) n), r; for (int i = 0; i < n; ++i) l[(size_t) i] = it % 50 == 9 ? NAN : it % 5 == 0 ? u (g) : src[(size_t) (it * 700 + i) % src.size()]; r = l; e.process (l.data(), r.data(), n, s);
                for (float v : l) { ok = ok && std::isfinite (v); pk = std::max (pk, std::abs (v)); }
            }
            CHECK (ok && pk < 500, "reglages au hasard %.0f Hz : aucun NaN, crete %.1f", sr, pk);
        }
    }
    {
        for (int i = 0; i < numPresets; ++i) for (int j = 0; j < i; ++j) if (! std::strcmp (presets[i].name, presets[j].name)) CHECK (false, "nom en double : %s", presets[i].name);
        int unk = 0; float lo = 99, hi = -99; const V src = voice (190, 2, 48000);
        for (const auto& p : presets)
        {
            Settings s; parsePreset (p.values, [&] (const std::string& id, float v) { const int a = findParam (id.c_str()), m = findModule (id.c_str()); if (a >= 0 && v >= paramDefs[a].min && v <= paramDefs[a].max) s.p[a] = v; else if (m >= 0) s.on[m] = v > 0.5f; else { ++unk; printf ("  ? %s : %s\n", p.name, id.c_str()); } });
            Engine e; e.prepare (48000, s); V l = src, r = l; run (e, l, r, s); const float d = gainToDb (rms (l, 30000) / rms (src, 30000)); lo = std::min (lo, d); hi = std::max (hi, d); printf ("     %-18s %+.1f dB\n", p.name, d);
        }
        CHECK (unk == 0 && lo > -8 && hi < 10, "%d prereglages valides, niveau de %+.1f a %+.1f dB", numPresets, lo, hi);
    }
    {
        auto has = [] (const std::vector<Suggestion>& r, const char* t) { for (auto& s : r) if (s.title == t) return true; return false; };
        auto go = [] (const V& x) { static Analyzer a; a.prepare (48000); for (float v : x) a.push (v); return a.report(); };
        V q = voice (200, 9, 48000); for (auto& v : q) v *= 0.05f; CHECK (has (go (q), "Voix trop basse"), "analyse : voix basse vue");
        q = voice (200, 9, 48000); for (size_t i = 0; i < q.size(); ++i) q[i] += 0.08f * std::sin (0.0052f * (float) i); CHECK (has (go (q), "Grondements dans le grave"), "analyse : grondement vu");
        q = voice (200, 9, 48000); Biquad h; h.highpass (6500, 48000); for (size_t i = 0; i < q.size(); ++i) if (i % 24000 < 4000) q[i] = 0.25f * h.run (0, u (g)); CHECK (has (go (q), "S trop forts"), "analyse : sifflantes vues");
        q = voice (200, 9, 48000); for (size_t i = 0; i < q.size(); ++i) q[i] *= (i / 48000) % 2 ? 0.1f : 1; CHECK (has (go (q), "Volume irrégulier"), "analyse : volume irregulier vu");
        for (double f : { 90.0, 130.0, 200.0, 350.0 }) CHECK (! has (go (voice (f, 9, 48000)), "Grondements dans le grave"), "analyse : pas de faux grondement a %.0f Hz", f);
        q.assign (48000 * 31, 0); CHECK (go (q).size() == 1 && go (q)[0].changes.empty(), "analyse : silence reconnu");
    }
    {
        Settings s; for (auto& o : s.on) o = true; Engine e; e.prepare (48000, s); V l = voice (150, 5, 48000), r = l; const auto t = std::chrono::steady_clock::now(); run (e, l, r, s);
        const double d = std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count() / 5; CHECK (d < 0.25, "charge, 12 effets allumes : %.1f %% d'un coeur", d * 100);
    }
    printf (bad ? "\n%d ECHEC(S)\n" : "\nTout passe\n", bad); return bad != 0;
}
