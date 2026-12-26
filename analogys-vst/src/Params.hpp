#pragma once
enum Param { kChaleur, kPunch, kEspace, kVolume, kMix, kSortie, kBypass, kMeterInL, kMeterInR, kMeterOutL, kMeterOutR, kParamCount };
struct Preset { const char* name; float v[6]; }; // chaleur, punch, espace, volume, mix (%), sortie (dB)
static const Preset kPresets[] = {
    { "Neutre",         {  0,  0,  0,  0, 100,  0 } },
    { "Voix chaude",    { 35, 40, 12, 10, 100,  0 } },
    { "Batterie punch", { 45, 60,  5, 30, 100, -1 } },
    { "Basse ronde",    { 60, 45,  0, 15, 100,  0 } },
    { "Guitare",        { 40, 25, 18, 10, 100,  0 } },
    { "Nappe immense",  { 25, 10, 75,  0, 100, -2 } },
    { "Master doux",    { 20, 15,  0, 25, 100, -0.5f } },
    { "Master fort",    { 30, 30,  0, 60, 100, -0.5f } },
};
static const int kPresetCount = sizeof(kPresets) / sizeof(kPresets[0]);
