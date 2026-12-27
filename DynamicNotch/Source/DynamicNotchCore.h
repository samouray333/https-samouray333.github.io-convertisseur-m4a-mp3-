#pragma once
#include <array>
#include <atomic>
#include <stddef.h>
#include "PeakFinder.h"

/** Atténuation adaptative de pics spectraux étroits. DSP pur, sans dépendance JUCE.

    Pour chaque bande i :
      y_n = BP étroit(x), y_w = BP large(x)
      excess = 20 log10(rms_n / rms_w) + 10 log10(Qn / Qw)
      red    = min(clamp(excess - threshold, 0, max) * slope, max)
      sortie = x - somme(g_i * y_n), g_i = (1 - 10^(-red/20)) / chevauchement_i

    process() n'alloue rien et ne prend aucun verrou. setParams() et process()
    doivent être appelés depuis le même thread. */
class DynamicNotchCore
{
public:
    static constexpr int maxManual = PeakFinder::maxPeaks;
    enum Mode { modePreset = 0, modeComb, modeAuto, modeManual, modeWide };

    struct Params
    {
        bool  enabled         = true;
        float qNarrow         = 200.0f;
        float qWide           = 2.0f;
        float thresholdDb     = 0.0f;
        float maxReductionDb  = 3.0f;
        float slope           = 1.0f;
        float envelopeMs      = 50.0f;
        int   mode            = 0;       // voir Mode ; modeWide = résonances larges, réservé au moteur
        float fmin            = 3000.0f;
        float fmax            = 15800.0f;
        float step            = 200.0f;
        float outputGainDb    = 0.0f;
        bool  stereoLink      = false;   // même réduction sur les deux canaux
        bool  delta           = false;   // sort seulement ce qui est retiré
        float patienceSec     = 0.0f;    // auto : durée d'un pic avant d'agir
        float smoothDb        = 0.0f;    // lissage des résonances larges (utilisé par DynamicNotchEngine)
        int   soloBand        = -1;      // écoute d'une seule bande
        std::array<float, maxManual> manualHz {};      // 0 = emplacement libre
        std::array<float, maxManual> manualMaxDb {};
    };

    // Pire cas permis par les réglages : 1000 à 20000 Hz par pas de 100 = 191 bandes.
    static constexpr int maxBands    = 192;
    static constexpr int maxChannels = 2;

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();
    void setParams (const Params& p);

    /** Repart de zéro côté son, mais garde les pics déjà repérés (mode auto).
        Permet à un export de traiter le fichier dès la première seconde. */
    void restartKeepingPeaks();
    void process (const float* const* in, float* const* out, int numSamples);

    // Lecture pour l'affichage, depuis n'importe quel thread.
    /** Fréquence 0 = emplacement libre (mode auto). */
    int   getNumBands() const               { return shownBands.load (std::memory_order_relaxed); }
    float getBandFrequency (int i) const    { return shownFreq[(size_t) i].load (std::memory_order_relaxed); }
    float getBandReductionDb (int i) const  { return shownRed[(size_t) i].load (std::memory_order_relaxed); }

private:
    static constexpr int controlInterval = 16;   // gains recalculés tous les 16 échantillons
    using Lane = std::array<double, maxBands>;

    struct Coefs   { Lane k {}, a1 {}, a2 {}, a3 {}; };
    struct Channel
    {
        Lane ns1 {}, ns2 {}, ws1 {}, ws2 {}, envN {}, envW {}, g {}, gInc {}, redDb {};
    };

    static Params sanitise (Params p);
    void rebuildBands();
    void updateOverlap();
    void designBand (size_t i);
    void placeAutoBands();
    void placeManualBands();
    bool isLive (size_t i) const;
    void updateGains();
    void clearBands (int first, int last);
    void publishMeters (bool active);

    Params params;
    double sr = 44100.0;
    int    numChannels = 2;
    int    numBands = 0;
    int    controlCounter = 0;
    double envCoef = 0.0;
    double mix = 1.0, mixStep = 0.0;       // fondu du bypass
    double soloMix = 0.0;
    size_t soloIndex = 0;
    double deltaMix = 0.0;                 // fondu vers l'écoute du retiré
    double gain = 1.0, gainTarget = 1.0, gainCoef = 0.0;

    Lane freq {}, invOverlap {}, warped {};
    std::array<int, PeakFinder::maxPeaks> weakFor {}, age {};     // analyses sans pic, analyses depuis l'arrivée
    PeakFinder finder;
    Coefs narrow, wide;
    std::array<Channel, maxChannels> channels;

    std::atomic<int> shownBands { 0 };
    std::array<std::atomic<float>, maxBands> shownFreq {}, shownRed {};
};
