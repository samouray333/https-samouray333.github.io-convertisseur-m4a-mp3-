#pragma once
#include <map>
#include "PluginProcessor.h"

/** Réglages du son uniquement : ni Enable, ni l'écoute du retiré, ni la taille de la fenêtre. */
namespace presets
{
    using Values = std::map<juce::String, float>;      // identifiant -> valeur réelle (dB, Hz...)

    struct Factory { const char* name; Values values; };
    const std::vector<Factory>& factory();

    Values capture (DynamicNotchProcessor&);
    void   apply (DynamicNotchProcessor&, const Values&);   // valeur absente = défaut

    juce::File folder();                                // Documents/DynamicNotch/Presets
    juce::Array<juce::File> userFiles();
    bool save (const juce::File&, const Values&);
    bool load (const juce::File&, Values&);
}
