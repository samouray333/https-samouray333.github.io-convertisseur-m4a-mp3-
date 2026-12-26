// Remplace le SDK VST2 (proprietaire) : juste assez pour compiler les fichiers
// Airwindows d'origine SANS les modifier. Ecrit de zero, aucun code Steinberg.
#pragma once
#define __audioeffect__
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <math.h>
#include <set>
#include <string>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef int32_t VstInt32;
typedef void* audioMasterCallback;
enum VstPlugCategory { kPlugCategEffect = 1 };
enum { kVstMaxProgNameLen = 24, kVstMaxParamStrLen = 32, kVstMaxProductStrLen = 64, kVstMaxVendorStrLen = 64 };

inline void vst_strncpy(char* d, const char* s, size_t n) { std::strncpy(d, s, n); d[n] = 0; }
inline void float2string(float v, char* t, VstInt32 n) { std::snprintf(t, (size_t)n, "%.3f", v); }
inline void int2string(VstInt32 v, char* t, VstInt32 n) { std::snprintf(t, (size_t)n, "%d", v); }

class AudioEffect {
public:
    virtual ~AudioEffect() {}
    virtual void processReplacing(float**, float**, VstInt32) = 0;
    virtual void setParameter(VstInt32, float) = 0;
    float getSampleRate() const { return fRate; }
    void setSampleRate(float r) { fRate = r; }
protected:
    float fRate = 44100.f;
};
class AudioEffectX : public AudioEffect {
public:
    AudioEffectX(audioMasterCallback, VstInt32, VstInt32) {}
    void setNumInputs(int) {}
    void setNumOutputs(int) {}
    void setUniqueID(unsigned long) {}
    void canProcessReplacing() {}
    void canDoubleReplacing() {}
    void programsAreChunks(bool) {}
};
