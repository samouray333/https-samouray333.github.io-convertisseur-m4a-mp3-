#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include "DynamicNotchEngine.h"

/** Traite un fichier entier, sans interface ni périphérique audio. */
struct OfflineRenderer
{
    struct Band   { float freq; double meanReductionDb; };
    struct Result
    {
        juce::String error;                 // vide = succès
        bool cancelled = false;
        double seconds = 0.0, sampleRate = 0.0;
        int channels = 0;
        float peakDb = -200.0f;             // crête de sortie avant écriture
        std::vector<Band> bands;
        bool ok() const { return error.isEmpty() && ! cancelled; }
    };

    /** Format selon l'extension de sortie : .flac, sinon WAV. bits : 16 (avec dither), 24 ou 32 (flottant). progress reçoit 0..1 et renvoie false pour annuler. */
    static Result render (juce::AudioFormatManager&, const juce::File& input, const juce::File& output,
                          DynamicNotchCore::Params, int bits, const std::function<bool (double)>& progress);
};
