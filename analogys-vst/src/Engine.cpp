#include "Engine.hpp"
#include "FxFactory.hpp"
#include <algorithm>

Engine::Engine() { reset(44100); }
Engine::~Engine() {}

void Engine::reset(double r) {
    rate = r;
    tape.reset(makeTape()); press.reset(makePress()); space.reset(makeSpace()); clip.reset(makeClip());
    for (AudioEffect* e : { tape.get(), press.get(), space.get(), clip.get() }) e->setSampleRate((float)r);
    // reglages fixes
    tape->setParameter(3, 0.f);     // pas de pleurage : hauteur stable et latence nulle
    tape->setParameter(5, 1.f);
    press->setParameter(1, 0.35f);
    press->setParameter(2, 0.5f);   // courbe directe : a 1, les sons forts passent sous les faibles
    space->setParameter(4, 1.f);    // 100 % reverbe, le dosage est fait ici
    clip->setParameter(1, 0.5f);
    clip->setParameter(2, 0.3f);
    clip->setParameter(3, 0.f);
    for (float& p : peak) p = 0;
    spaceHold = 0;
    first = true;
}

void Engine::process(const float* inL, const float* inR, float* outL, float* outR, unsigned n) {
    while (n) {
        const int c = (int)std::min(n, (unsigned)kBlock);
        block(inL, inR, outL, outR, c);
        inL += c; inR += c; outL += c; outR += c; n -= c;
    }
}

void Engine::block(const float* inL, const float* inR, float* outL, float* outR, int n) {
    const float k = first ? 1.f : 1.f - std::exp(-n / (0.02f * (float)rate)); // lissage 20 ms
    for (int i = 0; i < 7; ++i) {
        cur[i] += (target[i] - cur[i]) * k;
        if (std::fabs(target[i] - cur[i]) < 1e-3f) cur[i] = target[i];
    }
    const float c = cur[kChaleur] / 100, p = cur[kPunch] / 100, e = cur[kEspace] / 100, v = cur[kVolume] / 100;

    tape->setParameter(0, 0.5f + c * 0.375f);         // entree 0 a +9 dB
    tape->setParameter(1, c * 0.6f);
    tape->setParameter(2, c * 0.12f);         // bosse de grave : au-dela elle ecrase les petits signaux
    tape->setParameter(4, 0.5f - (3.9f + c * 8.f) / 24.f); // ToTape6 ajoute +3,9 dB : compense
    const float a = p * 0.65f, thr = 1.f - a * 0.95f;
    press->setParameter(0, a);
    press->setParameter(3, std::pow(thr, 0.35f));      // compense une partie du gain ajoute
    space->setParameter(0, 0.55f - e * 0.25f);
    space->setParameter(1, 0.55f);
    space->setParameter(2, 0.4f);
    space->setParameter(3, 1.f);                      // taille fixe : la changer en direct craque
    clip->setParameter(0, v * 12.f / 18.f);           // 0 a +12 dB

    // Chaque etage entre en fondu sur les 5 premiers % : a 0 le signal est intact.
    auto fade = [](float x) { return std::min(1.f, x * 20.f); };
    const float wet[4] = { fade(c), fade(p), e * e * 0.6f + e * 0.4f, fade(v) };
    const float out = std::pow(10.f, cur[kSortie] / 20.f), mix = cur[kMix] / 100, byp = cur[kBypass];
    if (first) { std::copy(wet, wet + 4, gWet); gOut = out; gMix = mix; gByp = byp; first = false; }

    float dry[2][kBlock], x[2][kBlock], y[2][kBlock];
    for (int i = 0; i < n; ++i) {
        // un NaN ou un infini de l'hote bloquerait les filtres pour toujours
        dry[0][i] = std::isfinite(inL[i]) ? inL[i] : 0.f;
        dry[1][i] = std::isfinite(inR[i]) ? inR[i] : 0.f;
        x[0][i] = dry[0][i]; x[1][i] = dry[1][i];
        peak[0] = std::max(peak[0], std::fabs(dry[0][i]));
        peak[1] = std::max(peak[1], std::fabs(dry[1][i]));
    }
    float* xp[2] = { x[0], x[1] };
    float* yp[2] = { y[0], y[1] };
    const float step = 1.f / n;

    auto stage = [&](AudioEffect& fx, int s) {
        fx.processReplacing(xp, yp, n);               // toujours actif : pas de clic au reveil
        if (gWet[s] == 0 && wet[s] == 0) return;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < n; ++i) {
                const float w = gWet[s] + (wet[s] - gWet[s]) * (i + 1) * step;
                x[ch][i] = w >= 1.f ? y[ch][i] : x[ch][i] + (y[ch][i] - x[ch][i]) * w;
            }
    };
    stage(*tape, 0);
    stage(*press, 1);

    if (wet[2] > 0 || gWet[2] > 0) spaceHold = (long)(rate * 15);
    if (spaceHold > 0) {                              // la queue finit de s'eteindre avant l'arret
        float z[2][kBlock] = {};
        float* zp[2] = { z[0], z[1] };
        spaceHold -= n;
        space->processReplacing(wet[2] > 0 || gWet[2] > 0 ? xp : zp, yp, n);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < n; ++i)
                x[ch][i] += y[ch][i] * (gWet[2] + (wet[2] - gWet[2]) * (i + 1) * step);
    }
    stage(*clip, 3);

    for (int i = 0; i < n; ++i) {
        const float t = (i + 1) * step;
        const float m = gMix + (mix - gMix) * t, g = gOut + (out - gOut) * t, b = gByp + (byp - gByp) * t;
        for (int ch = 0; ch < 2; ++ch) {
            const float d = dry[ch][i];
            const float w = (m >= 1.f ? x[ch][i] : d + (x[ch][i] - d) * m) * g;
            const float o = b <= 0 ? w : w + (d - w) * b;
            (ch ? outR : outL)[i] = o;
            peak[2 + ch] = std::max(peak[2 + ch], std::fabs(o));
        }
    }
    std::copy(wet, wet + 4, gWet); gOut = out; gMix = mix; gByp = byp;
}
