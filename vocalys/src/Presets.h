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

    // Noms indicatifs : réglages originaux inspirés d'un style, sans lien avec les artistes ni leur approbation.
    // Dans les ad-libs, une valeur citée deux fois garde la dernière.
    { "Soul", "Soul chaleureuse", "tuneAmt=45 tuneSpeed=110 eqLow=2 eqPres=1.5 airAmt=18 drive=1 drAmt=18 drMix=45 cpRatio=3 cpAtt=15 rvMix=16 rvDecay=1.9 rvTone=5000" },
    { "Soul", "Soul gospel", "tuneAmt=40 tuneSpeed=120 eqPres=2.5 airAmt=30 cpRatio=4 doub=1 dbMix=25 rvMix=26 rvDecay=2.8 rvPre=40" },
    { "Soul", "Soul vintage", "tuneAmt=30 tuneSpeed=150 eqHp=120 eqLow=1 eqAir=-4 air=0 drive=1 drAmt=38 drTone=5500 drMix=75 cpRatio=5 rvMix=14 rvDecay=1.3 rvTone=3500" },
    { "Indie", "Indie rêveuse", "tuneAmt=40 tuneSpeed=110 eqAir=1 airAmt=20 chor=1 chMix=28 chRate=0.4 cpRatio=4 delay=1 dlDiv=4 dlMix=14 rvMix=33 rvDecay=3.4 rvTone=5000" },
    { "Indie", "Indie lo-fi", "tune=0 eqHp=180 eqLow=-3 eqAir=-6 air=0 drive=1 drAmt=42 drTone=4500 drMix=85 cpRatio=6 doub=1 dbMix=20 rvMix=12 rvDecay=1.2" },
    { "Indie", "Indie folk", "tuneAmt=35 tuneSpeed=140 eqLow=1 eqPres=1.5 airAmt=22 cpRatio=2.5 cpAtt=18 cpGain=3 doub=1 dbMix=15 rvMix=13 rvDecay=1.5" },
    { "Plugg", "Plugg doux", "tuneSpeed=0 eqMud=-3 eqPres=1.5 eqAir=4 airAmt=48 cpRatio=5 cpGain=6 doub=1 dbMix=24 delay=1 dlDiv=3 dlMix=15 rvMix=24 rvDecay=2.5" },
    { "Plugg", "PluggnB", "tuneSpeed=3 eqMud=-3 eqPres=1 eqAir=4.5 airAmt=55 cpRatio=4 chor=1 chMix=18 doub=1 dbMix=28 delay=1 dlDiv=4 dlFb=38 dlMix=17 rvMix=28 rvDecay=3" },
    { "Plugg", "Plugg sombre", "tuneSpeed=0 eqLow=2 eqPres=1 eqAir=-1 airAmt=15 cpRatio=6 delay=1 dlDiv=4 dlTone=2500 dlMix=16 rvMix=22 rvDecay=2.8 rvTone=3500" },
    { "Hyperpop", "Hyperpop cristal", "tuneSpeed=0 eqHp=140 eqMud=-5 eqPres=3 eqAir=6 airAmt=70 cpRatio=9 cpGain=6 doub=1 dbMix=35 delay=1 dlDiv=2 dlMix=12 rvMix=18" },
    { "Hyperpop", "Hyperpop cassé", "tuneSpeed=0 tuneShift=5 eqMud=-4 eqPres=4 airAmt=45 drive=1 drAmt=70 drTone=12000 drMix=90 cpRatio=14 cpGain=4 doub=1 dbMix=30 rvMix=12" },
    { "Afro", "Afro solaire", "tuneSpeed=15 eqMud=-2.5 eqPres=2.5 eqAir=3 airAmt=38 cpRatio=4 doub=1 dbMix=22 delay=1 dlDiv=2 dlFb=32 dlMix=15 rvMix=18 rvDecay=1.9" },
    { "Afro", "Afro nocturne", "tuneSpeed=20 eqLow=2 eqPres=1 airAmt=24 cpRatio=4 chor=1 chMix=12 delay=1 dlDiv=3 dlFb=42 dlTone=2800 dlMix=20 rvMix=25 rvDecay=2.9 rvTone=4500" },
    { "Inspiré · Pop", "Façon T. Swift", "tuneAmt=65 tuneSpeed=65 eqMud=-2.5 eqPres=2.5 eqAir=3 airAmt=35 cpRatio=3.5 cpGain=5 doub=1 dbMix=14 dbDetune=8 rvMix=13 rvDecay=1.5" },
    { "Inspiré · Pop", "Façon B. Eilish", "tuneAmt=55 tuneSpeed=90 eqHp=70 eqLow=3 eqPres=0.5 eqAir=2 airAmt=48 cpThr=-32 cpRatio=5 cpGain=9 dsRange=12 doub=1 dbMix=20 dbDetune=7 rvMix=9 rvDecay=1.1" },
    { "Inspiré · Pop", "Façon A. Grande", "tuneAmt=75 tuneSpeed=45 eqMud=-3 eqPres=2 eqAir=4.5 airAmt=52 cpRatio=4 cpGain=5 doub=1 dbMix=18 delay=1 dlDiv=4 dlMix=10 rvMix=22 rvDecay=2.4 rvPre=40" },
    { "Inspiré · Pop", "Façon S. Carpenter", "tuneAmt=80 tuneSpeed=40 eqMud=-2 eqPres=2 eqAir=3.5 airAmt=45 cpThr=-26 cpRatio=4 cpGain=7 drive=1 drAmt=10 drMix=35 doub=1 dbMix=16 rvMix=11 rvDecay=1.2" },
    { "Inspiré · Pop", "Façon O. Rodrigo", "tuneAmt=55 tuneSpeed=80 eqMud=-1.5 eqPres=4 eqAir=2 airAmt=28 cpRatio=6 cpAtt=4 cpGain=6 drive=1 drAmt=28 drMix=50 rvMix=12 rvDecay=1.4" },
    { "Inspiré · Pop", "Façon T. McRae", "tuneAmt=90 tuneSpeed=22 eqMud=-3.5 eqPres=3 eqAir=4 airAmt=50 cpRatio=5 cpGain=6 doub=1 dbMix=28 delay=1 dlDiv=2 dlMix=10 rvMix=14 rvDecay=1.6" },
    { "Inspiré · R&B", "Façon T. Weeknd", "tuneSpeed=30 eqMud=-2.5 eqPres=2.5 eqAir=4 airAmt=42 cpRatio=4 cpGain=5 doub=1 dbMix=20 delay=1 dlDiv=4 dlFb=35 dlMix=16 rvMix=27 rvDecay=3 rvPre=45" },
    { "Inspiré · R&B", "Façon SZA", "tuneAmt=70 tuneSpeed=60 eqLow=1 eqPres=1.5 eqAir=3 airAmt=38 cpRatio=3.5 cpAtt=10 cpGain=5 drive=1 drAmt=12 drMix=40 doub=1 dbMix=22 rvMix=18 rvDecay=2" },
    { "Inspiré · R&B", "Façon F. Ocean", "tuneAmt=60 tuneSpeed=85 eqLow=1.5 eqPres=0.5 eqAir=1.5 airAmt=20 cpRatio=3 cpAtt=14 cpGain=4 drive=1 drAmt=16 drMix=45 chor=1 chMix=12 chRate=0.35 rvMix=17 rvDecay=2.2 rvTone=5000" },
    { "Inspiré · R&B", "Façon B. Faiyaz", "tuneAmt=75 tuneSpeed=50 eqLow=2 eqPres=1 eqAir=2.5 airAmt=30 cpThr=-26 cpRatio=4 cpGain=6 doub=1 dbMix=30 dbDetune=10 delay=1 dlDiv=3 dlTone=3000 dlMix=12 rvMix=19 rvDecay=2.1 rvTone=5000" },
    { "Inspiré · R&B", "Façon S. Walker", "tuneAmt=65 tuneSpeed=75 eqMud=-1.5 eqPres=2 eqAir=2.5 airAmt=30 cpRatio=3 cpAtt=12 cpGain=4 rvMix=15 rvDecay=1.7" },
    { "Inspiré · R&B", "Façon PND", "tuneSpeed=12 eqLow=1.5 eqPres=-0.5 eqAir=1 airAmt=22 cpRatio=5 cpGain=6 chor=1 chMix=18 delay=1 dlDiv=4 dlFb=45 dlTone=2500 dlMix=22 rvMix=32 rvDecay=3.8 rvTone=3800" },
    { "Inspiré · Trap", "Façon D. Toliver", "tuneSpeed=4 eqLow=1 eqMud=-2.5 eqPres=2.5 eqAir=3 airAmt=38 cpThr=-26 cpRatio=7 cpGain=7 doub=1 dbMix=20 delay=1 dlDiv=3 dlMix=14 rvMix=24 rvDecay=2.8" },
    { "Inspiré · Trap", "Façon Future", "tuneSpeed=0 eqLow=1.5 eqPres=2 eqAir=1.5 airAmt=22 drive=1 drAmt=20 drMix=50 cpRatio=6 cpGain=6 delay=1 dlDiv=4 dlFb=35 dlMix=15 rvMix=14 rvDecay=1.9" },
    { "Inspiré · Trap", "Façon T. Scott", "tuneSpeed=0 eqMud=-3 eqPres=3 eqAir=2.5 airAmt=32 drive=1 drAmt=26 drMix=55 cpRatio=8 cpGain=7 doub=1 dbMix=30 dbDetune=15 delay=1 dlDiv=4 dlFb=48 dlMix=20 rvMix=26 rvDecay=3.2" },
    { "Inspiré · Trap", "Façon Lil Uzi", "tuneSpeed=0 eqHp=110 eqMud=-4 eqPres=3.5 eqAir=4 airAmt=45 cpRatio=7 cpGain=7 doub=1 dbMix=18 delay=1 dlDiv=3 dlMix=14 rvMix=16 rvDecay=1.8" },
    { "Inspiré · Trap", "Façon L. Baby", "tuneSpeed=10 eqMud=-3 eqPres=4 eqAir=2.5 airAmt=30 cpThr=-26 cpRatio=7 cpAtt=3 cpGain=7 delay=1 dlDiv=2 dlFb=18 dlMix=8 rvMix=7 rvDecay=0.9" },
    { "Inspiré · Trap", "Façon D. Corleo", "tuneSpeed=6 eqLow=2 eqMud=-3 eqPres=3 eqAir=2 airAmt=28 drive=1 drAmt=14 drMix=40 cpRatio=6 cpGain=6 delay=1 dlDiv=3 dlMix=11 rvMix=13 rvDecay=1.6" },
    { "Inspiré · Rage", "Façon P. Carti", "tuneSpeed=0 eqHp=120 eqMud=-3 eqPres=4.5 eqAir=3 airAmt=35 drive=1 drAmt=42 drMix=65 cpRatio=10 cpAtt=2 cpGain=6 delay=1 dlDiv=2 dlMix=14 rvMix=18 rvDecay=2" },
    { "Inspiré · Rage", "Façon K. Carson", "tuneSpeed=0 eqHp=130 eqMud=-3.5 eqPres=5 eqAir=2 airAmt=30 drive=1 drAmt=62 drTone=10000 drMix=85 cpRatio=12 cpAtt=1.5 cpGain=5 doub=1 dbMix=22 rvMix=15 rvDecay=1.6" },
    { "Inspiré · Rage", "Façon Yeat", "tuneSpeed=0 eqLow=1 eqMud=-3 eqPres=3 eqAir=3 airAmt=35 drive=1 drAmt=30 drMix=60 cpRatio=8 cpGain=6 doub=1 dbMix=38 dbDetune=18 chor=1 chMix=15 delay=1 dlDiv=3 dlFb=40 dlMix=18 rvMix=22 rvDecay=2.6" },
    { "Inspiré · Rage", "Façon D. Lonely", "tuneSpeed=0 eqMud=-2.5 eqPres=2.5 eqAir=3.5 airAmt=40 drive=1 drAmt=22 drMix=45 cpRatio=6 cpGain=6 chor=1 chMix=22 delay=1 dlDiv=4 dlFb=42 dlMix=20 rvMix=28 rvDecay=3.3" },
    { "Inspiré · Hip-Hop", "Façon Drizzy", "tuneAmt=85 tuneSpeed=35 eqLow=1.5 eqMud=-2.5 eqPres=2.5 eqAir=2 airAmt=26 cpThr=-25 cpRatio=5 cpGain=6 delay=1 dlDiv=4 dlTone=3200 dlMix=10 rvMix=10 rvDecay=1.4 rvTone=5000" },
    { "Inspiré · Hip-Hop", "Façon A. Rocky", "tuneAmt=50 tuneSpeed=70 eqLow=1.5 eqPres=2.5 eqAir=0.5 airAmt=16 drive=1 drAmt=24 drTone=7500 drMix=55 cpRatio=6 cpGain=6 delay=1 dlDiv=3 dlMix=10 rvMix=11 rvDecay=1.5" },
    { "Inspiré · Hip-Hop", "Façon Tyler", "tune=0 eqLow=2.5 eqPres=2 eqAir=0 airAmt=12 drive=1 drAmt=32 drTone=6500 drMix=60 cpRatio=7 cpAtt=3 cpGain=6 rvMix=5 rvDecay=0.7" },
    { "Inspiré · Pop", "Façon RAYE", "tuneAmt=45 tuneSpeed=100 eqMud=-2 eqPres=3 eqAir=2 airAmt=26 cpRatio=5 cpAtt=8 cpGain=5 drive=1 drAmt=20 drMix=45 rvMix=18 rvDecay=2" },
    { "Inspiré · Pop", "Façon T.K LAROI", "tuneSpeed=12 eqHp=110 eqMud=-3 eqPres=4 eqAir=3 airAmt=36 cpRatio=7 cpGain=7 drive=1 drAmt=16 drMix=40 delay=1 dlDiv=4 dlMix=12 rvMix=18 rvDecay=2.2" },
    { "Inspiré · R&B", "Façon C. Brown", "tuneSpeed=18 eqMud=-3 eqPres=3 eqAir=3.5 airAmt=42 cpThr=-25 cpRatio=5 cpGain=6 doub=1 dbMix=26 delay=1 dlDiv=3 dlMix=11 rvMix=15 rvDecay=1.8" },
    { "Inspiré · R&B", "Façon B. Tiller", "tuneSpeed=28 eqLow=1.5 eqMud=-2 eqPres=1.5 eqAir=2 airAmt=26 cpThr=-26 cpRatio=5 cpGain=6 delay=1 dlDiv=4 dlTone=2800 dlMix=14 rvMix=20 rvDecay=2.4 rvTone=4500" },
    { "Inspiré · R&B", "Façon T. Lanez", "tuneSpeed=6 eqMud=-3 eqPres=2.5 eqAir=4 airAmt=44 cpRatio=6 cpGain=6 doub=1 dbMix=24 delay=1 dlDiv=3 dlFb=36 dlMix=16 rvMix=21 rvDecay=2.4" },
    { "Inspiré · Soul", "Façon O. Dean", "tuneAmt=35 tuneSpeed=130 eqLow=1.5 eqPres=1.5 eqAir=1.5 airAmt=20 cpRatio=3 cpAtt=15 cpGain=4 drive=1 drAmt=12 drMix=40 rvMix=14 rvDecay=1.6 rvTone=5500" },
    { "Inspiré · Soul", "Façon K. Uchis", "tuneAmt=55 tuneSpeed=85 eqPres=0.5 eqAir=2.5 airAmt=34 cpRatio=3.5 cpGain=5 chor=1 chMix=14 chRate=0.4 doub=1 dbMix=22 rvMix=25 rvDecay=2.8 rvPre=35" },
    { "Inspiré · Indie", "Façon Djo", "tuneAmt=35 tuneSpeed=110 eqHp=120 eqPres=2 eqAir=-1 airAmt=10 drive=1 drAmt=28 drTone=6500 drMix=60 chor=1 chMix=24 chRate=0.5 cpRatio=5 delay=1 dlDiv=2 dlFb=22 dlMix=10 rvMix=16 rvDecay=1.7" },
    { "Inspiré · Ad-libs", "Façon T. Swift (ad-lib)", "tuneAmt=65 tuneSpeed=65 eqMud=-2.5 eqPres=2.5 eqAir=3 airAmt=35 cpRatio=3.5 cpGain=5 doub=1 dbMix=14 dbDetune=8 rvMix=13 rvDecay=1.5 eqHp=200 eqLow=-3 cpGain=3 doub=1 dbMix=45 delay=1 dlDiv=2 dlFb=35 dlDuck=20 dlMix=26 rvMix=26 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon B. Eilish (ad-lib)", "tuneAmt=55 tuneSpeed=90 eqHp=70 eqLow=3 eqPres=0.5 eqAir=2 airAmt=48 cpThr=-32 cpRatio=5 cpGain=9 dsRange=12 doub=1 dbMix=20 dbDetune=7 rvMix=9 rvDecay=1.1 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon A. Grande (ad-lib)", "tuneAmt=75 tuneSpeed=45 eqMud=-3 eqPres=2 eqAir=4.5 airAmt=52 cpRatio=4 cpGain=5 doub=1 dbMix=18 delay=1 dlDiv=4 dlMix=10 rvMix=22 rvDecay=2.4 rvPre=40 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon S. Carpenter (ad-lib)", "tuneAmt=80 tuneSpeed=40 eqMud=-2 eqPres=2 eqAir=3.5 airAmt=45 cpThr=-26 cpRatio=4 cpGain=7 drive=1 drAmt=10 drMix=35 doub=1 dbMix=16 rvMix=11 rvDecay=1.2 eqHp=200 eqLow=-3 cpGain=3 doub=1 dbMix=45 delay=1 dlDiv=2 dlFb=35 dlDuck=20 dlMix=26 rvMix=26 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon O. Rodrigo (ad-lib)", "tuneAmt=55 tuneSpeed=80 eqMud=-1.5 eqPres=4 eqAir=2 airAmt=28 cpRatio=6 cpAtt=4 cpGain=6 drive=1 drAmt=28 drMix=50 rvMix=12 rvDecay=1.4 eqHp=280 eqLow=-8 eqPres=6 eqAir=-3 cpGain=1 drive=1 drAmt=45 drTone=4500 drMix=85 delay=1 dlDiv=3 dlFb=45 dlDuck=20 dlMix=28 rvMix=24 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon T. McRae (ad-lib)", "tuneAmt=90 tuneSpeed=22 eqMud=-3.5 eqPres=3 eqAir=4 airAmt=50 cpRatio=5 cpGain=6 doub=1 dbMix=28 delay=1 dlDiv=2 dlMix=10 rvMix=14 rvDecay=1.6 eqHp=200 eqLow=-3 cpGain=3 doub=1 dbMix=45 delay=1 dlDiv=2 dlFb=35 dlDuck=20 dlMix=26 rvMix=26 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon T. Weeknd (ad-lib)", "tuneSpeed=30 eqMud=-2.5 eqPres=2.5 eqAir=4 airAmt=42 cpRatio=4 cpGain=5 doub=1 dbMix=20 delay=1 dlDiv=4 dlFb=35 dlMix=16 rvMix=27 rvDecay=3 rvPre=45 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon SZA (ad-lib)", "tuneAmt=70 tuneSpeed=60 eqLow=1 eqPres=1.5 eqAir=3 airAmt=38 cpRatio=3.5 cpAtt=10 cpGain=5 drive=1 drAmt=12 drMix=40 doub=1 dbMix=22 rvMix=18 rvDecay=2 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon F. Ocean (ad-lib)", "tuneAmt=60 tuneSpeed=85 eqLow=1.5 eqPres=0.5 eqAir=1.5 airAmt=20 cpRatio=3 cpAtt=14 cpGain=4 drive=1 drAmt=16 drMix=45 chor=1 chMix=12 chRate=0.35 rvMix=17 rvDecay=2.2 rvTone=5000 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon B. Faiyaz (ad-lib)", "tuneAmt=75 tuneSpeed=50 eqLow=2 eqPres=1 eqAir=2.5 airAmt=30 cpThr=-26 cpRatio=4 cpGain=6 doub=1 dbMix=30 dbDetune=10 delay=1 dlDiv=3 dlTone=3000 dlMix=12 rvMix=19 rvDecay=2.1 rvTone=5000 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon S. Walker (ad-lib)", "tuneAmt=65 tuneSpeed=75 eqMud=-1.5 eqPres=2 eqAir=2.5 airAmt=30 cpRatio=3 cpAtt=12 cpGain=4 rvMix=15 rvDecay=1.7 eqHp=200 eqLow=-3 cpGain=3 doub=1 dbMix=45 delay=1 dlDiv=2 dlFb=35 dlDuck=20 dlMix=26 rvMix=26 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon PND (ad-lib)", "tuneSpeed=12 eqLow=1.5 eqPres=-0.5 eqAir=1 airAmt=22 cpRatio=5 cpGain=6 chor=1 chMix=18 delay=1 dlDiv=4 dlFb=45 dlTone=2500 dlMix=22 rvMix=32 rvDecay=3.8 rvTone=3800 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon D. Toliver (ad-lib)", "tuneSpeed=4 eqLow=1 eqMud=-2.5 eqPres=2.5 eqAir=3 airAmt=38 cpThr=-26 cpRatio=7 cpGain=7 doub=1 dbMix=20 delay=1 dlDiv=3 dlMix=14 rvMix=24 rvDecay=2.8 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon Future (ad-lib)", "tuneSpeed=0 eqLow=1.5 eqPres=2 eqAir=1.5 airAmt=22 drive=1 drAmt=20 drMix=50 cpRatio=6 cpGain=6 delay=1 dlDiv=4 dlFb=35 dlMix=15 rvMix=14 rvDecay=1.9 eqHp=280 eqLow=-8 eqPres=6 eqAir=-3 cpGain=1 drive=1 drAmt=45 drTone=4500 drMix=85 delay=1 dlDiv=3 dlFb=45 dlDuck=20 dlMix=28 rvMix=24 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon T. Scott (ad-lib)", "tuneSpeed=0 eqMud=-3 eqPres=3 eqAir=2.5 airAmt=32 drive=1 drAmt=26 drMix=55 cpRatio=8 cpGain=7 doub=1 dbMix=30 dbDetune=15 delay=1 dlDiv=4 dlFb=48 dlMix=20 rvMix=26 rvDecay=3.2 eqHp=280 eqLow=-8 eqPres=6 eqAir=-3 cpGain=1 drive=1 drAmt=45 drTone=4500 drMix=85 delay=1 dlDiv=3 dlFb=45 dlDuck=20 dlMix=28 rvMix=24 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon Lil Uzi (ad-lib)", "tuneSpeed=0 eqHp=110 eqMud=-4 eqPres=3.5 eqAir=4 airAmt=45 cpRatio=7 cpGain=7 doub=1 dbMix=18 delay=1 dlDiv=3 dlMix=14 rvMix=16 rvDecay=1.8 eqHp=200 eqLow=-3 cpGain=3 doub=1 dbMix=45 delay=1 dlDiv=2 dlFb=35 dlDuck=20 dlMix=26 rvMix=26 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon L. Baby (ad-lib)", "tuneSpeed=10 eqMud=-3 eqPres=4 eqAir=2.5 airAmt=30 cpThr=-26 cpRatio=7 cpAtt=3 cpGain=7 delay=1 dlDiv=2 dlFb=18 dlMix=8 rvMix=7 rvDecay=0.9 eqHp=200 eqLow=-3 cpGain=3 doub=1 dbMix=45 delay=1 dlDiv=2 dlFb=35 dlDuck=20 dlMix=26 rvMix=26 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon D. Corleo (ad-lib)", "tuneSpeed=6 eqLow=2 eqMud=-3 eqPres=3 eqAir=2 airAmt=28 drive=1 drAmt=14 drMix=40 cpRatio=6 cpGain=6 delay=1 dlDiv=3 dlMix=11 rvMix=13 rvDecay=1.6 eqHp=280 eqLow=-8 eqPres=6 eqAir=-3 cpGain=1 drive=1 drAmt=45 drTone=4500 drMix=85 delay=1 dlDiv=3 dlFb=45 dlDuck=20 dlMix=28 rvMix=24 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon P. Carti (ad-lib)", "tuneSpeed=0 eqHp=120 eqMud=-3 eqPres=4.5 eqAir=3 airAmt=35 drive=1 drAmt=42 drMix=65 cpRatio=10 cpAtt=2 cpGain=6 delay=1 dlDiv=2 dlMix=14 rvMix=18 rvDecay=2 eqHp=280 eqLow=-8 eqPres=6 eqAir=-3 cpGain=1 drive=1 drAmt=45 drTone=4500 drMix=85 delay=1 dlDiv=3 dlFb=45 dlDuck=20 dlMix=28 rvMix=24 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon K. Carson (ad-lib)", "tuneSpeed=0 eqHp=130 eqMud=-3.5 eqPres=5 eqAir=2 airAmt=30 drive=1 drAmt=62 drTone=10000 drMix=85 cpRatio=12 cpAtt=1.5 cpGain=5 doub=1 dbMix=22 rvMix=15 rvDecay=1.6 eqHp=280 eqLow=-8 eqPres=6 eqAir=-3 cpGain=1 drive=1 drAmt=45 drTone=4500 drMix=85 delay=1 dlDiv=3 dlFb=45 dlDuck=20 dlMix=28 rvMix=24 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon Yeat (ad-lib)", "tuneSpeed=0 eqLow=1 eqMud=-3 eqPres=3 eqAir=3 airAmt=35 drive=1 drAmt=30 drMix=60 cpRatio=8 cpGain=6 doub=1 dbMix=38 dbDetune=18 chor=1 chMix=15 delay=1 dlDiv=3 dlFb=40 dlMix=18 rvMix=22 rvDecay=2.6 eqHp=280 eqLow=-8 eqPres=6 eqAir=-3 cpGain=1 drive=1 drAmt=45 drTone=4500 drMix=85 delay=1 dlDiv=3 dlFb=45 dlDuck=20 dlMix=28 rvMix=24 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon D. Lonely (ad-lib)", "tuneSpeed=0 eqMud=-2.5 eqPres=2.5 eqAir=3.5 airAmt=40 drive=1 drAmt=22 drMix=45 cpRatio=6 cpGain=6 chor=1 chMix=22 delay=1 dlDiv=4 dlFb=42 dlMix=20 rvMix=28 rvDecay=3.3 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon Drizzy (ad-lib)", "tuneAmt=85 tuneSpeed=35 eqLow=1.5 eqMud=-2.5 eqPres=2.5 eqAir=2 airAmt=26 cpThr=-25 cpRatio=5 cpGain=6 delay=1 dlDiv=4 dlTone=3200 dlMix=10 rvMix=10 rvDecay=1.4 rvTone=5000 eqHp=200 eqLow=-3 cpGain=3 doub=1 dbMix=45 delay=1 dlDiv=2 dlFb=35 dlDuck=20 dlMix=26 rvMix=26 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon A. Rocky (ad-lib)", "tuneAmt=50 tuneSpeed=70 eqLow=1.5 eqPres=2.5 eqAir=0.5 airAmt=16 drive=1 drAmt=24 drTone=7500 drMix=55 cpRatio=6 cpGain=6 delay=1 dlDiv=3 dlMix=10 rvMix=11 rvDecay=1.5 eqHp=280 eqLow=-8 eqPres=6 eqAir=-3 cpGain=1 drive=1 drAmt=45 drTone=4500 drMix=85 delay=1 dlDiv=3 dlFb=45 dlDuck=20 dlMix=28 rvMix=24 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon Tyler (ad-lib)", "tune=0 eqLow=2.5 eqPres=2 eqAir=0 airAmt=12 drive=1 drAmt=32 drTone=6500 drMix=60 cpRatio=7 cpAtt=3 cpGain=6 rvMix=5 rvDecay=0.7 eqHp=280 eqLow=-8 eqPres=6 eqAir=-3 cpGain=1 drive=1 drAmt=45 drTone=4500 drMix=85 delay=1 dlDiv=3 dlFb=45 dlDuck=20 dlMix=28 rvMix=24 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon RAYE (ad-lib)", "tuneAmt=45 tuneSpeed=100 eqMud=-2 eqPres=3 eqAir=2 airAmt=26 cpRatio=5 cpAtt=8 cpGain=5 drive=1 drAmt=20 drMix=45 rvMix=18 rvDecay=2 eqHp=200 eqLow=-3 cpGain=3 doub=1 dbMix=45 delay=1 dlDiv=2 dlFb=35 dlDuck=20 dlMix=26 rvMix=26 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon T.K LAROI (ad-lib)", "tuneSpeed=12 eqHp=110 eqMud=-3 eqPres=4 eqAir=3 airAmt=36 cpRatio=7 cpGain=7 drive=1 drAmt=16 drMix=40 delay=1 dlDiv=4 dlMix=12 rvMix=18 rvDecay=2.2 eqHp=200 eqLow=-3 cpGain=3 doub=1 dbMix=45 delay=1 dlDiv=2 dlFb=35 dlDuck=20 dlMix=26 rvMix=26 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon C. Brown (ad-lib)", "tuneSpeed=18 eqMud=-3 eqPres=3 eqAir=3.5 airAmt=42 cpThr=-25 cpRatio=5 cpGain=6 doub=1 dbMix=26 delay=1 dlDiv=3 dlMix=11 rvMix=15 rvDecay=1.8 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon B. Tiller (ad-lib)", "tuneSpeed=28 eqLow=1.5 eqMud=-2 eqPres=1.5 eqAir=2 airAmt=26 cpThr=-26 cpRatio=5 cpGain=6 delay=1 dlDiv=4 dlTone=2800 dlMix=14 rvMix=20 rvDecay=2.4 rvTone=4500 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon T. Lanez (ad-lib)", "tuneSpeed=6 eqMud=-3 eqPres=2.5 eqAir=4 airAmt=44 cpRatio=6 cpGain=6 doub=1 dbMix=24 delay=1 dlDiv=3 dlFb=36 dlMix=16 rvMix=21 rvDecay=2.4 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon O. Dean (ad-lib)", "tuneAmt=35 tuneSpeed=130 eqLow=1.5 eqPres=1.5 eqAir=1.5 airAmt=20 cpRatio=3 cpAtt=15 cpGain=4 drive=1 drAmt=12 drMix=40 rvMix=14 rvDecay=1.6 rvTone=5500 eqHp=200 eqLow=-3 cpGain=3 doub=1 dbMix=45 delay=1 dlDiv=2 dlFb=35 dlDuck=20 dlMix=26 rvMix=26 rvDecay=2.2" },
    { "Inspiré · Ad-libs", "Façon K. Uchis (ad-lib)", "tuneAmt=55 tuneSpeed=85 eqPres=0.5 eqAir=2.5 airAmt=34 cpRatio=3.5 cpGain=5 chor=1 chMix=14 chRate=0.4 doub=1 dbMix=22 rvMix=25 rvDecay=2.8 rvPre=35 eqHp=180 eqLow=-3 eqPres=-1 cpGain=3 doub=1 dbMix=70 dbDetune=17 delay=1 dlDiv=4 dlFb=45 dlDuck=15 dlMix=30 rvMix=42 rvDecay=3.6" },
    { "Inspiré · Ad-libs", "Façon Djo (ad-lib)", "tuneAmt=35 tuneSpeed=110 eqHp=120 eqPres=2 eqAir=-1 airAmt=10 drive=1 drAmt=28 drTone=6500 drMix=60 chor=1 chMix=24 chRate=0.5 cpRatio=5 delay=1 dlDiv=2 dlFb=22 dlMix=10 rvMix=16 rvDecay=1.7 eqHp=280 eqLow=-8 eqPres=6 eqAir=-3 cpGain=1 drive=1 drAmt=45 drTone=4500 drMix=85 delay=1 dlDiv=3 dlFb=45 dlDuck=20 dlMix=28 rvMix=24 rvDecay=2.2" },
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
