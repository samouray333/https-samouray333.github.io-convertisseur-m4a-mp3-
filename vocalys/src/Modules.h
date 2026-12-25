// Description des effets et de leurs réglages. Tout le reste (moteur, paramètres
// du plugin, interface, préréglages) se construit à partir de ces tableaux.
#pragma once
#include <array>
#include <cstring>

namespace vq
{
enum Module { Gate, Tune, Eq, DeEss, Comp, Drive, Air, Doubler, Chorus, Delay, Reverb, Limiter, NumModules };

struct ModuleDef { const char* id; const char* name; const char* help; bool defaultOn; };

inline constexpr ModuleDef moduleDefs[NumModules] = {
    { "gate",  "Gate",       "Coupe le bruit de fond entre les phrases", true  },
    { "tune",  "Autotune",   "Ramène la voix sur les notes de la tonalité", true  },
    { "eq",    "EQ",         "Équilibre les graves, les médiums et les aigus", true  },
    { "deess", "De-esser",   "Adoucit les S et les CH trop agressifs", true  },
    { "comp",  "Compresseur","Rend le volume de la voix régulier", true  },
    { "drive", "Saturation", "Ajoute du grain et de la chaleur", false },
    { "air",   "Air",        "Ajoute de la brillance tout en haut du spectre", true  },
    { "doub",  "Doubleur",   "Élargit la voix avec deux copies désaccordées", false },
    { "chor",  "Chorus",     "Fait onduler la voix", false },
    { "delay", "Delay",      "Écho calé sur le tempo du projet", false },
    { "verb",  "Reverb",     "Place la voix dans un espace", true  },
    { "lim",   "Limiteur",   "Empêche la voix de dépasser le plafond", true  },
};

enum Param
{
    GateThr, GateRange, GateRel,
    TuneAmt, TuneSpeed, TuneShift,
    EqHp, EqLow, EqMud, EqPres, EqAir,
    DsThr, DsFreq, DsRange,
    CpThr, CpRatio, CpAtt, CpRel, CpGain,
    DrAmt, DrTone, DrMix,
    AirAmt, AirFreq,
    DbMix, DbDetune, DbWidth,
    ChRate, ChDepth, ChMix,
    DlDiv, DlFb, DlTone, DlDuck, DlMix,
    RvDecay, RvPre, RvTone, RvMix,
    LmGain, LmCeil,
    NumParams
};

// log : le bouton suit une échelle logarithmique (fréquences, temps)
struct ParamDef { const char* id; const char* name; Module module; float min, max, def, step; const char* unit; bool log; };

inline constexpr ParamDef paramDefs[NumParams] = {
    { "gateThr",   "Seuil",      Gate,    -80, -20, -58, 0.1f, " dB", false },
    { "gateRange", "Réduction",  Gate,      0,  60,  18, 0.1f, " dB", false },
    { "gateRel",   "Retour",     Gate,     30, 600, 180, 1,    " ms", true  },
    { "tuneAmt",   "Force",      Tune,      0, 100, 100, 1,    " %",  false },
    { "tuneSpeed", "Vitesse",    Tune,      0, 200,  25, 1,    " ms", false },
    { "tuneShift", "Transpose",  Tune,    -12,  12,   0, 1,    " dt", false },
    { "eqHp",      "Coupe-bas",  Eq,       20, 300,  90, 1,    " Hz", true  },
    { "eqLow",     "Graves",     Eq,      -12,  12,   0, 0.1f, " dB", false },
    { "eqMud",     "Bas-médium", Eq,      -12,  12,  -2, 0.1f, " dB", false },
    { "eqPres",    "Présence",   Eq,      -12,  12,   2, 0.1f, " dB", false },
    { "eqAir",     "Aigus",      Eq,      -12,  12,   2, 0.1f, " dB", false },
    { "dsThr",     "Seuil",      DeEss,   -60,   0, -30, 0.1f, " dB", false },
    { "dsFreq",    "Fréquence",  DeEss,  3500,10000,6000,10,   " Hz", true  },
    { "dsRange",   "Réduction",  DeEss,     0,  18,   8, 0.1f, " dB", false },
    { "cpThr",     "Seuil",      Comp,    -50,   0, -22, 0.1f, " dB", false },
    { "cpRatio",   "Ratio",      Comp,      1,  20,   4, 0.1f, " :1", true  },
    { "cpAtt",     "Attaque",    Comp,   0.5f,  80,   6, 0.1f, " ms", true  },
    { "cpRel",     "Retour",     Comp,     20, 600,  90, 1,    " ms", true  },
    { "cpGain",    "Gain",       Comp,      0,  20,   5, 0.1f, " dB", false },
    { "drAmt",     "Quantité",   Drive,     0, 100,  25, 1,    " %",  false },
    { "drTone",    "Couleur",    Drive,  1500,16000,9000,10,   " Hz", true  },
    { "drMix",     "Mélange",    Drive,     0, 100,  60, 1,    " %",  false },
    { "airAmt",    "Quantité",   Air,       0, 100,  30, 1,    " %",  false },
    { "airFreq",   "Fréquence",  Air,    5000,14000,9000,10,   " Hz", true  },
    { "dbMix",     "Mélange",    Doubler,   0, 100,  35, 1,    " %",  false },
    { "dbDetune",  "Désaccord",  Doubler,   0,  40,  12, 0.1f, " ct", false },
    { "dbWidth",   "Largeur",    Doubler,   0, 100, 100, 1,    " %",  false },
    { "chRate",    "Vitesse",    Chorus, 0.05f,  6,0.6f, 0.01f," Hz", true  },
    { "chDepth",   "Profondeur", Chorus,    0, 100,  40, 1,    " %",  false },
    { "chMix",     "Mélange",    Chorus,    0, 100,  35, 1,    " %",  false },
    { "dlDiv",     "Rythme",     Delay,     0,   6,   3, 1,    "",    false },
    { "dlFb",      "Répétitions",Delay,     0,  90,  30, 1,    " %",  false },
    { "dlTone",    "Couleur",    Delay,   800,14000,4500,10,   " Hz", true  },
    { "dlDuck",    "Effacement", Delay,     0, 100,  50, 1,    " %",  false },
    { "dlMix",     "Mélange",    Delay,     0, 100,  18, 1,    " %",  false },
    { "rvDecay",   "Durée",      Reverb, 0.2f,   8,1.6f, 0.01f," s",  true  },
    { "rvPre",     "Pré-délai",  Reverb,    0, 150,  25, 1,    " ms", false },
    { "rvTone",    "Couleur",    Reverb, 1000,16000,7000,10,   " Hz", true  },
    { "rvMix",     "Mélange",    Reverb,    0, 100,  14, 1,    " %",  false },
    { "lmGain",    "Poussée",    Limiter,   0,  18,   0, 0.1f, " dB", false },
    { "lmCeil",    "Plafond",    Limiter, -12,   0,  -1, 0.1f, " dB", false },
};

// Rythmes du delay, en noires
inline constexpr float delayBeats[7] = { 0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };
inline const char* const delayNames[7] = { "1/16", "1/8 T", "1/8", "1/8 pointée", "1/4", "1/4 pointée", "1/2" };

inline const char* const noteNames[12] = { "Do", "Do#", "Ré", "Ré#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
enum Scale { Major, Minor, Chromatic };

using Order = std::array<int, NumModules>;
inline Order defaultOrder() { Order o {}; for (int i = 0; i < NumModules; ++i) o[(size_t) i] = i; return o; }
inline bool validOrder (const Order& o)
{
    unsigned seen = 0;
    for (int m : o) { if (m < 0 || m >= NumModules) return false; seen |= 1u << m; }
    return seen == (1u << NumModules) - 1;
}
inline int findParam (const char* id)
{
    for (int i = 0; i < NumParams; ++i) if (std::strcmp (paramDefs[i].id, id) == 0) return i;
    return -1;
}
inline int findModule (const char* id)
{
    for (int i = 0; i < NumModules; ++i) if (std::strcmp (moduleDefs[i].id, id) == 0) return i;
    return -1;
}
}
