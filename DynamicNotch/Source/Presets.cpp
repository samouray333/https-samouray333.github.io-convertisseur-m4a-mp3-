#include "Presets.h"

using namespace juce;

namespace presets
{
static bool isPresetParameter (const String& id) { return id != "enable" && id != "delta"; }

template <typename Fn>
static void forEach (AudioProcessorValueTreeState& state, Fn&& fn)
{
    for (auto* p : state.processor.getParameters())
        if (auto* ranged = dynamic_cast<RangedAudioParameter*> (p))
            if (isPresetParameter (ranged->paramID))
                fn (*ranged);
}

const std::vector<Factory>& factory()
{
    static const std::vector<Factory> list {
        { "Réglages par défaut", {} },
        { "Auto",                { { "autoDetect", 1.0f }, { "threshold", 3.0f }, { "maxReduction", 4.0f } } },
        { "Auto ferme",          { { "autoDetect", 1.0f }, { "threshold", 3.0f }, { "maxReduction", 9.0f } } },
        { "Doux",                { { "threshold", 4.0f }, { "maxReduction", 2.0f }, { "slope", 0.5f }, { "envelopeMs", 100.0f } } },
        { "Sélectif",            { { "threshold", 3.0f } } },
        { "Ferme",               { { "threshold", 3.0f }, { "maxReduction", 9.0f }, { "slope", 1.5f } } },
        { "Peigne sélectif",     { { "mode", 1.0f }, { "threshold", 3.0f } } },
        { "Peigne ferme",        { { "mode", 1.0f }, { "threshold", 3.0f }, { "maxReduction", 8.0f }, { "slope", 1.5f } } },
    };
    return list;
}

Values capture (AudioProcessorValueTreeState& state)
{
    Values values;
    forEach (state, [&] (RangedAudioParameter& p) { values[p.paramID] = p.convertFrom0to1 (p.getValue()); });
    return values;
}

void apply (AudioProcessorValueTreeState& state, const Values& values)
{
    forEach (state, [&] (RangedAudioParameter& p)
    {
        const auto it = values.find (p.paramID);
        const float target = it != values.end() && std::isfinite (it->second) ? p.convertTo0to1 (it->second) : p.getDefaultValue();
        p.beginChangeGesture();
        p.setValueNotifyingHost (target);
        p.endChangeGesture();
    });
}

File folder()
{
    return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("DynamicNotch").getChildFile ("Presets");
}

Array<File> userFiles()
{
    auto files = folder().findChildFiles (File::findFiles, false, "*.dnpreset");
    files.sort();
    return files;
}

bool save (const File& file, const Values& values)
{
    XmlElement xml ("DynamicNotchPreset");
    xml.setAttribute ("version", 1);
    for (auto& [id, value] : values)
        xml.setAttribute (id, (double) value);
    return file.getParentDirectory().createDirectory().wasOk() && xml.writeTo (file);
}

bool load (const File& file, Values& values)
{
    const auto xml = parseXML (file);
    if (xml == nullptr || ! xml->hasTagName ("DynamicNotchPreset"))
        return false;
    values.clear();
    for (int i = 0; i < xml->getNumAttributes(); ++i)
        if (xml->getAttributeName (i) != "version")
            values[xml->getAttributeName (i)] = xml->getAttributeValue (i).getFloatValue();
    return true;
}
}
