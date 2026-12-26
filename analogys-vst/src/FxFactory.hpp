#pragma once
#include "audioeffectx.h"
#include <new>
// Certains constructeurs Airwindows laissent la derniere case des tampons non
// initialisee : on construit dans une memoire remise a zero (-fno-lifetime-dse requis).
template <class T> AudioEffect* makeZeroed() {
    void* m = ::operator new(sizeof(T));
    std::memset(m, 0, sizeof(T));
    return new (m) T(nullptr);
}
AudioEffect* makeTape();
AudioEffect* makePress();
AudioEffect* makeSpace();
AudioEffect* makeClip();
