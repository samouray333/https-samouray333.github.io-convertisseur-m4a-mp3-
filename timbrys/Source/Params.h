#pragma once
#include <array>
#include <cstddef>

// Table unique des paramètres : id, nom affiché, min, max, défaut, centre (0 = linéaire), unité, type
// type : 0 = continu, 1 = interrupteur, 2 = liste
#define TIMBRYS_PARAMS(X) \
 X(in,        "Entrée",               -24, 24, 0, 0, "dB", 0) \
 X(out,       "Sortie",               -24, 24, 0, 0, "dB", 0) \
 X(lim_on,    "Limiteur",              0, 1, 1, 0, "", 1) \
 X(gate_on,   "Gate actif",            0, 1, 0, 0, "", 1) \
 X(gate_thr,  "Gate seuil",          -80, -20, -55, 0, "dB", 0) \
 X(tune_on,   "Justesse active",       0, 1, 0, 0, "", 1) \
 X(tune_amt,  "Justesse force",        0, 100, 100, 0, "%", 0) \
 X(tune_spd,  "Justesse vitesse",      0, 200, 25, 40, "ms", 0) \
 X(tune_key,  "Tonalité",              0, 11, 0, 0, "", 2) \
 X(tune_scl,  "Gamme",                 0, 4, 0, 0, "", 2) \
 X(eq_on,     "EQ actif",              0, 1, 1, 0, "", 1) \
 X(hpf,       "Coupe-bas",            20, 300, 80, 90, "Hz", 0) \
 X(body,      "Corps",               -12, 12, 0, 0, "dB", 0) \
 X(body_f,    "Corps fréquence",      80, 400, 180, 180, "Hz", 0) \
 X(mud,       "Boue",                -12, 12, 0, 0, "dB", 0) \
 X(mud_f,     "Boue fréquence",      200, 1000, 400, 450, "Hz", 0) \
 X(pres,      "Présence",            -12, 12, 0, 0, "dB", 0) \
 X(pres_f,    "Présence fréquence", 1500, 8000, 3500, 3500, "Hz", 0) \
 X(air,       "Air",                 -12, 12, 0, 0, "dB", 0) \
 X(air_f,     "Air fréquence",      6000, 16000, 10000, 10000, "Hz", 0) \
 X(dees_on,   "Dé-esseur actif",       0, 1, 1, 0, "", 1) \
 X(dees,      "Dé-esseur",             0, 100, 0, 0, "%", 0) \
 X(comp_on,   "Compresseur actif",     0, 1, 1, 0, "", 1) \
 X(comp,      "Compression",           0, 100, 0, 0, "%", 0) \
 X(comp_sty,  "Style compression",     0, 2, 0, 0, "", 2) \
 X(lvl,       "Nivelage",              0, 100, 0, 0, "%", 0) \
 X(bal,       "Équilibre",             0, 100, 0, 0, "%", 0) \
 X(amb,       "Pièce",                 0, 100, 0, 0, "%", 0) \
 X(comp_mix,  "Compression mix",       0, 100, 100, 0, "%", 0) \
 X(col_on,    "Couleur active",        0, 1, 1, 0, "", 1) \
 X(drive,     "Chaleur",               0, 100, 0, 0, "%", 0) \
 X(tone,      "Brillance",             0, 100, 0, 0, "%", 0) \
 X(chorus,    "Chorus",                0, 100, 0, 0, "%", 0) \
 X(dbl,       "Doubleur",              0, 100, 0, 0, "%", 0) \
 X(rev_on,    "Reverb active",         0, 1, 1, 0, "", 1) \
 X(rev,       "Reverb niveau",         0, 100, 0, 0, "%", 0) \
 X(rev_pre,   "Pré-délai",             0, 200, 20, 50, "ms", 0) \
 X(rev_dec,   "Reverb durée",        0.2f, 10, 1.8f, 2, "s", 0) \
 X(rev_typ,   "Reverb type",           0, 3, 0, 0, "", 2) \
 X(rev_wid,   "Reverb largeur",        0, 150, 100, 0, "%", 0) \
 X(rev_duck,  "Reverb esquive",        0, 100, 30, 0, "%", 0) \
 X(dly_on,    "Delay actif",           0, 1, 1, 0, "", 1) \
 X(dly,       "Delay niveau",          0, 100, 0, 0, "%", 0) \
 X(dly_sync,  "Delay synchro",         0, 1, 1, 0, "", 1) \
 X(dly_div,   "Delay division",        0, 8, 4, 0, "", 2) \
 X(dly_ms,    "Delay temps",          10, 1500, 350, 350, "ms", 0) \
 X(dly_fb,    "Delay répétitions",     0, 95, 30, 0, "%", 0) \
 X(dly_pp,    "Delay ping-pong",       0, 1, 0, 0, "", 1) \
 X(dly_lofi,  "Delay lo-fi",           0, 1, 0, 0, "", 1) \
 X(dly_duck,  "Delay esquive",         0, 100, 50, 0, "%", 0) \
 X(flt_on,    "Filtre actif",          0, 1, 0, 0, "", 1) \
 X(flt,       "Filtre",             -100, 100, -40, 0, "", 0) \
 X(phn_on,    "Téléphone actif",       0, 1, 0, 0, "", 1) \
 X(phn,       "Téléphone",             0, 100, 100, 0, "%", 0) \
 X(dst_on,    "Distorsion active",     0, 1, 0, 0, "", 1) \
 X(dst,       "Distorsion",            0, 100, 40, 0, "%", 0) \
 X(pan_on,    "Auto-pan actif",        0, 1, 0, 0, "", 1) \
 X(pan,       "Auto-pan",              0, 100, 60, 0, "%", 0) \
 X(flg_on,    "Flanger actif",         0, 1, 0, 0, "", 1) \
 X(flg,       "Flanger",               0, 100, 50, 0, "%", 0) \
 X(lof_on,    "Lo-fi actif",           0, 1, 0, 0, "", 1) \
 X(lof,       "Lo-fi",                 0, 100, 45, 0, "%", 0) \
 X(harm_on,   "Harmonies actives",     0, 1, 0, 0, "", 1) \
 X(harm,      "Harmonies niveau",      0, 100, 45, 0, "%", 0) \
 X(harm_typ,  "Harmonies type",        0, 5, 0, 0, "", 2) \
 X(harm_wid,  "Harmonies largeur",     0, 100, 80, 0, "%", 0) \
 X(live,      "Mode direct",           0, 1, 0, 0, "", 1) \
 X(match,     "Volume égal",           0, 1, 0, 0, "", 1)
// Toujours ajouter à la fin, ne jamais renommer ni retirer un id : les projets existants en dépendent

namespace P
{
enum Id {
#define X(id, ...) id,
    TIMBRYS_PARAMS(X)
#undef X
    count };

struct Info { const char* id; const char* name; float min, max, def, centre; const char* unit; int type; };

inline const Info info[] = {
#define X(id, name, mn, mx, df, ce, un, ty) { #id, name, (float)(mn), (float)(mx), (float)(df), (float)(ce), un, ty },
    TIMBRYS_PARAMS(X)
#undef X
};
using Values = std::array<float, count>;
inline Values defaults() { Values v{}; for (size_t i = 0; i < count; ++i) v[i] = info[i].def; return v; }

inline constexpr int firstV2 = harm_on; // paramètres ajoutés en 2.0

// Durée des divisions du delay, en noires
inline constexpr float divBeats[] = { 0.125f, 0.25f, 1.0f / 3, 0.375f, 0.5f, 2.0f / 3, 0.75f, 1.0f, 2.0f };
}
