#pragma once
#include "Params.hpp"
#include <memory>
class AudioEffect;
// Chaine : Chaleur > Punch > Espace > Volume > Mix > Sortie. Aucune latence.
class Engine {
public:
    Engine();
    ~Engine();
    void reset(double rate);                      // alloue : jamais depuis le thread audio
    void set(int p, float v) { target[p] = v; }
    void process(const float* inL, const float* inR, float* outL, float* outR, unsigned n);
    float peak[4] = {};                           // entree G/D, sortie G/D
private:
    enum { kBlock = 32 };
    void block(const float* inL, const float* inR, float* outL, float* outR, int n);
    std::unique_ptr<AudioEffect> tape, press, space, clip;
    float target[7] = { 0, 0, 0, 0, 100, 0, 0 };
    float cur[7] = { 0, 0, 0, 0, 100, 0, 0 };
    float gWet[4] = {}, gOut = 1, gMix = 1, gByp = 0; // gains de fin de bloc precedent
    double rate = 44100;
    long spaceHold = 0;
    bool first = true;
};
