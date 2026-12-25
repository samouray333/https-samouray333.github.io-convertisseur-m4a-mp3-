// Préréglages d'usine. Ce qui n'est pas cité reprend la valeur par défaut.
#pragma once
#include "Modules.h"
#include <cstdlib>
#include <string>

namespace vq
{
struct Preset { const char* cat; const char* name; const char* values; };

inline constexpr Preset presets[] = {
    { "Base", "Voix propre", "" },
    { "Base", "Voix naturelle", "tuneAmt=60 tuneSpeed=90 airAmt=18 cpRatio=2.5 cpGain=3 rvMix=8 rvDecay=1" },
    { "Base", "Démo rapide", "tuneSpeed=40 delay=1 dlMix=10 rvMix=16" },
    { "Trap", "Trap mélodique", "tuneSpeed=0 eqPres=3 eqAir=3 cpRatio=6 cpThr=-26 cpGain=7 doub=1 dbMix=22 delay=1 dlMix=16 rvMix=17 rvDecay=2" },
    { "Trap", "Trap sombre", "tuneSpeed=5 eqLow=2 eqAir=-2 airAmt=12 drive=1 drAmt=22 cpRatio=6 cpGain=6 rvMix=20 rvDecay=2.8 rvTone=3500" },
    { "Trap", "Trap planant", "tuneSpeed=0 chor=1 chMix=25 delay=1 dlDiv=4 dlFb=45 dlMix=22 rvMix=30 rvDecay=3.6 rvPre=45" },
    { "Drill", "Drill sec", "tuneAmt=70 tuneSpeed=45 eqMud=-4 eqPres=4 cpRatio=8 cpAtt=2 cpGain=7 drive=1 drAmt=18 rvMix=5 rvDecay=0.6" },
    { "Drill", "Drill autotuné", "tuneSpeed=0 eqMud=-4 eqPres=4 cpRatio=6 cpGain=6 delay=1 dlDiv=2 dlMix=12 rvMix=10 rvDecay=1.2" },
    { "Rap", "Rap devant", "tune=0 eqHp=100 eqMud=-3.5 eqPres=4 cpRatio=5 cpAtt=4 cpGain=7 rvMix=4 rvDecay=0.5" },
    { "Rap", "Rap boom bap", "tune=0 eqLow=2 eqAir=-1 airAmt=8 drive=1 drAmt=30 drTone=7000 cpRatio=5 cpGain=6 rvMix=6 rvDecay=0.7" },
    { "Rap", "Rap téléphone", "tune=0 eqHp=300 eqLow=-12 eqPres=9 eqAir=-12 air=0 drive=1 drAmt=55 drTone=3200 drMix=100 cpRatio=8 rvMix=3" },
    { "R&B", "R&B soyeux", "tuneSpeed=35 eqMud=-3 eqAir=4 airAmt=45 cpRatio=3 cpAtt=12 doub=1 dbMix=20 delay=1 dlMix=12 rvMix=20 rvDecay=2.2" },
    { "R&B", "R&B nocturne", "tuneSpeed=18 eqPres=0 airAmt=35 chor=1 chMix=15 delay=1 dlDiv=4 dlFb=38 dlTone=2800 dlMix=18 rvMix=26 rvDecay=3.2 rvTone=4500" },
    { "R&B", "R&B intime", "tuneAmt=70 tuneSpeed=70 eqLow=2 airAmt=40 cpRatio=4 cpThr=-28 cpGain=7 rvMix=9 rvDecay=1.1" },
    { "Pop", "Pop brillante", "tuneSpeed=20 eqMud=-3 eqPres=3 eqAir=4 airAmt=50 cpRatio=5 cpGain=6 doub=1 dbMix=25 delay=1 dlMix=10 rvMix=15" },
    { "Pop", "Pop chuchotée", "tuneAmt=80 tuneSpeed=60 eqLow=3 eqPres=1 airAmt=55 cpThr=-32 cpRatio=6 cpGain=10 dsRange=12 rvMix=8 rvDecay=0.9" },
    { "Pop", "Refrain large", "tuneSpeed=15 eqPres=3 airAmt=45 cpRatio=5 cpGain=6 doub=1 dbMix=55 dbDetune=16 delay=1 dlMix=14 rvMix=24 rvDecay=2.6" },
    { "Rage", "Rage saturé", "tuneSpeed=0 eqPres=4 drive=1 drAmt=60 drMix=80 cpRatio=10 cpAtt=1.5 cpGain=6 doub=1 dbMix=25 delay=1 dlDiv=2 dlMix=15 rvMix=16" },
    { "Rage", "Rage spatial", "tuneSpeed=0 drive=1 drAmt=40 chor=1 chMix=40 chRate=1.2 delay=1 dlFb=55 dlMix=24 rvMix=32 rvDecay=4" },
    { "Hyperpop", "Hyperpop aigu", "tuneSpeed=0 tuneShift=3 eqMud=-5 eqPres=4 eqAir=5 airAmt=65 drive=1 drAmt=35 cpRatio=10 cpGain=7 doub=1 dbMix=40 rvMix=14" },
    { "Afro", "Afro chaleureux", "tuneSpeed=22 eqLow=1.5 eqAir=2.5 airAmt=32 cpRatio=3.5 doub=1 dbMix=18 delay=1 dlDiv=3 dlFb=35 dlMix=16 rvMix=16 rvDecay=1.8" },
    { "Rock", "Rock rugueux", "tuneAmt=50 tuneSpeed=100 eqMud=-1 eqPres=5 drive=1 drAmt=48 drMix=75 cpRatio=8 cpAtt=3 cpGain=6 rvMix=12 rvDecay=1.3" },
    { "Ad-libs", "Ad-lib lointain", "tuneSpeed=0 eqHp=220 eqLow=-4 delay=1 dlDiv=3 dlFb=50 dlDuck=20 dlMix=35 rvMix=45 rvDecay=3 rvTone=5000 cpGain=2" },
    { "Ad-libs", "Ad-lib radio", "tuneSpeed=0 eqHp=300 eqLow=-12 eqPres=7 eqAir=-8 air=0 drive=1 drAmt=45 drTone=4000 drMix=100 delay=1 dlMix=20 cpGain=1" },
    { "Ad-libs", "Ad-lib grave", "tuneSpeed=0 tuneShift=-5 eqAir=-2 drive=1 drAmt=25 doub=1 dbMix=50 rvMix=22 cpGain=2" },
    { "Ad-libs", "Chœurs larges", "tuneSpeed=5 eqHp=180 eqPres=-1 airAmt=40 doub=1 dbMix=85 dbDetune=20 chor=1 chMix=30 rvMix=35 rvDecay=2.8 cpGain=2" },
};
inline constexpr int numPresets = (int) (sizeof (presets) / sizeof (presets[0]));

// Appelle set(id, valeur) pour chaque réglage du préréglage
template <typename F> void parsePreset (const char* v, F&& set)
{
    std::string s (v); size_t i = 0;
    while (i < s.size())
    {
        size_t e = s.find (' ', i); if (e == std::string::npos) e = s.size();
        const auto eq = s.find ('=', i); set (s.substr (i, eq - i), (float) std::atof (s.c_str() + eq + 1)); i = e + 1;
    }
}
}
