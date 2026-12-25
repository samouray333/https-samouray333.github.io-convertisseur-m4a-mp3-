// Bouton Analyser : mesure la voix brute puis propose des réglages expliqués.
#pragma once
#include "Dsp.h"
#include "Modules.h"
#include <string>
#include <utility>

namespace vq
{
struct Suggestion { std::string title, why; std::vector<std::pair<std::string, float>> changes; };

class Analyzer
{
public:
    static constexpr int kFrames = 400;            // 8 s de voix, par tranches de 20 ms
    void prepare (double sr)
    {
        len = (int) (0.02 * sr); f[0].lowpass (48, sr); f[7].lowpass (48, sr); f[1].highpass (200, sr); f[2].lowpass (450, sr);
        f[3].highpass (2200, sr); f[4].lowpass (4800, sr); f[5].highpass (5500, sr); f[6].highpass (10000, sr); restart();
    }
    void restart() { for (auto& b : f) b.reset(); for (auto& a : acc) a = 0; cnt = voiced = total = 0; }
    int voicedFrames() const { return voiced; }
    bool done() const { return voiced >= kFrames || total >= kMax; }
    void push (float x)
    {
        if (done()) return;
        const float v[6] = { x, f[7].run (0, f[0].run (0, x)), f[2].run (0, f[1].run (0, x)), f[4].run (0, f[3].run (0, x)), f[5].run (0, x), f[6].run (0, x) };
        for (int i = 0; i < 6; ++i) acc[i] += v[i] * v[i];
        if (++cnt < len) return;
        for (int i = 0; i < 6; ++i) { fr[total][i] = 10 * std::log10 (acc[i] / (float) len + 1.0e-12f); acc[i] = 0; }
        cnt = 0; if (fr[total][0] > -50) ++voiced; ++total;
    }
    std::vector<Suggestion> report() const
    {
        std::vector<Suggestion> out; std::vector<float> lev;
        for (int i = 0; i < total; ++i) lev.push_back (fr[i][0]);
        std::sort (lev.begin(), lev.end());
        if (voiced < 50) { out.push_back ({ "Voix trop faible ou absente", "Je n'ai pas assez de voix pour juger. Lance la lecture d'un passage chanté, puis recommence.", {} }); return out; }
        const float top = lev[(size_t) (0.95f * (float) (lev.size() - 1))], gate = std::max (-50.0f, top - 25);
        std::vector<float> v; double e[6] {}; int n = 0; float sib = -120;
        std::vector<float> ess;
        for (int i = 0; i < total; ++i)
        {
            if (fr[i][0] < gate) continue;
            v.push_back (fr[i][0]); ess.push_back (fr[i][4]); ++n; for (int b = 0; b < 6; ++b) e[b] += std::pow (10.0, fr[i][b] * 0.1);
        }
        std::sort (v.begin(), v.end()); std::sort (ess.begin(), ess.end()); sib = ess[(size_t) (0.95f * (float) (ess.size() - 1))];
        const auto rel = [&] (int b) { return (float) (10 * std::log10 (e[b] / e[0] + 1.0e-12)); };
        const float mean = (float) (10 * std::log10 (e[0] / n)), range = v[(size_t) (0.95f * (float) (v.size() - 1))] - v[(size_t) (0.1f * (float) (v.size() - 1))];
        const float gain = std::clamp (std::round (-20 - mean), -24.0f, 24.0f), noise = lev[lev.size() / 50];
        if (std::abs (gain) >= 3)
            out.push_back ({ gain > 0 ? "Voix trop basse" : "Voix trop forte", "Niveau moyen : " + num (mean) + " dB. Les préréglages sont calés sur -20 dB.", { { "inGain", gain } } });
        // Bruit : seulement si de vrais silences sont nettement sous la voix
        if (noise < gate - 5 && noise > -72)
            out.push_back ({ "Bruit entre les phrases", "Le fond est à " + num (noise) + " dB quand tu ne chantes pas.", { { "gate", 1 }, { "gateThr", std::clamp (noise + gain + 9, -80.0f, -30.0f) }, { "gateRange", 24 } } });
        if (rel (1) > -16) out.push_back ({ "Grondements dans le grave", "Micro, pas ou souffle sous 50 Hz.", { { "eq", 1 }, { "eqHp", 120 } } });
        if (rel (2) > -3.5f) out.push_back ({ "Voix boueuse", "Trop d'énergie entre 200 et 450 Hz.", { { "eq", 1 }, { "eqMud", -4.5f } } });
        if (rel (3) < -19) out.push_back ({ "Voix en retrait", "Peu d'énergie entre 2 et 5 kHz, là où se comprennent les mots.", { { "eq", 1 }, { "eqPres", 4 } } });
        else if (rel (3) > -6) out.push_back ({ "Voix agressive", "Beaucoup d'énergie entre 2 et 5 kHz.", { { "eq", 1 }, { "eqPres", -3 } } });
        if (sib > mean - 9) out.push_back ({ "S trop forts", "Les sifflantes montent à " + num (sib) + " dB pour une voix à " + num (mean) + " dB.", { { "deess", 1 }, { "dsThr", std::clamp (mean + gain - 13, -60.0f, 0.0f) }, { "dsRange", 10 } } });
        if (rel (5) < -38) out.push_back ({ "Manque de brillance", "Presque rien au-dessus de 10 kHz.", { { "air", 1 }, { "airAmt", 45 }, { "eq", 1 }, { "eqAir", 3.5f } } });
        if (range > 14) out.push_back ({ "Volume irrégulier", num (range) + " dB d'écart entre les passages doux et forts.", { { "comp", 1 }, { "cpThr", -26 }, { "cpRatio", 5 }, { "cpGain", 6 } } });
        if (out.empty()) out.push_back ({ "Rien à corriger", "Ta prise est propre et équilibrée. Choisis simplement un style.", {} });
        return out;
    }
private:
    static constexpr int kMax = 1500;              // 30 s au plus, silences compris
    static std::string num (float x) { return std::to_string ((int) std::lround (x)); }
    Biquad f[8]; float acc[6] {}, fr[kMax][6] {}; int len = 960, cnt = 0, voiced = 0, total = 0;
};
}
