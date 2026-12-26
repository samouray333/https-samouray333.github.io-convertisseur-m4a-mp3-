// Tests du moteur audio, sans DAW. Code retour 0 si tout passe.
#include "Engine.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>
typedef std::vector<float> V;
static int fails = 0;
static void check(bool ok, const char* what, double v) { std::printf("%s %-46s %.4g\n", ok ? "ok  " : "FAIL", what, v); fails += !ok; }
static double db(double x) { return 20 * std::log10(x + 1e-12); }
static double rms(const V& v, size_t a) { double s = 0; for (size_t i = a; i < v.size(); ++i) s += v[i] * v[i]; return std::sqrt(s / (v.size() - a)); }
static double peak(const V& v, size_t a = 0) { double p = 0; for (size_t i = a; i < v.size(); ++i) { if (!std::isfinite(v[i])) return 1e9; p = std::fmax(p, std::fabs(v[i])); } return p; }
static V run(Engine& e, const V& in, unsigned bs = 512) { V l(in.size()), r(in.size()); for (size_t i = 0; i < in.size(); i += bs) e.process(&in[i], &in[i], &l[i], &r[i], (unsigned)std::min((size_t)bs, in.size() - i)); return l; }
static V music(double sr, double sec, double amp) { V v((size_t)(sr * sec)); unsigned s = 1; for (size_t i = 0; i < v.size(); ++i) { double t = i / sr, b = std::fmod(t, 0.5); s = s * 1664525u + 1013904223u; double n = (int)s / 2147483648.0; v[i] = (float)(amp * (0.5 * std::sin(6.2832 * 55 * t) + 0.25 * std::sin(6.2832 * 440 * t) + 0.5 * n * std::exp(-b * 30))); } return v; }
int main() {
    const V m = music(48000, 4, 0.5);
    { Engine e; e.reset(48000); V o = run(e, m); double d = 0; for (size_t i = 0; i < m.size(); ++i) d = std::fmax(d, std::fabs(o[i] - m[i])); check(d == 0, "Neutre = signal identique au bit pres", d); }
    { Engine e; e.reset(48000); for (int i = 0; i < 4; ++i) e.set(i, 100); e.set(kBypass, 1); V o = run(e, m); double d = 0; for (size_t i = 0; i < m.size(); ++i) d = std::fmax(d, std::fabs(o[i] - m[i])); check(d < 1e-6, "Bypass = signal d'origine", d); }
    const char* names[] = { "Chaleur", "Punch", "Espace", "Volume" };
    for (int k = 0; k < 4; ++k) for (int v : { 25, 50, 100 }) {
        Engine e; e.reset(48000); e.set(k, (float)v); V o = run(e, m); char t[80];
        double g = db(rms(o, 48000)) - db(rms(m, 48000));
        std::snprintf(t, sizeof t, "%s %d%% : ecart de niveau dB", names[k], v);
        check(peak(o) < 4 && g > -3 && g < (k == 3 ? 12.1 : 3), t, g);
        double d = 0; for (size_t i = 48000; i < m.size(); ++i) d = std::fmax(d, std::fabs(o[i] - m[i]));
        std::snprintf(t, sizeof t, "%s %d%% : modifie bien le son", names[k], v); check(d > 1e-3, t, d);
    }
    { Engine e; e.reset(48000); e.set(kVolume, 100); V o = run(e, music(48000, 4, 1.5)); check(peak(o) <= 1.0, "Volume 100% : crete sous 0 dBFS", db(peak(o))); }
    for (int k : { 0, 1, 3 }) { Engine e; e.reset(48000); e.set(k, 50); V q(4800, 0.f); run(e, q); V i(512, 0.f); i[0] = 0.5f; V o = run(e, i); int at = 0; for (int j = 0; j < 512; ++j) if (std::fabs(o[j]) > std::fabs(o[at])) at = j; check(at <= 1, "position de l'impulsion (latence, echantillons)", at); }
    { Engine e; e.reset(48000); e.set(kEspace, 60); V i(48000 * 30, 0.f); for (int j = 0; j < 4800; ++j) i[j] = m[j]; V o = run(e, i); check(peak(o, 48000) > 1e-3, "Espace : queue audible apres 1 s", db(peak(o, 48000))); check(peak(o, 48000 * 28) < 1e-3, "Espace : queue eteinte apres 28 s", db(peak(o, 48000 * 28))); }
    { Engine e; e.reset(48000); e.set(kEspace, 60); e.set(kChaleur, 50); V q(48000, 0.f); q[10] = NAN; q[11] = INFINITY; run(e, q); check(peak(run(e, m)) < 4, "survit a un NaN / infini en entree", 0); }
    { // automation brutale sur un sinus : saut max entre echantillons
        V s(48000 * 2); for (size_t i = 0; i < s.size(); ++i) s[i] = 0.25f * std::sin(6.2832f * 100 * i / 48000.f);
        for (int k = 0; k < 7; ++k) { Engine e; e.reset(48000); V o(s.size()), r(s.size()); double j = 0;
            for (size_t i = 0; i < s.size(); i += 480) { const bool on = (i / 9600) % 2; e.set(k, k == kBypass ? on : k == kSortie ? (on ? -12.f : 0.f) : on ? 100.f : 0.f); if (k > 3) e.set(kPunch, 60); e.process(&s[i], &s[i], &o[i], &r[i], 480); }
            for (size_t i = 4801; i < o.size(); ++i) j = std::fmax(j, std::fabs(o[i] - o[i - 1])); check(j < 0.05, "automation 0/100 sans clic (saut max)", j); } }
    for (double sr : { 44100., 48000., 88200., 96000., 192000. }) for (unsigned bs : { 1u, 37u, 2048u }) { // tailles et frequences
        Engine e; e.reset(sr); for (int i = 0; i < 4; ++i) e.set(i, 70); char t[80]; std::snprintf(t, sizeof t, "%.0f Hz, bloc %u : crete", sr, bs); double p = peak(run(e, music(sr, 2, 0.8), bs)); check(p <= 1.0 && p > 0.1, t, p); }
    for (int p = 0; p < kPresetCount; ++p) { Engine e; e.reset(48000); for (int i = 0; i < 6; ++i) e.set(i, kPresets[p].v[i]); V o = run(e, m); char t[80]; std::snprintf(t, sizeof t, "preset %s : niveau dB", kPresets[p].name); check(peak(o) < 1.2, t, db(rms(o, 48000)) - db(rms(m, 48000))); }
    { Engine e; e.reset(48000); for (int i = 0; i < 4; ++i) e.set(i, 60); V s = music(48000, 20, 0.5); auto a = std::chrono::steady_clock::now(); run(e, s); double c = std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count() / 20 * 100; check(c < 15, "charge CPU, % d'un coeur a 48 kHz", c); }
    std::printf("%d echec(s)\n", fails); return fails != 0;
}
